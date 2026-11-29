// © 2026 Danvion Michael Grant — all rights reserved
// PluginEditor.cpp — Custom Arp user interface.

#include "PluginEditor.h"

namespace
{
const juce::Colour background { 0xff1b1d23 };
const juce::Colour panel      { 0xff262932 };
const juce::Colour accent     { 0xfff2a33a };
const juce::Colour textColour { 0xffe8e8ea };
const juce::Colour dimText    { 0xff8a8d96 };
} // namespace

CustomArpEditor::CustomArpEditor (CustomArpProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    getLookAndFeel().setColour (juce::Slider::rotarySliderFillColourId, accent);
    getLookAndFeel().setColour (juce::Slider::thumbColourId, accent);
    getLookAndFeel().setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    getLookAndFeel().setColour (juce::ComboBox::backgroundColourId, panel.brighter (0.1f));
    getLookAndFeel().setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    getLookAndFeel().setColour (juce::ToggleButton::tickColourId, accent);

    addChoice (rate, "rate", "Rate");
    addChoice (pattern, "pattern", "Pattern");
    addKnob (octaves, "octaves", "Octaves");
    addKnob (gate, "gate", "Gate");
    addKnob (swing, "swing", "Swing");
    addKnob (velocity, "velocity", "Velocity");
    addKnob (accentEvery, "accentEvery", "Accent Every");
    addKnob (accentAmount, "accentAmount", "Accent Amt");
    addKnob (probability, "probability", "Probability");
    addToggle (latch, "latch", "Latch");

    addToggle (synthOn, "synthOn", "Synth On");
    addChoice (wave, "wave", "Wave");
    addKnob (cutoff, "cutoff", "Cutoff");
    addKnob (release, "release", "Release");
    addKnob (volume, "volume", "Volume");

    setSize (760, 384);
}

void CustomArpEditor::addKnob (Knob& k, const juce::String& id, const juce::String& name)
{
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    k.slider.setColour (juce::Slider::textBoxTextColourId, textColour);
    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, dimText);
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<APVTS::SliderAttachment> (processor.state, id, k.slider);
}

void CustomArpEditor::addChoice (Choice& c, const juce::String& id, const juce::String& name)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (processor.state.getParameter (id)))
        c.box.addItemList (param->choices, 1);
    c.label.setText (name, juce::dontSendNotification);
    c.label.setJustificationType (juce::Justification::centred);
    c.label.setColour (juce::Label::textColourId, dimText);
    addAndMakeVisible (c.box);
    addAndMakeVisible (c.label);
    c.attachment = std::make_unique<APVTS::ComboBoxAttachment> (processor.state, id, c.box);
}

void CustomArpEditor::addToggle (Toggle& t, const juce::String& id, const juce::String& name)
{
    t.button.setButtonText (name);
    t.button.setColour (juce::ToggleButton::textColourId, textColour);
    addAndMakeVisible (t.button);
    t.attachment = std::make_unique<APVTS::ButtonAttachment> (processor.state, id, t.button);
}

void CustomArpEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);

    g.setColour (panel);
    g.fillRoundedRectangle (12.0f, 52.0f, (float) getWidth() - 24.0f, 170.0f, 8.0f);
    g.fillRoundedRectangle (12.0f, 232.0f, (float) getWidth() - 24.0f, 120.0f, 8.0f);

    g.setColour (accent);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("CUSTOM ARP", 20, 12, 300, 30, juce::Justification::centredLeft);

    g.setColour (dimText);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("ARPEGGIATOR", 24, 56, 200, 16, juce::Justification::centredLeft);
    g.drawText ("SYNTH", 24, 236, 200, 16, juce::Justification::centredLeft);

    // Copyright notice drawn into the interface so it appears in screenshots.
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String::fromUTF8 ("\xc2\xa9 2026 Danvion Michael Grant \xe2\x80\x94 all rights reserved"),
                0, getHeight() - 26, getWidth() - 16, 20, juce::Justification::centredRight);
}

void CustomArpEditor::resized()
{
    const int knobW = 82, knobH = 80, labelH = 16;

    auto placeKnob = [&] (Knob& k, int x, int y)
    {
        k.label.setBounds (x, y, knobW, labelH);
        k.slider.setBounds (x, y + labelH, knobW, knobH);
    };
    auto placeChoice = [&] (Choice& c, int x, int y, int w)
    {
        c.label.setBounds (x, y, w, labelH);
        c.box.setBounds (x, y + labelH + 4, w, 26);
    };

    // Arpeggiator panel
    placeChoice (rate, 24, 80, 110);
    placeChoice (pattern, 24, 132, 110);
    latch.button.setBounds (24, 186, 110, 26);

    int x = 150;
    for (auto* k : { &octaves, &gate, &swing, &velocity, &accentEvery, &accentAmount, &probability })
    {
        placeKnob (*k, x, 80);
        x += knobW;
    }

    // Synth panel
    synthOn.button.setBounds (24, 284, 110, 26);
    placeChoice (wave, 150, 262, 110);
    x = 300;
    for (auto* k : { &cutoff, &release, &volume })
    {
        placeKnob (*k, x, 258);
        x += knobW + 10;
    }
}
