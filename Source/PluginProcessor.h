#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

enum ParamIndex
{
    pStartFreq, pEndFreq, pKeyTrack, pTune, pPitchDecay, pPitchCurve,
    pFmAmount, pFmRatio, pHold, pAmpDecay, pClickLevel, pClickTone,
    pScreechLevel, pScreechFreq, pScreechDecay, pDissonance,
    pDrive, pDistType, pDark, pCeiling, pOutput,
    NumParams
};

extern const char* const kParamIds[NumParams];

class DarkKickAudioProcessor : public juce::AudioProcessor
{
public:
    DarkKickAudioProcessor();
    ~DarkKickAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DarkKick"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    struct Voice
    {
        bool active = false;
        double t = 0, ph = 0, fmPh = 0, scPh = 0, disPh = 0;
        float vel = 1.0f, endF = 50.0f, clickLP = 0.0f;
    };

    void trigger (int note, float velocity, const float* v);
    float renderVoice (const float* v);

    std::atomic<float>* params[NumParams] {};
    Voice voice;
    juce::Random rng;

    double sr = 44100.0;
    int maxBlock = 512;
    float driveLin = 1.0f;
    float dcX = 0.0f, dcY = 0.0f, dcR = 0.999f;
    int currentProgram = 0;

    juce::AudioBuffer<float> mono;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::StateVariableTPTFilter<float> lowpass;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DarkKickAudioProcessor)
};
