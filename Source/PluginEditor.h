#pragma once
#include "PluginProcessor.h"

class DarkKickEditor : public juce::AudioProcessorEditor
{
public:
    explicit DarkKickEditor (DarkKickAudioProcessor&);
    ~DarkKickEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::SliderParameterAttachment> attachment; // zuletzt -> zuerst zerstört
    };

    void addKnob (int paramIndex, const juce::String& name);

    DarkKickAudioProcessor& proc;
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ComboBox presetBox, distBox;
    juce::ToggleButton keyTrack { "Key Track" };
    juce::Label presetLabel { {}, "Preset" }, distLabel { {}, "Dist" };
    std::unique_ptr<juce::ComboBoxParameterAttachment> distAtt;
    std::unique_ptr<juce::ButtonParameterAttachment> keyAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DarkKickEditor)
};
