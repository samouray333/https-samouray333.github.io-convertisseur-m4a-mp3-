#include "PluginEditor.h"

using namespace juce;
using theme::fr;

//==============================================================================
DynamicNotchEditor::DynamicNotchEditor (DynamicNotchProcessor& p)
    : AudioProcessorEditor (&p), proc (p), display (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (display);

    struct Def { const char *id, *name, *suffix, *tip; };
    static const Def defs[] = {
        { "fmin",         "Freq min",      " Hz", "Fréquence la plus basse traitée (modes Peigne et Auto)" },
        { "fmax",         "Freq max",      " Hz", "Fréquence la plus haute traitée (modes Peigne et Auto)" },
        { "step",         "Step",          " Hz", "Écart entre deux bandes du peigne (mode Peigne)" },
        { "qNarrow",      "Q narrow",      "",    "Finesse du filtre de détection : plus haut = plus étroit" },
        { "qWide",        "Q wide",        "",    "Largeur de la zone de référence autour de chaque bande" },
        { "threshold",    "Threshold",     " dB", "Dépassement minimal avant d'agir. Plus haut = plus sélectif" },
        { "envelopeMs",   "Envelope",      " ms", "Lissage de la mesure : plus long = plus stable, plus lent" },
        { "patience",     "Patience",      " s",  "Mode Auto : durée d'un pic avant d'agir. Plus long = épargne les notes tenues" },
        { "maxReduction", "Max reduction", " dB", "Plafond de réduction par bande" },
        { "slope",        "Slope",         "",    "Réduction appliquée par dB de dépassement" },
        { "smooth",       "Smooth",        " dB", "Adoucit les résonances larges (voix nasillarde, cymbales dures). 0 = coupé" },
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
               Group { fr ("Détection"),        { 3, 4, 5, 6, 7 }, {} },
               Group { fr ("Réduction"),        { 8, 9, 10, 11 }, {} } };

    mode.addItemList ({ fr ("10 bandes préréglées"), "Peigne complet", fr ("Auto (cherche les pics)"), fr ("Manuel (à la souris)") }, 1);
    mode.onChange = [this] { chooseMode(); };
    mode.setTitle ("Mode");
    addAndMakeVisible (mode);
    addAndMakeVisible (enable);
    for (auto* b : { &presetButton, &abButton, &undoButton, &redoButton, &freezeButton, &deltaButton, &linkButton })
        addAndMakeVisible (b);
    deltaButton.setClickingTogglesState (true);
    linkButton.setClickingTogglesState (true);
    linkButton.setColour (TextButton::buttonOnColourId, theme::accent.darker (0.6f));
    deltaButton.setTooltip (fr ("Fait entendre uniquement ce que le traitement enlève"));
    linkButton.setTooltip (fr ("Applique la même réduction à gauche et à droite"));
    undoButton.setTooltip ("Annuler");
    redoButton.setTooltip (fr ("Rétablir"));
    freezeButton.setTooltip (fr ("Garde les bandes affichées et passe en mode Manuel pour les régler une à une"));
    undoButton.onClick   = [this] { proc.undo.undo(); };
    redoButton.onClick   = [this] { proc.undo.redo(); };
    freezeButton.onClick = [this] { proc.freezeBands(); };
    abButton.setTooltip (fr ("Compare deux réglages : A et B"));
    enableAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "enable", enable);
    deltaAttachment  = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "delta", deltaButton);
    linkAttachment   = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "stereoLink", linkButton);
    proc.undo.clearUndoHistory();
    otherSlot = presets::capture (proc);
    presetButton.onClick = [this] { showPresets(); };
    abButton.onClick = [this] { toggleAB(); };

    timerCallback();
    startTimerHz (10);

    setResizable (true, true);
    setResizeLimits (1020, 430, 1600, 1000);
    setSize (jlimit (1020, 1600, (int) proc.apvts.state.getProperty ("uiWidth", 1060)),
             jlimit (430, 1000, (int) proc.apvts.state.getProperty ("uiHeight", 560)));
}

DynamicNotchEditor::~DynamicNotchEditor()
{
    setLookAndFeel (nullptr);
}

