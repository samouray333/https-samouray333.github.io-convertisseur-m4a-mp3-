#include "MainComponent.h"
#include "Presets.h"

using namespace juce;
using theme::fr;

//==============================================================================
void PlayerSource::prepareToPlay (int blockSize, double sampleRate)
{
    transport.prepareToPlay (blockSize, sampleRate);
    scratch.setSize (2, jmax (1, blockSize));
    proc.setPlayConfigDetails (2, 2, sampleRate, blockSize);
    proc.prepareToPlay (sampleRate, blockSize);
}

void PlayerSource::releaseResources()
{
    transport.releaseResources();
}

void PlayerSource::getNextAudioBlock (const AudioSourceChannelInfo& info)
{
    auto process = [this] (AudioBuffer<float>& b)
    {
        if (listenToOriginal.load()) proc.processBlockBypassed (b, midi);
        else                         proc.processBlock (b, midi);
    };

    if (info.buffer->getNumChannels() >= 2)
    {
        transport.getNextAudioBlock (info);
        AudioBuffer<float> view (info.buffer->getArrayOfWritePointers(), 2, info.startSample, info.numSamples);
        process (view);
        return;
    }

    // Sortie audio mono : traitement en stéréo, puis mélange des deux canaux.
    for (int done = 0; done < info.numSamples;)
    {
        const int n = jmin (info.numSamples - done, scratch.getNumSamples());
        if (n <= 0)
            break;
        AudioBuffer<float> view (scratch.getArrayOfWritePointers(), 2, 0, n);
        transport.getNextAudioBlock ({ &view, 0, n });
        process (view);
        info.buffer->copyFrom (0, info.startSample + done, view, 0, 0, n);
        info.buffer->addFrom (0, info.startSample + done, view, 1, 0, n);
        info.buffer->applyGain (0, info.startSample + done, n, 0.5f);
        done += n;
    }
}

//==============================================================================
WaveformView::WaveformView (AudioFormatManager& f) : thumbnail (512, f, cache)
{
    thumbnail.addChangeListener (this);
    startTimerHz (30);
}

WaveformView::~WaveformView() { thumbnail.removeChangeListener (this); }

void WaveformView::setFile (const File& file)
{
    thumbnail.setSource (new FileInputSource (file));
    repaint();
}

void WaveformView::mouseDrag (const MouseEvent& e)
{
    if (length <= 0.0 || (! selecting && std::abs (e.getDistanceFromDragStartX()) < 6))
        return;
    selecting = true;
    loop = Range<double>::between (secondsAt ((float) e.getMouseDownX()), secondsAt (e.position.x));
    repaint();
}

void WaveformView::mouseUp (const MouseEvent& e)
{
    if (length <= 0.0)
        return;
    if (selecting)
    {
        selecting = false;
        if (loop.getLength() < 0.1)            // trop court pour être voulu
            loop = {};
        if (onLoop) onLoop (loop);
    }
    else if (e.getNumberOfClicks() > 1 && ! loop.isEmpty())
    {
        loop = {};
        if (onLoop) onLoop (loop);
    }
    else if (onSeek)
        onSeek (secondsAt (e.position.x));
    repaint();
}

