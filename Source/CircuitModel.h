#pragma once
// =============================================================================
// PAP Come Chorus – circuit-inspired model of EHX Small Clone
// Prase Audio Project
//
// Architecture (from schematic + community traces):
//   Input buffer (4558) → pre-emphasis → MN3007 BBD (1024 stage)
//   CD4047 dual-phase clock, rate set by Rate pot + timing C (~100–150 pF)
//   LM358 LFO (triangle-ish) modulates clock → delay modulation
//   Depth scales LFO amount into clock control (switch or pot mod)
//   Reconstruction LPF → dry/wet mix → output buffer
//
// Digital implementation:
//   - Triangle LFO with Rate control (≈0.1–8 Hz typical Small Clone range)
//   - Modulated fractional delay approximating BBD (center ~5–12 ms)
//   - Soft BBD character (gentle saturation + mild HF loss)
//   - Simple 2-pole reconstruction-style lowpass
//   - Depth continuous (from depth-pot mod schematic)
// =============================================================================
#include <algorithm>
#include <cmath>
#include <vector>

namespace chorus
{
constexpr double kPi = 3.14159265358979323846;

inline double clamp (double x, double lo, double hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

// One-pole lowpass
struct OnePole
{
    double a = 0.0, z = 0.0;
    void setCutoff (double hz, double fs)
    {
        const double x = std::exp (-2.0 * kPi * hz / fs);
        a = 1.0 - x;
        // keep z
    }
    double process (double x)
    {
        z += a * (x - z);
        return z;
    }
    void reset() { z = 0.0; }
};

// Simple 2-pole (cascaded one-poles) for reconstruction / anti-alias feel
struct TwoPole
{
    OnePole a, b;
    void setCutoff (double hz, double fs)
    {
        a.setCutoff (hz, fs);
        b.setCutoff (hz * 1.15, fs);
    }
    double process (double x) { return b.process (a.process (x)); }
    void reset() { a.reset(); b.reset(); }
};

struct Settings
{
    double rate  = 0.35;   // 0..1 → LFO rate
    double depth = 0.65;   // 0..1 → modulation amount (depth pot mod)
    double mix   = 0.50;   // wet level (optional; original is fixed ~50/50)
    bool   bypass = false;

    bool operator== (const Settings& o) const
    {
        return rate == o.rate && depth == o.depth && mix == o.mix && bypass == o.bypass;
    }
};

class Model
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        // Delay buffer: up to ~25 ms headroom for deep modulation
        maxDelaySamples = (int) std::ceil (0.025 * fs) + 4;
        delayBuf.assign ((size_t) maxDelaySamples, 0.0);
        writePos = 0;

        // Pre-emphasis (slight HF lift into BBD, schematic-ish)
        preEmp.setCutoff (2800.0, fs);

        // Reconstruction / BBD output filter (MN3007 style roll-off)
        recon.setCutoff (3200.0, fs);

        // Mild post-mix smoothing
        outLp.setCutoff (12000.0, fs);

        lfoPhase = 0.0;
        reset();
    }

    void update (const Settings& s)
    {
        settings = s;

        // Rate: map 0..1 to ~0.08 Hz … ~8 Hz (Small Clone range)
        const double r = clamp (s.rate, 0.0, 1.0);
        // Slight audio taper so low rates have more resolution
        const double rTaper = r * r * 0.55 + r * 0.45;
        lfoHz = 0.08 + rTaper * 7.9;

        // Depth: modulation depth of delay time
        depthAmt = clamp (s.depth, 0.0, 1.0);

        // Mix wet
        wetGain = clamp (s.mix, 0.0, 1.0);
        dryGain = 1.0 - wetGain * 0.35; // keep some dry body like original
    }

    void reset()
    {
        std::fill (delayBuf.begin(), delayBuf.end(), 0.0);
        writePos = 0;
        lfoPhase = 0.0;
        preEmp.reset();
        recon.reset();
        outLp.reset();
        lastMod = 0.0;
    }

    double process (double vin)
    {
        if (settings.bypass)
            return vin;

        // ---- LFO (triangle, closer to LM358 relaxation feel) ----
        lfoPhase += lfoHz / fs;
        if (lfoPhase >= 1.0) lfoPhase -= 1.0;

        // Triangle  -1..+1
        double tri = (lfoPhase < 0.5) ? (lfoPhase * 4.0 - 1.0) : (3.0 - lfoPhase * 4.0);
        // Mild soft edges (not pure digital triangle)
        tri = std::tanh (tri * 1.15) / std::tanh (1.15);

        // Smooth modulation a bit (LFO filter in analog path)
        lastMod += 0.12 * (tri - lastMod);
        const double mod = lastMod * depthAmt;

        // ---- Delay time (BBD clock → delay) ----
        // Center delay ~7.5 ms, swing ± a few ms with depth
        // MN3007 1024 stages: delay ≈ 1024 / (2 * fclock)
        // Typical chorus clocks put delay in ~4–15 ms range
        const double centerMs = 7.2;
        const double swingMs  = 4.8;   // full depth swing
        double delayMs = centerMs + mod * swingMs;
        delayMs = clamp (delayMs, 1.5, 18.0);
        const double delaySamp = delayMs * 0.001 * fs;

        // ---- Write input (with light pre-emphasis + soft BBD drive) ----
        double x = vin;
        // Soft drive into “BBD”
        x = std::tanh (x * 1.35) / 1.15;
        // Pre-emphasis residual (highs slightly forward before delay)
        const double emp = preEmp.process (x);
        x = x + 0.22 * (emp - x);

        delayBuf[(size_t) writePos] = x;

        // ---- Fractional read (linear for now; can upgrade to hermite) ----
        double readPos = (double) writePos - delaySamp;
        while (readPos < 0.0) readPos += (double) maxDelaySamples;
        const int i0 = (int) readPos;
        const int i1 = (i0 + 1) % maxDelaySamples;
        const double frac = readPos - (double) i0;
        double delayed = delayBuf[(size_t) i0] * (1.0 - frac) + delayBuf[(size_t) i1] * frac;

        writePos = (writePos + 1) % maxDelaySamples;

        // Reconstruction filter (BBD output character)
        delayed = recon.process (delayed);

        // Very mild BBD “grain” / even-order (subtle)
        delayed = delayed + 0.04 * delayed * delayed * (delayed > 0.0 ? 1.0 : -1.0);

        // ---- Mix ----
        double out = dryGain * vin + wetGain * delayed;
        out = outLp.process (out);

        // Soft output ceiling
        out = std::tanh (out * 1.05);
        return out;
    }

private:
    Settings settings;
    double fs = 44100.0;
    double lfoHz = 1.0;
    double lfoPhase = 0.0;
    double depthAmt = 0.5;
    double wetGain = 0.5;
    double dryGain = 0.85;
    double lastMod = 0.0;

    std::vector<double> delayBuf;
    int maxDelaySamples = 1;
    int writePos = 0;

    OnePole preEmp;
    TwoPole recon;
    OnePole outLp;
};
} // namespace chorus