void DynamicNotchEditor::timerCallback()
{
    const int current = proc.getCoreParams().mode;
    if (! mode.isPopupActive())
        mode.setSelectedId (current + 1, dontSendNotification);

    // Les réglages sans effet dans le mode choisi sont grisés.
    const bool automatic = current == DynamicNotchCore::modeAuto, comb = current == DynamicNotchCore::modeComb,
               manual = current == DynamicNotchCore::modeManual;
    auto show = [this] (size_t i, bool active)
    {
        knobs[i].slider.setEnabled (active);
        knobs[i].slider.setAlpha (active ? 1.0f : 0.35f);
        knobs[i].label.setAlpha (active ? 1.0f : 0.35f);
    };
    show (0, comb || automatic);
    show (1, comb || automatic);
    show (2, comb);
    show (7, automatic);
    show (8, ! manual);              // en manuel, chaque bande a son plafond

    undoButton.setEnabled (proc.undo.canUndo());
    redoButton.setEnabled (proc.undo.canRedo());
    freezeButton.setEnabled (! manual);
}

void DynamicNotchEditor::chooseMode()
{
    auto set = [this] (const char* id, bool on)
    {
        auto* p = proc.apvts.getParameter (id);
        if ((p->getValue() > 0.5f) == on)
            return;
        p->beginChangeGesture();
        p->setValueNotifyingHost (on ? 1.0f : 0.0f);
        p->endChangeGesture();
    };
    const int choice = mode.getSelectedId() - 1;
    proc.undo.beginNewTransaction();
    set ("manual", choice == DynamicNotchCore::modeManual);
    set ("autoDetect", choice == DynamicNotchCore::modeAuto);
    if (choice <= DynamicNotchCore::modeComb)
        set ("mode", choice == DynamicNotchCore::modeComb);
}

void DynamicNotchEditor::toggleAB()
{
    auto current = presets::capture (proc);
    presets::apply (proc, otherSlot);
    otherSlot = std::move (current);
    abButton.setButtonText (abButton.getButtonText() == "A" ? "B" : "A");
}

void DynamicNotchEditor::showPresets()
{
    PopupMenu menu;
    menu.addSectionHeader ("Usine");
    for (auto& preset : presets::factory())
        menu.addItem (fr (preset.name), [this, &preset] { presets::apply (proc, preset.values); });

    const auto files = presets::userFiles();
    if (! files.isEmpty())
        menu.addSectionHeader (fr ("Mes préréglages"));
    for (auto& file : files)
        menu.addItem (file.getFileNameWithoutExtension(), [this, file]
        {
            presets::Values values;
            if (presets::load (file, values))
                presets::apply (proc, values);
            else
                AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, fr ("Préréglage illisible"), file.getFullPathName(), "OK", this);
        });

    menu.addSeparator();
    menu.addItem (fr ("Enregistrer sous..."), [this] { savePreset(); });
    if (! files.isEmpty())
        menu.addItem (fr ("Ouvrir le dossier"), [] { presets::folder().revealToUser(); });

    menu.setLookAndFeel (&look);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton).withDeletionCheck (*this));
}

void DynamicNotchEditor::savePreset()
{
    presets::folder().createDirectory();
    chooser = std::make_unique<FileChooser> (fr ("Enregistrer le préréglage"), presets::folder().getChildFile (fr ("Mon réglage.dnpreset")), "*.dnpreset");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& c)
    {
        if (c.getResult() != File() && ! presets::save (c.getResult().withFileExtension ("dnpreset"), presets::capture (proc)))
            AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, fr ("Enregistrement impossible"), c.getResult().getFullPathName(), "OK", this);
    });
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
    top.removeFromLeft (138);
    enable.setBounds (top.removeFromLeft (84));
    auto place = [&top] (Component& c, int w) { c.setBounds (top.removeFromLeft (w)); top.removeFromLeft (8); };
    place (mode, 196);
    place (presetButton, 112);
    place (abButton, 36);
    place (undoButton, 34);
    place (redoButton, 34);
    place (freezeButton, 62);
    deltaButton.setBounds (top.removeFromRight (142));
    top.removeFromRight (8);
    linkButton.setBounds (top.removeFromRight (100));

    area.reduce (16, 0);
    area.removeFromBottom (16);
    auto controls = area.removeFromBottom (jmax (180, area.getHeight() * 45 / 100));
    area.removeFromBottom (12);
    display.setBounds (area);

    const int gap = 10, unit = (controls.getWidth() - 2 * gap) / 12;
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