void WaveformView::paint (Graphics& g)
{
    g.setColour (theme::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

    if (thumbnail.getTotalLength() <= 0.0)
    {
        g.setColour (theme::dim);
        g.setFont (theme::font (16.0f));
        g.drawText (fr ("Glissez un fichier ici pour l'écouter, ou plusieurs pour les traiter d'un coup"), getLocalBounds(), Justification::centred);
        return;
    }
    g.setColour (theme::accent.withAlpha (0.75f));
    thumbnail.drawChannels (g, getLocalBounds().reduced (0, 6), 0.0, thumbnail.getTotalLength(), 0.95f);

    if (length > 0.0)
    {
        if (! loop.isEmpty())
        {
            const auto x1 = (float) (loop.getStart() / length * getWidth()), x2 = (float) (loop.getEnd() / length * getWidth());
            g.setColour (theme::warm.withAlpha (0.18f));
            g.fillRect (x1, 0.0f, x2 - x1, (float) getHeight());
        }
        g.setColour (theme::warm);
        g.fillRect ((float) (position() / length * getWidth()), 0.0f, 2.0f, (float) getHeight());
    }
}

//==============================================================================
class MainComponent::ExportThread : public Thread
{
public:
    ExportThread (AudioFormatManager& f, Array<File> in, Array<File> out, DynamicNotchCore::Params p, int b)
        : Thread ("Export"), inputs (std::move (in)), outputs (std::move (out)), bits (b), formats (f), params (p) {}
    ~ExportThread() override { stopThread (10000); }

    void run() override
    {
        for (int i = 0; i < inputs.size() && ! threadShouldExit(); ++i)
            results.push_back (OfflineRenderer::render (formats, inputs[i], outputs[i], params, bits, [this, i] (double v)
            {
                done = (i + v) / inputs.size();
                return ! threadShouldExit();
            }));
    }

    const Array<File> inputs, outputs;
    const int bits;
    std::atomic<double> done { 0.0 };
    std::vector<OfflineRenderer::Result> results;       // à lire une fois le thread terminé

private:
    AudioFormatManager& formats;
    const DynamicNotchCore::Params params;
};

//==============================================================================
MainComponent::MainComponent (PropertiesFile& s, bool openAudioDevice) : settings (s)
{
    setLookAndFeel (&look);
    formats.registerBasicFormats();

    if (auto xml = settings.getXmlValue ("parameters"); xml != nullptr && xml->hasTagName (processor.apvts.state.getType()))
        processor.apvts.replaceState (ValueTree::fromXml (*xml));
    else                                                     // premier lancement : Auto convient à tous les sons
        for (auto& preset : presets::factory())
            if (String (preset.name) == "Auto")
                presets::apply (processor, preset.values);
    processor.apvts.copyState();                             // tout est écrit : rien à annuler à l'ouverture
    processor.undo.clearUndoHistory();

    // Bandes visibles dès l'ouverture, avant tout périphérique audio.
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    editor.reset (processor.createEditor());
    editor->setResizable (false, false);
    addAndMakeVisible (*editor);

    for (auto* c : std::initializer_list<Component*> { &waveform, &openButton, &recentButton, &playButton, &stopButton, &originalButton,
                                                      &exportButton, &audioButton, &bitsBox, &fileLabel, &timeLabel })
        addAndMakeVisible (c);
    addChildComponent (progressBar);

    openButton.setTooltip ("Ctrl+O");
    playButton.setTooltip ("Espace");
    exportButton.setTooltip ("Ctrl+E");
    originalButton.setTooltip (fr ("Touche O. Compare avec le son d'origine, sans effet sur l'export"));
    openButton.onClick     = [this] { chooseFile(); };
    playButton.onClick     = [this] { togglePlay(); };
    recentButton.onClick   = [this] { showRecentFiles(); };
    stopButton.onClick     = [this] { player.transport.stop(); player.transport.setPosition (waveform.loop.getStart()); waveform.repaint(); };
    waveform.position      = [this] { return playPosition(); };
    waveform.onLoop        = [this] (Range<double> range) { setLoop (range); };
    waveform.onSeek        = [this] (double t)
    {
        // Au-delà d'une boucle active, on revient à son début.
        player.transport.setPosition (! waveform.loop.isEmpty() && t >= waveform.loop.getEnd() ? waveform.loop.getStart() : t);
    };
    waveform.setTooltip (fr ("Clic : se déplacer. Glisser : répéter un passage. Double-clic : arrêter la répétition."));
    recentFiles.restoreFromString (settings.getValue ("recentFiles"));
    recentFiles.setMaxNumberOfItems (12);
    originalButton.onClick = [this] { toggleOriginal(); };
    audioButton.onClick    = [this] { showAudioSettings(); };
    exportButton.onClick   = [this]
    {
        if (exporter != nullptr) exporter->signalThreadShouldExit();
        else                     chooseExport();
    };

    bitsBox.addItem ("WAV 16 bits", 16);
    bitsBox.addItem ("WAV 24 bits", 24);
    bitsBox.addItem ("WAV 32 bits flottant", 32);
    bitsBox.addItem ("FLAC 16 bits", 116);
    bitsBox.addItem ("FLAC 24 bits", 124);
    bitsBox.setSelectedId (settings.getIntValue ("bits", 24), dontSendNotification);
    if (bitsBox.getSelectedId() == 0)
        bitsBox.setSelectedId (24, dontSendNotification);

    fileLabel.setText (fr ("Aucun fichier chargé"), dontSendNotification);
    fileLabel.setMinimumHorizontalScale (1.0f);
    timeLabel.setJustificationType (Justification::centredRight);
    timeLabel.setColour (Label::textColourId, theme::dim);

    readAhead.startThread();
    player.transport.addChangeListener (this);

    if (openAudioDevice)
    {
        const auto error = devices.initialise (0, 2, settings.getXmlValue ("audioDevice").get(), true);
        if (error.isNotEmpty() || devices.getCurrentAudioDevice() == nullptr)
            fileLabel.setText (fr ("Aucune sortie audio : l'export reste possible. Voir le bouton Audio."), dontSendNotification);
        sourcePlayer.setSource (&player);
        devices.addAudioCallback (&sourcePlayer);
    }

    setWantsKeyboardFocus (true);
    updateButtons();
    startTimerHz (15);
    setSize (1080, 800);
}

MainComponent::~MainComponent()
{
    exporter.reset();
    saveSettings();
    devices.removeAudioCallback (&sourcePlayer);
    sourcePlayer.setSource (nullptr);
    player.transport.removeChangeListener (this);
    player.transport.setSource (nullptr);
    processor.editorBeingDeleted (editor.get());
    editor.reset();
    setLookAndFeel (nullptr);
}

void MainComponent::saveSettings()
{
    if (auto xml = processor.apvts.copyState().createXml())
        settings.setValue ("parameters", xml.get());
    if (auto xml = devices.createStateXml())
        settings.setValue ("audioDevice", xml.get());
    settings.setValue ("recentFiles", recentFiles.toString());
    settings.setValue ("bits", bitsBox.getSelectedId());
    settings.saveIfNeeded();
}

void MainComponent::playWithoutDevice (double seconds)
{
    constexpr int block = 512;
    constexpr double rate = 48000.0;
    if (! player.transport.isPlaying())
    {
        player.prepareToPlay (block, rate);
        player.transport.start();
    }
    AudioBuffer<float> buffer (2, block);
    for (int i = 0; i < roundToInt (seconds * rate / block); ++i)
    {
        player.getNextAudioBlock ({ &buffer, 0, block });
        if (i % 16 == 0)
            Thread::sleep (1);      // laisse la lecture anticipée suivre
    }
}

bool MainComponent::loadFile (const File& file)
{
    std::unique_ptr<AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr)
    {
        message ("Fichier non reconnu", fr ("Impossible de lire « ") + file.getFileName()
                 + fr (" ». Formats acceptés : WAV, AIFF, FLAC, OGG, et MP3/WMA sous Windows."), true);
        return false;
    }
    if (reader->numChannels > 2)
    {
        message ("Fichier multicanal", fr ("Seuls les fichiers mono et stéréo sont pris en charge."), true);
        return false;
    }

    player.transport.stop();
    player.transport.setSource (nullptr);
    loopSource.reset();

    const double rate = reader->sampleRate;
    const auto info = String (reader->numChannels == 1 ? "mono" : fr ("stéréo")) + ", " + String (rate / 1000.0, 1) + " kHz";
    fileRate = rate;
    waveform.length = (double) reader->lengthInSamples / rate;
    waveform.loop = {};
    readerSource = std::make_unique<AudioFormatReaderSource> (reader.release(), true);
    setLoop ({});
    player.transport.setPosition (0.0);

    currentFile = file;
    settings.setValue ("lastFolder", file.getParentDirectory().getFullPathName());
    recentFiles.addFile (file);
    loadedText = file.getFileName() + "  (" + info + ")";
    fileLabel.setText (loadedText, dontSendNotification);
    waveform.setFile (file);
    updateButtons();
    return true;
}

