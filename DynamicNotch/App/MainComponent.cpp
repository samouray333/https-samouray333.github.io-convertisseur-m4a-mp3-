#include "MainComponent.h"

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
WaveformView::WaveformView (AudioFormatManager& f, AudioTransportSource& t)
    : thumbnail (512, f, cache), transport (t)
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
    const double length = transport.getLengthInSeconds();
    if (length > 0.0)
    {
        transport.setPosition (jlimit (0.0, length, length * e.position.x / jmax (1, getWidth())));
        repaint();
    }
}

void WaveformView::paint (Graphics& g)
{
    g.setColour (theme::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

    if (thumbnail.getTotalLength() <= 0.0)
    {
        g.setColour (theme::dim);
        g.setFont (theme::font (16.0f));
        g.drawText (fr ("Glissez un fichier audio ici, ou cliquez sur Ouvrir"), getLocalBounds(), Justification::centred);
        return;
    }
    g.setColour (theme::accent.withAlpha (0.75f));
    thumbnail.drawChannels (g, getLocalBounds().reduced (0, 6), 0.0, thumbnail.getTotalLength(), 0.95f);

    const double length = transport.getLengthInSeconds();
    if (length > 0.0)
    {
        g.setColour (theme::warm);
        g.fillRect ((float) (transport.getCurrentPosition() / length * getWidth()), 0.0f, 2.0f, (float) getHeight());
    }
}

//==============================================================================
class MainComponent::ExportThread : public Thread
{
public:
    ExportThread (AudioFormatManager& f, File in, File out, DynamicNotchCore::Params p, int b)
        : Thread ("Export"), formats (f), input (std::move (in)), output (std::move (out)), params (p), bits (b) {}
    ~ExportThread() override { stopThread (10000); }

    void run() override
    {
        result = OfflineRenderer::render (formats, input, output, params, bits, [this] (double v)
        {
            done = v;
            return ! threadShouldExit();
        });
    }

    AudioFormatManager& formats;
    const File input, output;
    const DynamicNotchCore::Params params;
    const int bits;
    std::atomic<double> done { 0.0 };
    OfflineRenderer::Result result;
};

//==============================================================================
MainComponent::MainComponent (PropertiesFile& s, bool openAudioDevice) : settings (s)
{
    setLookAndFeel (&look);
    formats.registerBasicFormats();

    if (auto xml = settings.getXmlValue ("parameters"))
        if (xml->hasTagName (processor.apvts.state.getType()))
            processor.apvts.replaceState (ValueTree::fromXml (*xml));

    // Bandes visibles dès l'ouverture, avant tout périphérique audio.
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    editor.reset (processor.createEditor());
    editor->setResizable (false, false);
    addAndMakeVisible (*editor);

    for (auto* c : std::initializer_list<Component*> { &waveform, &openButton, &playButton, &stopButton, &originalButton,
                                                      &exportButton, &audioButton, &bitsBox, &fileLabel, &timeLabel })
        addAndMakeVisible (c);
    addChildComponent (progressBar);

    openButton.setTooltip ("Ctrl+O");
    playButton.setTooltip ("Espace");
    exportButton.setTooltip ("Ctrl+E");
    originalButton.setTooltip (fr ("Touche O. Compare avec le son d'origine, sans effet sur l'export"));
    openButton.onClick     = [this] { chooseFile(); };
    playButton.onClick     = [this] { togglePlay(); };
    stopButton.onClick     = [this] { player.transport.stop(); player.transport.setPosition (0.0); waveform.repaint(); };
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
    setSize (960, 740);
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
    settings.setValue ("bits", bitsBox.getSelectedId());
    settings.saveIfNeeded();
}

void MainComponent::playWithoutDevice (double seconds)
{
    constexpr int block = 512;
    constexpr double rate = 48000.0;
    player.prepareToPlay (block, rate);
    player.transport.start();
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

    const double rate = reader->sampleRate;
    const auto info = String (reader->numChannels == 1 ? "mono" : fr ("stéréo")) + ", " + String (rate / 1000.0, 1) + " kHz";
    readerSource = std::make_unique<AudioFormatReaderSource> (reader.release(), true);
    player.transport.setSource (readerSource.get(), 32768, &readAhead, rate, 2);

    currentFile = file;
    settings.setValue ("lastFolder", file.getParentDirectory().getFullPathName());
    fileLabel.setText (file.getFileName() + "  (" + info + ")", dontSendNotification);
    waveform.setFile (file);
    updateButtons();
    return true;
}

void MainComponent::updateButtons()
{
    const bool loaded = readerSource != nullptr, busy = exporter != nullptr;
    playButton.setButtonText (player.transport.isPlaying() ? "Pause" : "Lecture");
    playButton.setEnabled (loaded);
    stopButton.setEnabled (loaded);
    openButton.setEnabled (! busy);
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
                           : format (player.transport.getCurrentPosition()) + " / " + format (player.transport.getLengthInSeconds()),
                       dontSendNotification);
    if (exporter != nullptr)
    {
        progress = exporter->done;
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
            || player.transport.getCurrentPosition() >= player.transport.getLengthInSeconds() - 0.01)
            player.transport.setPosition (0.0);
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
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& c)
    {
        if (c.getResult() != File())
            loadFile (c.getResult());
    });
}

void MainComponent::chooseExport()
{
    if (readerSource == nullptr || exporter != nullptr)
        return;
    if (! processor.getCoreParams().enabled)
    {
        message (fr ("Traitement désactivé"), fr ("La case Enable est décochée : l'export serait identique à l'original. "
                                                  "Cochez-la puis relancez l'export."), true);
        return;
    }

    const File folder (settings.getValue ("exportFolder", currentFile.getParentDirectory().getFullPathName()));
    chooser = std::make_unique<FileChooser> (fr ("Exporter le fichier traité"),
        folder.getChildFile (currentFile.getFileNameWithoutExtension() + "_DynamicNotch.wav"), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c)
    {
        if (c.getResult() == File() || exporter != nullptr)
            return;
        const auto out = c.getResult().withFileExtension ("wav");
        settings.setValue ("exportFolder", out.getParentDirectory().getFullPathName());
        progress = 0.0;
        exporter = std::make_unique<ExportThread> (formats, currentFile, out, processor.getCoreParams(), bitsBox.getSelectedId());
        exporter->startThread();
        updateButtons();
    });
}

void MainComponent::finishExport()
{
    const std::unique_ptr<ExportThread> done (std::move (exporter));
    updateButtons();
    const auto& r = done->result;

    if (r.cancelled)
        return;
    if (! r.ok())
    {
        message (fr ("L'export a échoué"), r.error, true);
        return;
    }

    auto bands = r.bands;
    std::sort (bands.begin(), bands.end(), [] (auto& a, auto& b) { return a.meanReductionDb > b.meanReductionDb; });
    String text = done->output.getFullPathName() + "\n\n" + fr ("Bandes les plus réduites (moyenne) :\n");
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
        loadFile (File (files[0]));
    else
        message (fr ("Un fichier à la fois"), fr ("Déposez un seul fichier audio."), true);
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
