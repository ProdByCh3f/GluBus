#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"

class GluBusProcessor : public juce::AudioProcessor
{
public:
    GluBusProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GluBus"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> meterGr { 0.0f };   // max reduction since the UI last read it
    std::atomic<float> meterVu { 0.0f };   // smoothed rectified output, linear
    std::atomic<float> autoGainDb { 0.0f };
    std::atomic<unsigned> blocks { 0 };    // lets the UI notice that processing stopped

    // UI settings, saved with the project but not part of presets
    std::atomic<int> uiTheme { 0 }, uiMeterGr { 1 }, uiScale { 100 };

    juce::String presetName { "Init" };
    static juce::StringArray factoryPresets();
    static juce::File presetFolder();
    void loadFactoryPreset (int);
    bool savePreset (const juce::File&);
    bool loadPreset (const juce::File&);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    glubus::Settings readSettings() const;
    void run (juce::AudioBuffer<float>&, bool bypassed);

    void selectOversampling (int);
    void setParam (const char*, float);
    void resetSoundParams();

    glubus::Compressor comp;
    std::unique_ptr<juce::dsp::Oversampling<float>> os[4]; // off, 2x, 4x, 8x
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> align { 1024 };
    double baseRate = 44100;
    int maxBlock = 0, current = -1, fadeLeft = 0, fadeLength = 1, latency = 0;
    float vuState = 0, vuCoef = 0;
};
