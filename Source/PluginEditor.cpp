#include "PluginEditor.h"

namespace
{
    const juce::Colour kBg   (0xff0b0b0d);
    const juce::Colour kRed  (0xffc4161c);
    const juce::Colour kText (0xffd8d8d8);
}

void DarkKickEditor::addKnob (int idx, const juce::String& name)
{
    auto k = std::make_unique<Knob>();
    auto* p = proc.apvts.getParameter (kParamIds[idx]);

    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, kRed);
    k->slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    k->slider.setColour (juce::Slider::textBoxTextColourId, kText);
    k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->slider.setDoubleClickReturnValue (true, (double) p->convertFrom0to1 (p->getDefaultValue()));
    k->slider.textFromValueFunction = [p] (double val)
    {
        auto text = p->getText (p->convertTo0to1 ((float) val), 8);
        return text + " " + p->getLabel();
    };

    k->label.setText (name, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setColour (juce::Label::textColourId, kText);

    k->attachment = std::make_unique<juce::SliderParameterAttachment> (
        *static_cast<juce::RangedAudioParameter*> (p), k->slider);

    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    knobs.push_back (std::move (k));
}

DarkKickEditor::DarkKickEditor (DarkKickAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    const int order[] = { pStartFreq, pEndFreq, pTune, pPitchDecay, pPitchCurve, pFmAmount, pFmRatio,
                          pHold, pAmpDecay, pClickLevel, pClickTone, pScreechLevel, pScreechFreq, pScreechDecay,
                          pDissonance, pDrive, pDark, pCeiling, pOutput };
    for (int idx : order)
        addKnob (idx, proc.apvts.getParameter (kParamIds[idx])->getName (32));

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };

    auto* dp = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (kParamIds[pDistType]));
    distBox.addItemList (dp->choices, 1);
    distAtt = std::make_unique<juce::ComboBoxParameterAttachment> (*dp, distBox);

    keyAtt = std::make_unique<juce::ButtonParameterAttachment> (
        *proc.apvts.getParameter (kParamIds[pKeyTrack]), keyTrack);
    keyTrack.setColour (juce::ToggleButton::textColourId, kText);
    keyTrack.setColour (juce::ToggleButton::tickColourId, kRed);

    for (auto* l : { &presetLabel, &distLabel })
    {
        l->setColour (juce::Label::textColourId, kText);
        addAndMakeVisible (l);
    }
    addAndMakeVisible (presetBox);
    addAndMakeVisible (distBox);
    addAndMakeVisible (keyTrack);

    setSize (780, 520);
}

void DarkKickEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kRed);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("DARK KICK", 16, 8, 240, 36, juce::Justification::centredLeft);
    g.setColour (kText.withAlpha (0.5f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Uptempo Horror Kick Generator", 16, 38, 240, 16, juce::Justification::centredLeft);
    g.setColour (kRed.withAlpha (0.6f));
    g.drawLine (16.0f, 62.0f, (float) getWidth() - 16.0f, 62.0f, 1.0f);
}

void DarkKickEditor::resized()
{
    auto top = getLocalBounds().removeFromTop (60).reduced (10, 14);
    top.removeFromLeft (250);
    presetLabel.setBounds (top.removeFromLeft (50));
    presetBox.setBounds (top.removeFromLeft (150));
    top.removeFromLeft (20);
    distLabel.setBounds (top.removeFromLeft (35));
    distBox.setBounds (top.removeFromLeft (110));
    top.removeFromLeft (20);
    keyTrack.setBounds (top.removeFromLeft (110));

    auto area = getLocalBounds().withTrimmedTop (70).reduced (10);
    const int cols = 7, rows = 3;
    const int cw = area.getWidth() / cols, ch = area.getHeight() / rows;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto cell = juce::Rectangle<int> (area.getX() + (int) (i % cols) * cw,
                                          area.getY() + (int) (i / cols) * ch, cw, ch).reduced (4);
        knobs[i]->label.setBounds (cell.removeFromTop (18));
        knobs[i]->slider.setBounds (cell);
    }
}