// La source est reconstruite : les données déjà lues en avance ne valent plus rien.
void MainComponent::setLoop (Range<double> range)
{
    if (readerSource == nullptr)
        return;
    const bool wasPlaying = player.transport.isPlaying();
    const double at = loopSource != nullptr ? playPosition() : 0.0;

    player.transport.setSource (nullptr);
    loopSource = std::make_unique<LoopSource> (*readerSource, (int64) (range.getStart() * fileRate), (int64) (range.getEnd() * fileRate));
    player.transport.setSource (loopSource.get(), 32768, &readAhead, fileRate, 2);
    player.transport.setPosition (range.isEmpty() || range.contains (at) ? at : range.getStart());
    if (wasPlaying)
        player.transport.start();
}

double MainComponent::playPosition() const
{
    const double t = player.transport.getCurrentPosition();
    return loopSource != nullptr ? (double) loopSource->fold ((int64) (t * fileRate)) / fileRate : t;
}

void MainComponent::showRecentFiles()
{
    recentFiles.removeNonExistentFiles();
    PopupMenu menu;
    recentFiles.createPopupMenuItems (menu, 1, false, true);
    if (recentFiles.getNumFiles() == 0)
        menu.addItem (1000, fr ("Aucun fichier récent"), false);
    menu.setLookAndFeel (&look);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (recentButton).withDeletionCheck (*this), [this] (int id)
    {
        if (id > 0 && id <= recentFiles.getNumFiles() && ! isExporting())
            loadFile (recentFiles.getFile (id - 1));
    });
}

