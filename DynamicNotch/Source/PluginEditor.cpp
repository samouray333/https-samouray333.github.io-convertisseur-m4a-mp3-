#include "PluginEditor.h"

using namespace juce;
using theme::fr;

//==============================================================================
ReductionDisplay::ReductionDisplay (DynamicNotchProcessor& p) : proc (p)
{
    setOpaque (true);
    startTimerHz (30);
}

void ReductionDisplay::timerCallback()
{
    const auto& core = proc.getCore();
    for (int i = 0; i < core.getNumBands(); ++i)
    {
        auto& s = shown[(size_t) i];
        const float now = core.getBandReductionDb (i);
        s = now > s ? now : jmax (now, s * 0.85f);     // montée directe, retombée douce
    }
    repaint();
}

void ReductionDisplay::paint (Graphics& g)
{
    g.fillAll (theme::panel);
    auto area = getLocalBounds().toFloat().reduced (12.0f, 8.0f);
    auto axis = area.removeFromBottom (18.0f);
    area.removeFromLeft (44.0f);
    area.removeFromTop (6.0f);
    area.removeFromBottom (8.0f);

    const auto p = proc.getCoreParams();
    const float scale = jmax (1.0f, p.maxReductionDb);
    auto xFor = [&] (float f) { return area.getX() + area.getWidth() * std::log (f / 1000.0f) / std::log (20.0f); };

    g.setFont (theme::font (12.0f));
    for (float f : { 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
    {
        const float x = xFor (f);
        g.setColour (theme::outline);
        g.drawVerticalLine (roundToInt (x), area.getY(), area.getBottom());
        g.setColour (theme::dim);
        g.drawText (String (roundToInt (f / 1000.0f)) + " kHz",
                    Rectangle<float> (jmin (x - 25.0f, axis.getRight() - 50.0f), axis.getY(), 50.0f, axis.getHeight()),
                    Justification::centred);
    }
    for (int i = 0; i <= 2; ++i)
    {
        const float y = area.getY() + area.getHeight() * (float) i / 2.0f;
        g.setColour (theme::outline);
        g.drawHorizontalLine (roundToInt (y), area.getX(), area.getRight());
        g.setColour (theme::dim);
        g.drawText (i == 0 ? String ("0 dB") : String (-scale * (float) i / 2.0f, 1),
                    Rectangle<float> (area.getX() - 48.0f, y - 8.0f, 42.0f, 16.0f), Justification::centredRight);
    }

    const auto& core = proc.getCore();
    const int n = core.getNumBands();
    const float width = n > 100 ? 2.0f : n > 20 ? 4.0f : 9.0f;
    for (int i = 0; i < n; ++i)
    {
        const float x = xFor (core.getBandFrequency (i));
        const float h = area.getHeight() * jlimit (0.0f, 1.0f, shown[(size_t) i] / scale);
        g.setColour (p.enabled ? theme::accent : theme::dim);
        g.fillRect (Rectangle<float> (x - width * 0.5f, area.getY(), width, jmax (2.0f, h)));
    }

    g.setColour (theme::dim);
    if (n == 0)
        g.drawText (fr ("Lancez la lecture pour voir la réduction par bande"), area, Justification::centred);
    else if (! p.enabled)
        g.drawText (fr ("Traitement désactivé"), area, Justification::centred);
}

//==============================================================================
DynamicNotchEditor::DynamicNotchEditor (DynamicNotchProcessor& p)
    : AudioProcessorEditor (&p), proc (p), display (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (display);

    struct Def { const char *id, *name, *suffix, *tip; };
    static const Def defs[] = {
        { "fmin",         "Freq min",      " Hz", "Borne basse du peigne (mode Peigne)" },
        { "fmax",         "Freq max",      " Hz", "Borne haute du peigne (mode Peigne)" },
        { "step",         "Step",          " Hz", "Écart entre deux bandes du peigne (mode Peigne)" },
        { "qNarrow",      "Q narrow",      "",    "Finesse du filtre de détection : plus haut = plus étroit" },
        { "qWide",        "Q wide",        "",    "Largeur de la zone de référence autour de chaque bande" },
        { "threshold",    "Threshold",     " dB", "Dépassement minimal avant d'agir. Plus haut = plus sélectif" },
        { "envelopeMs",   "Envelope",      " ms", "Lissage de la mesure : plus long = plus stable, plus lent" },
        { "maxReduction", "Max reduction", " dB", "Plafond de réduction par bande" },
        { "slope",        "Slope",         "",    "Réduction appliquée par dB de dépassement" },
        { "outputGain",   "Output Gain",   " dB", "Compensation de niveau en sortie" },
    };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setTooltip (fr (defs[i].tip));
        k.slider.setTitle (defs[i].name);
        k.label.setText (defs[i].name, dontSendNotification);
        k.label.setJustificationType (Justification::centred);
        k.label.setFont (theme::font (14.0f));
        k.label.setColour (Label::textColourId, theme::dim);
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
        k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, defs[i].id, k.slider);
        k.slider.setTextValueSuffix (defs[i].suffix);
    }
    groups = { Group { "Bandes",                { 0, 1, 2 }, {} },
               Group { fr ("Détection"),        { 3, 4, 5, 6 }, {} },
               Group { fr ("Réduction"),        { 7, 8, 9 }, {} } };

    mode.addItemList ({ fr ("10 bandes préréglées"), "Peigne complet" }, 1);
    mode.setTitle ("Mode");
    addAndMakeVisible (mode);
    addAndMakeVisible (enable);
    addAndMakeVisible (reset);
    modeAttachment   = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "mode", mode);
    enableAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "enable", enable);
    reset.onClick = [this] { resetToDefaults(); };

    timerCallback();
    startTimerHz (10);

    setResizable (true, true);
    setResizeLimits (760, 430, 1600, 1000);
    setSize (jlimit (760, 1600, (int) proc.apvts.state.getProperty ("uiWidth", 900)),
             jlimit (430, 1000, (int) proc.apvts.state.getProperty ("uiHeight", 500)));
}

