#include "PluginEditor.h"
using namespace juce;

void PedalLNF::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                 float start, float end, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float R = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float kr = R * 0.72f;

    // Tick arc
    Path arc;
    arc.addCentredArc (c.x, c.y, R * 0.90f, R * 0.90f, 0.f, start, end, true);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.strokePath (arc, PathStrokeType (1.2f));

    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (float) i / 10.f * (end - start);
        const float r1 = R * 0.90f, r2 = R * (i % 5 == 0 ? 1.02f : 0.94f);
        g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1,
                    c.x + std::sin (a) * r2, c.y - std::cos (a) * r2, i % 5 == 0 ? 1.8f : 1.0f);
    }

    // Shadow
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (Rectangle<float> (kr * 2.15f, kr * 2.05f).withCentre (c + Point<float> (1.5f, 3.5f)));

    // Outer metal
    g.setGradientFill (ColourGradient (Colour (0xff3a3a3a), c.x - kr, c.y - kr,
                                       Colour (0xff0c0c0c), c.x + kr, c.y + kr, true));
    g.fillEllipse (Rectangle<float> (kr * 2.05f, kr * 2.05f).withCentre (c));
    g.setColour (Colour (0xff555555));
    g.drawEllipse (Rectangle<float> (kr * 2.05f, kr * 2.05f).withCentre (c), 1.0f);

    // Knurl
    const int n = 36;
    for (int i = 0; i < n; ++i)
    {
        const float a = (float) i / (float) n * MathConstants<float>::twoPi;
        g.setColour (Colours::white.withAlpha (0.10f + 0.04f * std::sin (a * 3.f)));
        g.drawLine (c.x + std::sin (a) * kr * 0.82f, c.y - std::cos (a) * kr * 0.82f,
                    c.x + std::sin (a) * kr * 0.98f, c.y - std::cos (a) * kr * 0.98f, 1.1f);
    }

    // Cap
    const float cr = kr * 0.78f;
    g.setGradientFill (ColourGradient (Colour (0xff2e2e2e), c.x - cr * 0.4f, c.y - cr * 0.5f,
                                       Colour (0xff101010), c.x + cr * 0.4f, c.y + cr * 0.6f, true));
    g.fillEllipse (Rectangle<float> (cr * 2, cr * 2).withCentre (c));
    g.setColour (Colours::white.withAlpha (0.12f));
    g.fillEllipse (Rectangle<float> (cr * 1.0f, cr * 0.45f).withCentre (c + Point<float> (-cr * 0.15f, -cr * 0.32f)));

    // Pointer
    const float a = start + pos * (end - start);
    Path p;
    p.addRoundedRectangle (-1.8f, -cr * 0.95f, 3.6f, cr * 0.55f, 1.5f);
    g.setColour (Colours::white.withAlpha (0.90f));
    g.fillPath (p, AffineTransform::rotation (a).translated (c.x, c.y));
}

