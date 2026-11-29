// © 2026 Danvion Michael Grant — all rights reserved
// PluginEditor.h — Custom Arp user interface.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class CustomArpEditor : public juce::AudioProcessorEditor
{
public:
    explicit CustomArpEditor (CustomArpProcessor&);
    ~CustomArpEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };

    struct Choice
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
    };

    struct Toggle
    {
        juce::ToggleButton button;
        std::unique_ptr<APVTS::ButtonAttachment> attachment;
    };

    void addKnob (Knob&, const juce::String& id, const juce::String& name);
    void addChoice (Choice&, const juce::String& id, const juce::String& name);
    void addToggle (Toggle&, const juce::String& id, const juce::String& name);

    CustomArpProcessor& processor;

    Choice rate, pattern, wave;
    Knob octaves, gate, swing, velocity, accentEvery, accentAmount, probability, cutoff, release, volume;
    Toggle latch, synthOn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomArpEditor)
};