DynamicNotchEditor::~DynamicNotchEditor()
{
    setLookAndFeel (nullptr);
}

void DynamicNotchEditor::timerCallback()
{
    const bool comb = proc.getCoreParams().mode == 1;
    for (size_t i = 0; i < 3; ++i)
    {
        knobs[i].slider.setEnabled (comb);
        knobs[i].slider.setAlpha (comb ? 1.0f : 0.35f);
        knobs[i].label.setAlpha (comb ? 1.0f : 0.35f);
    }
}

void DynamicNotchEditor::resetToDefaults()
{
    for (auto* param : proc.getParameters())
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getDefaultValue());
        param->endChangeGesture();
    }
}

void DynamicNotchEditor::paint (Graphics& g)
{
    g.fillAll (theme::background);
    g.setColour (theme::text);
    g.setFont (theme::font (20.0f, true));
    g.drawText ("DynamicNotch", 16, 0, 180, 48, Justification::centredLeft);

    for (auto& group : groups)
    {
        g.setColour (theme::panel);
        g.fillRoundedRectangle (group.bounds.toFloat(), 6.0f);
        g.setColour (theme::text);
        g.setFont (theme::font (15.0f, true));
        g.drawText (group.title, group.bounds.reduced (12, 6).removeFromTop (20), Justification::centredLeft);
    }
}

void DynamicNotchEditor::resized()
{
    auto area = getLocalBounds();
    auto top = area.removeFromTop (48).reduced (16, 9);
    top.removeFromLeft (180);
    enable.setBounds (top.removeFromLeft (90));
    mode.setBounds (top.removeFromLeft (220));
    reset.setBounds (top.removeFromRight (170));

    area.reduce (16, 0);
    area.removeFromBottom (16);
    auto controls = area.removeFromBottom (jmax (180, area.getHeight() * 45 / 100));
    area.removeFromBottom (12);
    display.setBounds (area);

    const int gap = 10, unit = (controls.getWidth() - 2 * gap) / 10;
    for (auto& group : groups)
    {
        group.bounds = controls.removeFromLeft (&group == &groups.back() ? controls.getWidth()
                                                                       : unit * (int) group.knobs.size());
        controls.removeFromLeft (gap);
        auto inner = group.bounds.reduced (4, 8);
        inner.removeFromTop (22);
        const int w = inner.getWidth() / (int) group.knobs.size();
        for (int k : group.knobs)
        {
            auto cell = inner.removeFromLeft (w);
            knobs[(size_t) k].label.setBounds (cell.removeFromTop (20));
            knobs[(size_t) k].slider.setTextBoxStyle (Slider::TextBoxBelow, false, w - 4, 20);
            knobs[(size_t) k].slider.setBounds (cell);
        }
    }

    proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
    proc.apvts.state.setProperty ("uiHeight", getHeight(), nullptr);
}
