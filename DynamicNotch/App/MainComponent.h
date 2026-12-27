#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "OfflineRenderer.h"
#include "PluginProcessor.h"
#include "Theme.h"

/** Lecteur de fichier -> DynamicNotch -> sortie audio. */
class PlayerSource : public juce::AudioSource
{
public:
    explicit PlayerSource (DynamicNotchProcessor& p) : proc (p) {}
    void prepareToPlay (int blockSize, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo&) override;

    juce::AudioTransportSource transport;
    std::atomic<bool> listenToOriginal { false };

private:
    DynamicNotchProcessor& proc;
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> scratch;
};

/** Lit un fichier et répète, si demandé, le passage [start, end[ sans coupure.
    La position reçue avance toujours : elle est repliée sur le passage ici. */
class LoopSource : public juce::PositionableAudioSource
{
public:
    LoopSource (juce::PositionableAudioSource& s, juce::int64 start, juce::int64 end) : source (s), loopStart (start), loopEnd (end) {}

    bool loops() const { return loopEnd > loopStart; }
    juce::int64 fold (juce::int64 p) const { return loops() && p >= loopEnd ? loopStart + (p - loopEnd) % (loopEnd - loopStart) : p; }

    void prepareToPlay (int n, double rate) override              { source.prepareToPlay (n, rate); }
    void releaseResources() override                              { source.releaseResources(); }
    void setNextReadPosition (juce::int64 p) override             { position = p; }
    juce::int64 getNextReadPosition() const override              { return position; }
    juce::int64 getTotalLength() const override                   { return loops() ? (juce::int64) 1 << 40 : source.getTotalLength(); }
    bool isLooping() const override                               { return false; }
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& info) override
    {
        for (int done = 0; done < info.numSamples;)
        {
            const auto from = fold (position);
            auto n = info.numSamples - done;
            if (loops() && from < loopEnd)
                n = (int) juce::jmin ((juce::int64) n, loopEnd - from);
            source.setNextReadPosition (from);
            source.getNextAudioBlock ({ info.buffer, info.startSample + done, n });
            position += n;
            done += n;
        }
    }

private:
    juce::PositionableAudioSource& source;
    const juce::int64 loopStart, loopEnd;
    juce::int64 position = 0;
};

class WaveformView : public juce::Component, public juce::SettableTooltipClient, private juce::ChangeListener, private juce::Timer
{
public:
    explicit WaveformView (juce::AudioFormatManager&);
    ~WaveformView() override;
    void setFile (const juce::File&);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<double()> position = [] { return 0.0; };       // secondes
    std::function<void (double)> onSeek;
    std::function<void (juce::Range<double>)> onLoop;            // vide = plus de boucle
    double length = 0.0;
    juce::Range<double> loop;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
    void timerCallback() override { if (const auto p = position(); ! juce::approximatelyEqual (p, lastPosition)) { lastPosition = p; repaint(); } }
    double secondsAt (float x) const { return juce::jlimit (0.0, length, length * x / juce::jmax (1, getWidth())); }

    juce::AudioThumbnailCache cache { 4 };
    juce::AudioThumbnail thumbnail;
    double lastPosition = 0.0;
    bool selecting = false;
};

class MainComponent : public juce::Component, public juce::FileDragAndDropTarget,
                      private juce::Timer, private juce::ChangeListener
{
public:
    /** openAudioDevice = false : utilisé pour les captures d'écran automatiques. */
    MainComponent (juce::PropertiesFile&, bool openAudioDevice);
    ~MainComponent() override;

    bool loadFile (const juce::File&);
    void saveSettings();
    void playWithoutDevice (double seconds);     // captures et tests : lit le fichier sans carte son
    bool isExporting() const { return exporter != nullptr; }

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override { return ! isExporting(); }
    void fileDragEnter (const juce::StringArray&, int, int) override { dragging = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragging = false; repaint(); }
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    class ExportThread;

    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override { updateButtons(); }
    void updateButtons();
    void chooseFile();
    void setLoop (juce::Range<double>);
    double playPosition() const;
    void showRecentFiles();
    juce::String exportExtension() const { return bitsBox.getSelectedId() > 100 ? "flac" : "wav"; }
    void togglePlay();
    void toggleOriginal();
    void chooseExport();
    void chooseBatchFolder (juce::Array<juce::File>);
    bool readyToExport();
    void startExport (juce::Array<juce::File> inputs, juce::Array<juce::File> outputs);
    void showBatchReport (const ExportThread&);
    void finishExport();
    void showAudioSettings();
    void message (const juce::String& title, const juce::String& text, bool warning);

    theme::Look look;
    juce::PropertiesFile& settings;
    juce::AudioFormatManager formats;
    DynamicNotchProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor;

    PlayerSource player { processor };
    juce::TimeSliceThread readAhead { "Lecture anticipee" };
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    std::unique_ptr<LoopSource> loopSource;
    double fileRate = 44100.0;
    juce::AudioSourcePlayer sourcePlayer;
    juce::AudioDeviceManager devices;

    WaveformView waveform { formats };
    juce::RecentlyOpenedFilesList recentFiles;
    juce::String loadedText;
    juce::TextButton openButton { "Ouvrir..." }, recentButton { theme::fr ("Récents") }, playButton { "Lecture" }, stopButton { "Stop" },
                     originalButton { theme::fr ("Écouter l'original") }, exportButton { "Exporter..." },
                     audioButton { "Audio..." };
    juce::ComboBox bitsBox;
    juce::Label fileLabel, timeLabel;
    double progress = 0.0;
    juce::ProgressBar progressBar { progress };

    juce::File currentFile;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<ExportThread> exporter;
    bool dragging = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