void MainComponent::updateButtons()
{
    const bool loaded = readerSource != nullptr, busy = exporter != nullptr;
    playButton.setButtonText (player.transport.isPlaying() ? "Pause" : "Lecture");
    playButton.setEnabled (loaded);
    stopButton.setEnabled (loaded);
    openButton.setEnabled (! busy);
    recentButton.setEnabled (! busy);
    bitsBox.setEnabled (! busy);
    exportButton.setEnabled (loaded);
    exportButton.setButtonText (busy ? "Annuler" : "Exporter...");
    progressBar.setVisible (busy);
    timeLabel.setVisible (! busy);
}

void MainComponent::timerCallback()
{
    auto format = [] (double s) { const int t = (int) s; return String (t / 60) + ":" + String (t % 60).paddedLeft ('0', 2); };
    timeLabel.setText (readerSource == nullptr ? String()
                           : format (playPosition()) + " / " + format (waveform.length),
                       dontSendNotification);
    if (exporter != nullptr)
    {
        progress = exporter->done;
        if (const int total = exporter->inputs.size(); total > 1)
        {
            const int current = jlimit (0, total - 1, (int) (exporter->done * total));
            fileLabel.setText ("Export " + String (current + 1) + "/" + String (total) + " : " + exporter->inputs[current].getFileName(), dontSendNotification);
        }
        if (! exporter->isThreadRunning())
            finishExport();
    }
}

void MainComponent::togglePlay()
{
    if (readerSource == nullptr)
        return;
    if (player.transport.isPlaying())
        player.transport.stop();
    else
    {
        if (player.transport.hasStreamFinished()
            || playPosition() >= waveform.length - 0.01)
            player.transport.setPosition (waveform.loop.getStart());
        player.transport.start();
    }
    updateButtons();
}

void MainComponent::toggleOriginal()
{
    const bool original = ! player.listenToOriginal.load();
    player.listenToOriginal = original;
    originalButton.setToggleState (original, dontSendNotification);
}

void MainComponent::chooseFile()
{
    chooser = std::make_unique<FileChooser> ("Ouvrir un fichier audio",
        File (settings.getValue ("lastFolder", File::getSpecialLocation (File::userMusicDirectory).getFullPathName())),
        formats.getWildcardForAllFormats());
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::canSelectMultipleItems, [this] (const FileChooser& c)
    {
        const auto files = c.getResults();
        if (files.size() == 1)     loadFile (files[0]);
        else if (files.size() > 1) chooseBatchFolder (files);
    });
}

