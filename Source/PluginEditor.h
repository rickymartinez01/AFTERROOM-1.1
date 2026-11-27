#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AfterroomAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AfterroomAudioProcessorEditor(AfterroomAudioProcessor&);
    ~AfterroomAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct LabeledKnob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addKnob(const juce::String& name, const juce::String& paramId);

    AfterroomAudioProcessor& audio;
    juce::Label title, subtitle;
    juce::ComboBox mode, space;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttach, spaceAttach;
    std::vector<std::unique_ptr<LabeledKnob>> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AfterroomAudioProcessorEditor)
};
