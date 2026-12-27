#pragma once
#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"
#include "Theme.h"

/** Spectre avant/après et barres de réduction par bande, sur un axe logarithmique commun. */
class SpectrumDisplay : public juce::Component, private juce::Timer
{
public:
    explicit SpectrumDisplay (DynamicNotchProcessor&);
    ~SpectrumDisplay() override;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hovered = -1; }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    static constexpr int order = 13, size = 1 << order;    // 8192 points, environ 6 Hz à 48 kHz
    using Levels = std::array<float, size / 2>;

    void timerCallback() override;
    void readTap();
    void analyse (const std::vector<float>& history, Levels&);
    juce::Rectangle<float> plotArea() const;
    float xForHz (float hz) const;
    float hzForX (float x) const;
    int numShownBands() const;
    float shownBandHz (int i) const;
    int bandAt (juce::Point<float>) const;
    float reductionScale() const;
    juce::Path makePath (const Levels&, juce::Rectangle<float> area) const;

    DynamicNotchProcessor& proc;
    juce::dsp::FFT fft { order };
    juce::dsp::WindowingFunction<float> window { (size_t) size, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> historyBefore = std::vector<float> (size), historyAfter = std::vector<float> (size),
                       work = std::vector<float> (size * 2);
    Levels before, after;
    std::array<float, DynamicNotchCore::maxBands> shown {};
    std::array<float, DynamicNotchCore::maxBands> wideShown {};
    int hovered = -1, dragged = -1;
};