void PedalLNF::drawLinearSlider (Graphics& g, int x, int y, int w, int h,
                                 float sliderPos, float, float,
                                 Slider::SliderStyle, Slider&)
{
    auto track = Rectangle<float> ((float) x + (float) w * 0.35f, (float) y + 4.f,
                                   (float) w * 0.30f, (float) h - 8.f);
    g.setColour (Colour (0xff0a0a0a));
    g.fillRoundedRectangle (track, 3.f);
    g.setColour (Colours::white.withAlpha (0.15f));
    g.drawRoundedRectangle (track, 3.f, 0.8f);

    const float thumbY = sliderPos;
    auto thumb = Rectangle<float> ((float) w * 0.72f, 14.f)
                     .withCentre ({ (float) x + (float) w * 0.5f, thumbY });
    g.setGradientFill (ColourGradient (Colour (0xffe0e0e0), thumb.getX(), thumb.getY(),
                                       Colour (0xff707070), thumb.getRight(), thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 2.5f);
    g.setColour (Colours::black.withAlpha (0.40f));
    g.drawRoundedRectangle (thumb, 2.5f, 0.8f);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.fillRect (thumb.getX() + 2.f, thumb.getY() + 2.f, thumb.getWidth() - 4.f, 2.5f);
}

ComeChorusEditor::ComeChorusEditor (ComeChorusProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    auto setupKnob = [] (Slider& s)
    {
        s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
        s.setScrollWheelEnabled (false);
    };

    setupKnob (rateKnob);
    setupKnob (depthKnob);
    setupKnob (mixKnob);
    rateAtt  = std::make_unique<SA> (p.apvts, "rate",  rateKnob);
    depthAtt = std::make_unique<SA> (p.apvts, "depth", depthKnob);
    mixAtt   = std::make_unique<SA> (p.apvts, "mix",   mixKnob);
    addAndMakeVisible (rateKnob);
    addAndMakeVisible (depthKnob);
    addAndMakeVisible (mixKnob);

    auto setupTrim = [] (Slider& s)
    {
        s.setSliderStyle (Slider::LinearVertical);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        s.setScrollWheelEnabled (false);
    };
    setupTrim (inSlider);
    setupTrim (outSlider);
    inAtt  = std::make_unique<SA> (p.apvts, "intrim",  inSlider);
    outAtt = std::make_unique<SA> (p.apvts, "outtrim", outSlider);
    addAndMakeVisible (inSlider);
    addAndMakeVisible (outSlider);

    foot.setClickingTogglesState (true);
    footAtt = std::make_unique<BA> (p.apvts, "active", foot);
    addAndMakeVisible (foot);

    presetBox.addItem ("Init", 1);
    presetBox.addItem ("Deep Wave", 2);
    presetBox.addItem ("Shimmer", 3);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { presetChanged(); };
    presetBox.setColour (ComboBox::backgroundColourId, Colour (0xff111111));
    presetBox.setColour (ComboBox::textColourId, Skin::text);
    presetBox.setColour (ComboBox::outlineColourId, Skin::purpleHi.withAlpha (0.6f));
    presetBox.setColour (ComboBox::arrowColourId, Skin::purpleHi);
    addAndMakeVisible (presetBox);

    setSize (320, 520);
    startTimerHz (20);
}

ComeChorusEditor::~ComeChorusEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ComeChorusEditor::presetChanged()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1)
        proc.setCurrentProgram (id - 1);
}

void ComeChorusEditor::timerCallback()
{
    const bool now = proc.apvts.getRawParameterValue ("active")->load() > 0.5f;
    if (now != ledOn) { ledOn = now; repaint (200, 40, 60, 50); }

    const int want = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != want)
        presetBox.setSelectedId (want, dontSendNotification);
}

void ComeChorusEditor::resized()
{
    buildBackground();

    presetBox.setBounds (12, 8, 140, 22);

    // Top control row – Depth | Rate | Mix  (Small Clone style: Rate dominant)
    depthKnob.setBounds (Rectangle<int> (70, 70).withCentre ({ 70, 105 }));
    rateKnob.setBounds  (Rectangle<int> (96, 96).withCentre ({ 160, 100 }));
    mixKnob.setBounds   (Rectangle<int> (70, 70).withCentre ({ 250, 105 }));

    // IN / OUT vertical trims – DAW level
    inSlider.setBounds  (18, 200, 36, 120);
    outSlider.setBounds (266, 200, 36, 120);

    // Footswitch
    foot.setBounds (Rectangle<int> (88, 88).withCentre ({ 160, 420 }));
}

void ComeChorusEditor::buildBackground()
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;
    bg = Image (Image::ARGB, w, h, true);
    Graphics g (bg);

    // Outer chassis (black metal)
    g.setGradientFill (ColourGradient (Colour (0xff2a2a2a), 0, 0,
                                       Colour (0xff0c0c0c), 0, (float) h, false));
    g.fillRoundedRectangle (2.f, 2.f, (float) w - 4.f, (float) h - 4.f, 10.f);

    // Fine grit
    Random rnd (2026);
    for (int i = 0; i < 8000; ++i)
    {
        g.setColour ((rnd.nextBool() ? Colours::white : Colours::black)
                         .withAlpha (0.015f + rnd.nextFloat() * 0.03f));
        g.fillEllipse (rnd.nextFloat() * (float) w, rnd.nextFloat() * (float) h,
                       0.8f + rnd.nextFloat(), 0.7f + rnd.nextFloat());
    }

    // Top black faceplate
    g.setColour (Colour (0xff121212));
    g.fillRoundedRectangle (10.f, 34.f, (float) w - 20.f, 130.f, 6.f);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (10.f, 34.f, (float) w - 20.f, 130.f, 6.f, 1.0f);

    // Purple label plate (Small Clone style)
    auto plate = Rectangle<float> (18.f, 175.f, (float) w - 36.f, 185.f);
    g.setGradientFill (ColourGradient (Skin::purpleHi, plate.getX(), plate.getY(),
                                       Skin::purple, plate.getRight(), plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 5.f);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (plate, 5.f, 1.2f);

    // Plate texture lines
    g.setColour (Colours::white.withAlpha (0.04f));
    for (int i = 0; i < 12; ++i)
        g.drawLine (plate.getX() + 8.f, plate.getY() + 12.f + i * 14.f,
                    plate.getRight() - 8.f, plate.getY() + 12.f + i * 14.f, 0.6f);

    // Bottom footswitch well
    g.setColour (Colour (0xff0e0e0e));
    g.fillRoundedRectangle (40.f, 370.f, (float) w - 80.f, 110.f, 8.f);

    // Border
    g.setColour (Colours::black.withAlpha (0.80f));
    g.drawRoundedRectangle (2.f, 2.f, (float) w - 4.f, (float) h - 4.f, 10.f, 2.5f);
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (4.f, 4.f, (float) w - 8.f, (float) h - 8.f, 9.f, 1.0f);
}

