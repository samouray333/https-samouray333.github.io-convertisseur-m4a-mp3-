#pragma once
#include "PluginProcessor.h"
#include "Theme.h"

/** Barres de réduction en temps réel, une par bande, sur un axe de fréquence logarithmique. */
class ReductionDisplay : public juce::Component, private juce::Timer
{
public:
    explicit ReductionDisplay (DynamicNotchProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    DynamicNotchProcessor& proc;
    std::array<float, DynamicNotchCore::maxBands> shown {};
};

class DynamicNotchEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DynamicNotchEditor (DynamicNotchProcessor&);
    ~DynamicNotchEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    struct Group { juce::String title; std::vector<int> knobs; juce::Rectangle<int> bounds; };

    void timerCallback() override;
    void resetToDefaults();

    theme::Look look;
    DynamicNotchProcessor& proc;
    ReductionDisplay display;
    std::array<Knob, 10> knobs;
    std::array<Group, 3> groups;
    juce::ToggleButton enable { "Enable" };
    juce::ComboBox mode;
    juce::TextButton reset { theme::fr ("Réglages par défaut") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicNotchEditor)
};
