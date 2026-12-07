#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout ComeChorusProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "rate", 1 }, "Rate",
                 NormalisableRange<float> (0.f, 1.f, 0.001f), 0.35f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "depth", 1 }, "Depth",
                 NormalisableRange<float> (0.f, 1.f, 0.001f), 0.70f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                 NormalisableRange<float> (0.f, 1.f, 0.001f), 0.55f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "intrim", 1 }, "Input",
                 NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f,
                 AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "outtrim", 1 }, "Output",
                 NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f,
                 AudioParameterFloatAttributes().withLabel ("dB")));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "active", 1 }, "Active", true));
    return { p.begin(), p.end() };
}

ComeChorusProcessor::ComeChorusProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  AudioChannelSet::stereo(), true)
                        .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pRate    = apvts.getRawParameterValue ("rate");
    pDepth   = apvts.getRawParameterValue ("depth");
    pMix     = apvts.getRawParameterValue ("mix");
    pInTrim  = apvts.getRawParameterValue ("intrim");
    pOutTrim = apvts.getRawParameterValue ("outtrim");
    pActive  = apvts.getRawParameterValue ("active");
}

const String ComeChorusProcessor::getProgramName (int index)
{
    switch (index)
    {
        case 1:  return "Deep Wave";
        case 2:  return "Shimmer";
        default: return "Init";
    }
}

void ComeChorusProcessor::setCurrentProgram (int index)
{
    index = jlimit (0, getNumPrograms() - 1, index);
    if (index == currentProgram && index != 0) return;
    currentProgram = index;
    loadFactoryPreset (index);
}

void ComeChorusProcessor::loadFactoryPreset (int index)
{
    auto setF = [this] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    };

    switch (index)
    {
        case 1: // Deep Wave – slow, heavy depth (classic SC vibe)
            setF ("rate",  0.22f);
            setF ("depth", 0.92f);
            setF ("mix",   0.58f);
            break;
        case 2: // Shimmer – faster, lighter
            setF ("rate",  0.62f);
            setF ("depth", 0.45f);
            setF ("mix",   0.50f);
            break;
        default:
            setF ("rate",  0.35f);
            setF ("depth", 0.70f);
            setF ("mix",   0.55f);
            break;
    }
}

bool ComeChorusProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo())
           && out == l.getMainInputChannelSet();
}

chorus::Settings ComeChorusProcessor::readSettings() const
{
    chorus::Settings s;
    s.rate  = (double) pRate->load();
    s.depth = (double) pDepth->load();
    s.mix   = (double) pMix->load();
    s.bypass = false;
    return s;
}

void ComeChorusProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    inGain.assign  ((size_t) samplesPerBlock, 1.f);
    outGain.assign ((size_t) samplesPerBlock, 1.f);
    inSmooth.reset  (sr, 0.03);
    outSmooth.reset (sr, 0.03);
    inSmooth.setCurrentAndTargetValue  (Decibels::decibelsToGain (pInTrim->load()));
    outSmooth.setCurrentAndTargetValue (Decibels::decibelsToGain (pOutTrim->load()));

    lastSettings = readSettings();
    settingsValid = true;
    for (auto& m : models)
    {
        m.prepare (sr);
        m.update (lastSettings);
        m.reset();
    }
}

void ComeChorusProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int numCh = jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);

    if (pActive->load() < 0.5f) return;
    if ((int) inGain.size() < n) { inGain.resize ((size_t) n); outGain.resize ((size_t) n); }

    const auto s = readSettings();
    if (! settingsValid || ! (s == lastSettings))
    {
        for (auto& m : models) m.update (s);
        lastSettings = s;
        settingsValid = true;
    }

    inSmooth.setTargetValue  (Decibels::decibelsToGain (pInTrim->load()));
    outSmooth.setTargetValue (Decibels::decibelsToGain (pOutTrim->load()));
    for (int i = 0; i < n; ++i)
    {
        inGain[(size_t) i]  = inSmooth.getNextValue();
        outGain[(size_t) i] = outSmooth.getNextValue();
    }

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        auto& m = models[(size_t) ch];
        for (int i = 0; i < n; ++i)
        {
            float x = d[i] * inGain[(size_t) i];
            float y = (float) m.process ((double) x);
            d[i] = y * outGain[(size_t) i];
        }
    }
}

AudioProcessorEditor* ComeChorusProcessor::createEditor()
{
    return new ComeChorusEditor (*this);
}

void ComeChorusProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
    {
        xml->setAttribute ("program", currentProgram);
        copyXmlToBinary (*xml, dest);
    }
}

void ComeChorusProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            currentProgram = xml->getIntAttribute ("program", 0);
            apvts.replaceState (ValueTree::fromXml (*xml));
        }
    }
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ComeChorusProcessor(); }
