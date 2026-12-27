#include "MainComponent.h"

using namespace juce;
using theme::fr;

/*  Ligne de commande (sans interface) :
      DynamicNotch.exe fichier.wav                        ouvre le fichier
      DynamicNotch.exe --render entree sortie.wav|.flac [options]
          --auto  --comb  --manual Hz:dB,Hz:dB  --patience s  --smooth dB  --bits 16|24|32  --max dB  --threshold dB  --slope x  --q-narrow x  --q-wide x
          --envelope ms  --fmin Hz  --fmax Hz  --step Hz  --gain dB  --link  --log rapport.txt
      DynamicNotch.exe --screenshot image.png [fichier]   capture de l'interface (tests)  */
class DynamicNotchApplication : public JUCEApplication
{
public:
    const String getApplicationName() override     { return "DynamicNotch"; }
    const String getApplicationVersion() override  { return DN_VERSION; }
    bool moreThanOneInstanceAllowed() override     { return true; }

    void initialise (const String&) override
    {
        const auto args = getCommandLineParameterArray();

        if (args.contains ("--render"))
        {
            setApplicationReturnValue (render (args));
            quit();
            return;
        }

        PropertiesFile::Options options;
        options.applicationName = "DynamicNotch";
        options.folderName = "DynamicNotch";
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
        settings = std::make_unique<PropertiesFile> (options);

        const bool screenshot = args[0] == "--screenshot" && args.size() >= 2;
        window = std::make_unique<Window> (*settings, ! screenshot);
        auto& content = window->content();

        const auto file = args[screenshot ? 2 : 0].unquoted();
        const bool loaded = file.isNotEmpty() && content.loadFile (File::getCurrentWorkingDirectory().getChildFile (file));

        if (screenshot)
            Timer::callAfterDelay (1500, [this, loaded, path = args[1].unquoted()] { playThenCapture (path, loaded ? 60 : 0); });
    }

    void shutdown() override
    {
        window.reset();
        settings.reset();
    }

    void systemRequestedQuit() override
    {
        if (window != nullptr && window->content().isExporting())
            AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::QuestionIcon)
                                        .withTitle ("Export en cours").withMessage (fr ("Quitter annulera l'export en cours."))
                                        .withButton ("Quitter").withButton ("Continuer l'export"),
                                    [this] (int button) { if (button == 1) quit(); });
        else
            quit();
    }

private:
    // Lit environ 2 s par petits pas, pour que le spectre et les barres soient vivants sur l'image.
    void playThenCapture (const String& path, int stepsLeft)
    {
        auto& c = window->content();
        if (stepsLeft > 0)
        {
            c.playWithoutDevice (0.035);
            Timer::callAfterDelay (35, [this, path, stepsLeft] { playThenCapture (path, stepsLeft - 1); });
            return;
        }
        const auto image = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
        const auto target = File::getCurrentWorkingDirectory().getChildFile (path);
        target.deleteFile();
        FileOutputStream stream (target);
        setApplicationReturnValue (stream.openedOk() && PNGImageFormat().writeImageToStream (image, stream) ? 0 : 1);
        quit();
    }

    static int render (const StringArray& args)
    {
        auto value = [&args] (const char* name) { const int i = args.indexOf (name); return i >= 0 ? args[i + 1].unquoted() : String(); };
        const int at = args.indexOf ("--render");
        const auto cwd = File::getCurrentWorkingDirectory();
        String report;
        OfflineRenderer::Result r;

        DynamicNotchCore::Params p;
        p.mode = args.contains ("--auto") ? DynamicNotchCore::modeAuto : args.contains ("--comb") ? 1 : 0;
        p.stereoLink = args.contains ("--link");
        const std::pair<const char*, float*> numbers[] = {
            { "--max", &p.maxReductionDb }, { "--threshold", &p.thresholdDb }, { "--slope", &p.slope },
            { "--q-narrow", &p.qNarrow }, { "--q-wide", &p.qWide }, { "--envelope", &p.envelopeMs },
            { "--fmin", &p.fmin }, { "--fmax", &p.fmax }, { "--step", &p.step }, { "--gain", &p.outputGainDb },
            { "--patience", &p.patienceSec }, { "--smooth", &p.smoothDb } };
        for (auto& [name, target] : numbers)
            if (const auto v = value (name); v.isNotEmpty())
                *target = v.getFloatValue();
        if (args.contains ("--manual"))
        {
            p.mode = DynamicNotchCore::modeManual;
            const auto items = StringArray::fromTokens (value ("--manual"), ",", {});
            for (int i = 0; i < jmin (items.size(), DynamicNotchCore::maxManual); ++i)
            {
                p.manualHz[(size_t) i]    = items[i].upToFirstOccurrenceOf (":", false, false).getFloatValue();
                p.manualMaxDb[(size_t) i] = items[i].contains (":") ? items[i].fromFirstOccurrenceOf (":", false, false).getFloatValue() : p.maxReductionDb;
            }
        }
        const int bits = args.contains ("--bits") ? value ("--bits").getIntValue() : 24;

        if (args.size() < at + 3)
            r.error = "Usage : --render entree sortie.wav [options]";
        else if (bits != 16 && bits != 24 && bits != 32)
            r.error = "--bits : 16, 24 ou 32";
        else
        {
            AudioFormatManager formats;
            formats.registerBasicFormats();
            r = OfflineRenderer::render (formats, cwd.getChildFile (args[at + 1].unquoted()),
                                         cwd.getChildFile (args[at + 2].unquoted()), p, bits, nullptr);
        }

        if (r.ok())
        {
            report << "OK " << String (r.seconds, 2) << " s, " << r.sampleRate << " Hz, " << r.channels << " canal(aux), crete "
                   << String (r.peakDb, 2) << " dBFS" << newLine;
            for (auto& b : r.bands)
                report << roundToInt (b.freq) << " Hz : -" << String (b.meanReductionDb, 2) << " dB" << newLine;
        }
        else
            report << "ERREUR " << r.error << newLine;

        std::cout << report << std::flush;
        if (const auto log = value ("--log"); log.isNotEmpty())
            cwd.getChildFile (log).replaceWithText (report);
        return r.ok() ? 0 : 1;
    }

    class Window : public DocumentWindow
    {
    public:
        Window (PropertiesFile& s, bool openAudioDevice)
            : DocumentWindow ("DynamicNotch", theme::background, allButtons), settings (s)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent (settings, openAudioDevice), true);
            setResizable (true, false);
            setResizeLimits (1052, 720, 2400, 1600);
            centreWithSize (getWidth(), getHeight());
            if (openAudioDevice)
                restoreWindowStateFromString (settings.getValue ("window"));
            setVisible (true);
            content().grabKeyboardFocus();
        }

        ~Window() override { settings.setValue ("window", getWindowStateAsString()); }

        // Au lancement, la fenêtre reçoit le clavier après sa création : sans ceci, Espace reste muet jusqu'au premier clic.
        void activeWindowStatusChanged() override
        {
            DocumentWindow::activeWindowStatusChanged();
            if (isActiveWindow() && getContentComponent() != nullptr)
                content().grabKeyboardFocus();
        }

        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
        MainComponent& content() { return *static_cast<MainComponent*> (getContentComponent()); }

    private:
        PropertiesFile& settings;
    };

    std::unique_ptr<PropertiesFile> settings;
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (DynamicNotchApplication)
