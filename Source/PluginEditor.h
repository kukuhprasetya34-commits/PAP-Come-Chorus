#pragma once
#include "PluginProcessor.h"

namespace Skin
{
    static const juce::Colour chassis   { 0xff1a1a1a };
    static const juce::Colour purple    { 0xff4a2d8a };
    static const juce::Colour purpleHi  { 0xff6b45b5 };
    static const juce::Colour text      { 0xfff5f5f5 };
    static const juce::Colour silver    { 0xffc8c8c8 };
    static const char* const  logo      = "COME CHORUS";
    static const char* const  byline    = "By. Prase Audio Project";
}

class PedalLNF : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
};

class ComeChorusEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ComeChorusEditor (ComeChorusProcessor&);
    ~ComeChorusEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    ComeChorusProcessor& proc;
    PedalLNF lnf;

    juce::Slider rateKnob, depthKnob, mixKnob;
    juce::Slider inSlider, outSlider;
    juce::ToggleButton foot;
    juce::ComboBox presetBox;

    std::unique_ptr<SA> rateAtt, depthAtt, mixAtt, inAtt, outAtt;
    std::unique_ptr<BA> footAtt;

    bool ledOn = true;
    juce::Image bg;
    void buildBackground();
    void presetChanged();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ComeChorusEditor)
};
