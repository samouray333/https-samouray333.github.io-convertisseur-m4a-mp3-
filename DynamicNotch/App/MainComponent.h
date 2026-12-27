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

class WaveformView : public juce::Component, private juce::ChangeListener, private juce::Timer
{
public:
    WaveformView (juce::AudioFormatManager&, juce::AudioTransportSource&);
    ~WaveformView() override;
    void setFile (const juce::File&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent&) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
    void timerCallback() override { if (transport.isPlaying()) repaint(); }

    juce::AudioThumbnailCache cache { 4 };
    juce::AudioThumbnail thumbnail;
    juce::AudioTransportSource& transport;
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
    juce::AudioSourcePlayer sourcePlayer;
    juce::AudioDeviceManager devices;

    WaveformView waveform { formats, player.transport };
    juce::TextButton openButton { "Ouvrir..." }, playButton { "Lecture" }, stopButton { "Stop" },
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