bool MainComponent::readyToExport()
{
    if (exporter != nullptr)
        return false;
    if (processor.getCoreParams().enabled)
        return true;
    message (fr ("Traitement désactivé"), fr ("La case Enable est décochée : l'export serait identique à l'original. "
                                              "Cochez-la puis relancez l'export."), true);
    return false;
}

void MainComponent::startExport (Array<File> inputs, Array<File> outputs)
{
    auto params = processor.getCoreParams();
    params.delta = false;          // l'écoute du retiré ne sert qu'à régler, jamais à exporter
    progress = 0.0;
    exporter = std::make_unique<ExportThread> (formats, std::move (inputs), std::move (outputs), params, bitsBox.getSelectedId() % 100);
    exporter->startThread();
    updateButtons();
}

void MainComponent::chooseExport()
{
    if (readerSource == nullptr || ! readyToExport())
        return;

    const File folder (settings.getValue ("exportFolder", currentFile.getParentDirectory().getFullPathName()));
    chooser = std::make_unique<FileChooser> (fr ("Exporter le fichier traité"),
        folder.getChildFile (currentFile.getFileNameWithoutExtension() + "_DynamicNotch." + exportExtension()), "*." + exportExtension());
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c)
    {
        if (c.getResult() == File() || exporter != nullptr)
            return;
        const auto out = c.getResult().withFileExtension (exportExtension());
        settings.setValue ("exportFolder", out.getParentDirectory().getFullPathName());
        startExport ({ currentFile }, { out });
    });
}

void MainComponent::chooseBatchFolder (Array<File> inputs)
{
    if (! readyToExport())
        return;

    chooser = std::make_unique<FileChooser> (fr ("Dossier où exporter les ") + String (inputs.size()) + " fichiers",
        File (settings.getValue ("exportFolder", inputs[0].getParentDirectory().getFullPathName())));
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this, inputs] (const FileChooser& c)
    {
        const auto folder = c.getResult();
        if (folder == File() || exporter != nullptr)
            return;
        settings.setValue ("exportFolder", folder.getFullPathName());

        Array<File> outputs;       // jamais d'écrasement : « nom_DynamicNotch (2).wav » si le nom est pris
        for (auto& in : inputs)
        {
            const auto name = in.getFileNameWithoutExtension() + "_DynamicNotch";
            auto out = folder.getChildFile (name + "." + exportExtension());
            for (int i = 2; out.exists() || outputs.contains (out); ++i)
                out = folder.getChildFile (name + " (" + String (i) + ")." + exportExtension());
            outputs.add (out);
        }
        startExport (inputs, outputs);
    });
}

void MainComponent::showBatchReport (const ExportThread& batch)
{
    int ok = 0;
    String problems;
    for (size_t i = 0; i < batch.results.size(); ++i)
    {
        const auto& r = batch.results[i];
        const auto name = batch.inputs[(int) i].getFileName();
        if (r.ok())
            ++ok;
        if (r.error.isNotEmpty())
            problems << "\n" << name << " : " << r.error;
        else if (r.ok() && batch.bits != 32 && r.peakDb > 0.0f)
            problems << "\n" << name << fr (" : saturé, baissez Output Gain ou exportez en 32 bits flottant");
    }
    const bool complete = ok == batch.inputs.size();
    String text = String (ok) + " fichier(s) sur " + String (batch.inputs.size()) + fr (" exportés dans :\n")
                + batch.outputs[0].getParentDirectory().getFullPathName();
    if (problems.isNotEmpty())
        text << "\n" << problems;
    message (complete ? fr ("Export terminé") : fr ("Export incomplet"), text, ! complete || problems.isNotEmpty());
}

