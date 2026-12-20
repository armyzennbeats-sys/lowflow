#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include "Presets.h"
#include "Synth.h"
#include "FX.h"

class LowFlowProcessor : public juce::AudioProcessor,
                         private juce::Timer
{
public:
    LowFlowProcessor();
    ~LowFlowProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LowFlow"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // --- presets & favourites (message thread)
    int  getPresetIndex() const;
    void setPresetIndex (int index);
    bool isFavourite (int index) const;
    void toggleFavourite (int index);

    // --- FX order and drawn sidechain (message thread writes, audio thread reads)
    std::array<int, lowflow::NumFx> getFxOrder() const;
    void setFxOrder (const std::array<int, lowflow::NumFx>& order);
    std::array<float, 16> getScCustom() const;
    void setScCustom (const std::array<float, 16>& pts);

    std::atomic<float> scPhase { 0.0f };    // for the UI playhead
    std::atomic<float> scGainNow { 1.0f };

    static juce::String fxPrefix (int id);

private:
    juce::AudioProcessorEditor* createEditor() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void applyPresetShape (int index);
    lowflow::Controls readControls() const;
    lowflow::FxParams readFx (int id) const;
    void loadFavourites();
    void saveFavourites();

    lowflow::Synth synth;
    lowflow::ErosionFx erosion;
    lowflow::DistortionFx distortion;
    lowflow::DelayFx delay;
    lowflow::ReverbFx reverb;
    lowflow::ChorusFx chorus;
    lowflow::PhaserFx phaser;
    juce::dsp::LinkwitzRileyFilter<float> bendLow, bendHigh;
    juce::dsp::StateVariableTPTFilter<float> breakHp;

    std::array<std::atomic<int>, lowflow::NumFx> fxOrder;
    std::array<std::atomic<float>, 16> scCustom;
    double sampleRate = 44100.0;
    double freePpq = 0.0;
    float scGainSmoothed = 1.0f;
    int lastPresetSeen = -1;
    bool suppressShapeOnce = false;
    juce::StringArray favourites;
    std::unique_ptr<juce::PropertiesFile> settingsFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowFlowProcessor)
};
