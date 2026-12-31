#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Fet.h"
#include "Presets.h"

class Processor final : public juce::AudioProcessor {
  public:
    Processor();
    const juce::String getName() const override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return .25; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor *createEditor() override;
    juce::AudioProcessorEditor *createEditor(const juce::File &presetDirectory);
    struct Selection {
        juce::String name;
        presets::Values baseline{};
    };
    Selection currentPreset() const;
    void selectPreset(Selection);
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    bool supportsExternalKey() const { return wrapperType != wrapperType_Standalone; }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override { resetNeeded = true; }
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    juce::AudioProcessorParameter *getBypassParameter() const override { return bypass; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "User"; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> attenuation{0}, outputRms{0};

  private:
    juce::CriticalSection selectionLock;
    Selection selection;
    void run(juce::AudioBuffer<float> &, bool);
    fet::Engine<> engine;
    std::atomic<bool> resetNeeded{true};
    std::atomic<float> *controls[9]{};
    juce::AudioProcessorParameter *bypass = nullptr;
};
