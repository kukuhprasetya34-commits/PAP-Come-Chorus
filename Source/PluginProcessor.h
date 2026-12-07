#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "CircuitModel.h"

class ComeChorusProcessor : public juce::AudioProcessor
{
public:
    ComeChorusProcessor();
    ~ComeChorusProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PAP Come Chorus"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 3; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    void loadFactoryPreset (int index);

private:
    chorus::Settings readSettings() const;

    std::array<chorus::Model, 2> models;
    chorus::Settings lastSettings;
    bool settingsValid = false;
    int currentProgram = 0;

    juce::SmoothedValue<float> inSmooth, outSmooth;
    std::vector<float> inGain, outGain;
    double sr = 44100.0;

    std::atomic<float> *pRate, *pDepth, *pMix, *pInTrim, *pOutTrim, *pActive;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ComeChorusProcessor)
};