void ComeChorusEditor::paint (Graphics& g)
{
    g.fillAll (Colours::black);
    g.drawImageAt (bg, 0, 0);

    // Jack labels
    g.setColour (Skin::text.withAlpha (0.75f));
    g.setFont (Font (FontOptions (10.f, Font::bold)));
    g.drawText ("OUT", 12, 34, 40, 14, Justification::centredLeft);
    g.drawText ("IN",  getWidth() - 40, 34, 36, 14, Justification::centredRight);

    // Knob labels
    g.setColour (Skin::text);
    g.setFont (Font (FontOptions (11.f, Font::bold)));
    g.drawText ("DEPTH", 40, 148, 60, 14, Justification::centred);
    g.drawText ("RATE",  130, 155, 60, 14, Justification::centred);
    g.drawText ("MIX",   220, 148, 60, 14, Justification::centred);

    // IN / OUT trim labels + values
    g.setFont (Font (FontOptions (10.f, Font::bold)));
    g.drawText ("IN",  18, 185, 36, 14, Justification::centred);
    g.drawText ("OUT", 266, 185, 36, 14, Justification::centred);

    const float inV  = (float) inSlider.getValue();
    const float outV = (float) outSlider.getValue();
    g.setColour (Skin::purpleHi);
    g.setFont (Font (FontOptions (9.f, Font::bold)));
    g.drawText ((inV  > 0.05f ? "+" : "") + String (inV,  1), 12, 322, 48, 12, Justification::centred);
    g.drawText ((outV > 0.05f ? "+" : "") + String (outV, 1), 260, 322, 48, 12, Justification::centred);

    // Status LED
    auto led = Rectangle<float> (12.f, 12.f).withCentre ({ 250.f, 55.f });
    g.setColour (Colour (0xff333333));
    g.fillEllipse (led.expanded (3.f));
    g.setGradientFill (ColourGradient (ledOn ? Colour (0xffff5050) : Colour (0xff3a1010),
                                       led.getX(), led.getY(),
                                       ledOn ? Colour (0xffa01010) : Colour (0xff1a0505),
                                       led.getRight(), led.getBottom(), true));
    g.fillEllipse (led);
    if (ledOn)
    {
        g.setColour (Colour (0x30ff3030));
        g.fillEllipse (led.expanded (7.f));
    }
    g.setColour (Skin::text.withAlpha (0.70f));
    g.setFont (Font (FontOptions (9.f, Font::bold)));
    g.drawText ("STATUS", 220, 70, 60, 12, Justification::centred);

    // Purple plate logo – Small Clone style block lettering
    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (28.f, Font::bold)));
    g.drawText ("COME",  40, 210, 240, 32, Justification::centred);
    g.drawText ("CHORUS", 40, 240, 240, 32, Justification::centred);

    g.setFont (Font (FontOptions (11.f, Font::bold)));
    g.setColour (Colours::white.withAlpha (0.85f));
    g.drawText ("PAP FULL-CHORUS", 40, 280, 240, 16, Justification::centred);

    g.setFont (Font (FontOptions (10.f, Font::italic)));
    g.setColour (Colours::white.withAlpha (0.70f));
    g.drawText (Skin::byline, 40, 305, 240, 14, Justification::centred);

    // Bottom brand strip
    g.setColour (Skin::text.withAlpha (0.55f));
    g.setFont (Font (FontOptions (9.f, Font::bold)));
    g.drawText ("PRASE AUDIO PROJECT", 20, 495, getWidth() - 40, 14, Justification::centred);
}