void MainComponent::finishExport()
{
    const std::unique_ptr<ExportThread> done (std::move (exporter));
    updateButtons();

    if (done->inputs.size() > 1)
    {
        fileLabel.setText (loadedText.isEmpty() ? fr ("Aucun fichier chargé") : loadedText, dontSendNotification);
        showBatchReport (*done);
        return;
    }
    if (done->results.empty() || done->results[0].cancelled)
        return;

    const auto& r = done->results[0];
    if (! r.ok())
    {
        message (fr ("L'export a échoué"), r.error, true);
        return;
    }

    auto bands = r.bands;
    std::sort (bands.begin(), bands.end(), [] (auto& a, auto& b) { return a.meanReductionDb > b.meanReductionDb; });
    String text = done->outputs[0].getFullPathName() + "\n\n"
                + (bands.empty() ? fr ("Aucun pic à corriger n'a été trouvé.\n") : fr ("Bandes les plus réduites (moyenne) :\n"));
    for (size_t i = 0; i < jmin ((size_t) 5, bands.size()); ++i)
        text << "  " << String (roundToInt (bands[i].freq)) << " Hz : -" << String (bands[i].meanReductionDb, 1) << " dB\n";
    text << fr ("\nCrête de sortie : ") << String (r.peakDb, 1) << " dBFS";

    const bool clipped = done->bits != 32 && r.peakDb > 0.0f;
    if (clipped)
        text << fr ("\n\nAttention : la crête dépasse 0 dBFS, le fichier sature. Baissez Output Gain ou exportez en 32 bits flottant.");
    message (clipped ? fr ("Export terminé, mais saturé") : fr ("Export terminé"), text, clipped);
}

void MainComponent::showAudioSettings()
{
    auto selector = std::make_unique<AudioDeviceSelectorComponent> (devices, 0, 0, 2, 2, false, false, true, false);
    selector->setSize (500, 300);
    DialogWindow::LaunchOptions o;
    o.content.setOwned (selector.release());
    o.dialogTitle = "Sortie audio";
    o.dialogBackgroundColour = theme::background;
    o.componentToCentreAround = this;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void MainComponent::message (const String& title, const String& text, bool warning)
{
    AlertWindow::showAsync (MessageBoxOptions()
                                .withIconType (warning ? MessageBoxIconType::WarningIcon : MessageBoxIconType::InfoIcon)
                                .withTitle (title).withMessage (text).withButton ("OK").withAssociatedComponent (this),
                            nullptr);
}

void MainComponent::filesDropped (const StringArray& files, int, int)
{
    dragging = false;
    repaint();
    if (files.size() == 1)
    {
        loadFile (File (files[0]));
        return;
    }
    Array<File> inputs;
    for (auto& path : files)
        if (const File file (path); file.existsAsFile())
            inputs.add (file);
    if (! inputs.isEmpty())
        chooseBatchFolder (inputs);
}

bool MainComponent::keyPressed (const KeyPress& key)
{
    if (key == KeyPress::spaceKey)                                      { togglePlay(); return true; }
    if (key == KeyPress ('o', ModifierKeys::commandModifier, 0))        { if (! isExporting()) chooseFile(); return true; }
    if (key == KeyPress ('e', ModifierKeys::commandModifier, 0))        { chooseExport(); return true; }
    if (key == KeyPress ('o'))                                          { toggleOriginal(); return true; }
    return false;
}

void MainComponent::paint (Graphics& g) { g.fillAll (theme::background); }

void MainComponent::paintOverChildren (Graphics& g)
{
    if (dragging)
    {
        g.setColour (theme::accent);
        g.drawRect (getLocalBounds(), 3);
    }
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    auto bar = area.removeFromTop (52).reduced (16, 10);
    auto place = [&bar] (Component& c, int w) { c.setBounds (bar.removeFromLeft (w)); bar.removeFromLeft (8); };
    place (openButton, 90);
    place (recentButton, 84);
    place (playButton, 90);
    place (stopButton, 70);
    place (originalButton, 160);
    audioButton.setBounds (bar.removeFromRight (80));    bar.removeFromRight (8);
    exportButton.setBounds (bar.removeFromRight (110));  bar.removeFromRight (8);
    bitsBox.setBounds (bar.removeFromRight (180));

    auto info = area.removeFromTop (26).reduced (12, 0);
    auto right = info.removeFromRight (180);
    timeLabel.setBounds (right);
    progressBar.setBounds (right.reduced (0, 3));
    fileLabel.setBounds (info);

    waveform.setBounds (area.removeFromTop (jmax (90, area.getHeight() / 5)).reduced (16, 4));
    if (editor != nullptr)
        editor->setBounds (area);
}
