#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"

class ZenithAudioProcessor : public juce::AudioProcessor
{
public:
    ZenithAudioProcessor();
    ~ZenithAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Valpodelica Zenith FM"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return zenith::kNumPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- API para la interfaz
    void loadPreset (int index);
    void mutate();                       // variación aleatoria dentro del estilo
    int  getStyleIndex() const;
    juce::String getPresetDisplayName() const { return presetName; }

    static constexpr int kScopeSize = 4096;
    void copyScope (float* dest, int num) const;   // últimas `num` muestras
    float getActivity() const { return activity.load(); }
    int   getActiveVoices() const { return activeVoices.load(); }
    float getOutputLevel() const { return outLevel.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void setParam (const juce::String& id, float value);
    void renderSynth (juce::dsp::AudioBlock<float>& osBlock, const juce::MidiBuffer& midi, int factor);
    void processChunk (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);
    int maxChunk = 512;
    std::atomic<bool> pendingPanic { false };
    void handleMidi (const juce::MidiMessage& m);

    zenith::VoiceManager voices;
    zenith::PingPongDelay delay;
    zenith::Grit grit;
    juce::Reverb reverb;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;

    juce::SmoothedValue<float> sTimbre, sCutoff, sFold, sWidth, sDrive, sVolume;
    float pitchBend = 0.0f, modWheel = 0.0f;
    double hostSampleRate = 48000.0;
    int lastStyle = -1;

    int currentPreset = 0;
    juce::String presetName { "Laser Grid" };

    std::array<float, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> activity { 0.0f }, outLevel { 0.0f };
    std::atomic<int> activeVoices { 0 };

    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenithAudioProcessor)
};
