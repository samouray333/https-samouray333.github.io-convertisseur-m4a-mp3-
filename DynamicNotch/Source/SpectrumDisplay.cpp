#include "SpectrumDisplay.h"

using namespace juce;
using theme::fr;

namespace
{
    constexpr float minHz = 1000.0f, maxHz = 20000.0f, topDb = -20.0f, bottomDb = -120.0f;
}

SpectrumDisplay::SpectrumDisplay (DynamicNotchProcessor& p) : proc (p)
{
    before.fill (bottomDb);
    after.fill (bottomDb);
    setOpaque (true);
    proc.tap.active = true;
    startTimerHz (30);
}

SpectrumDisplay::~SpectrumDisplay() { proc.tap.active = false; }

void SpectrumDisplay::readTap()
{
    int start1, size1, start2, size2;
    proc.tap.fifo.prepareToRead (proc.tap.fifo.getNumReady(), start1, size1, start2, size2);

    auto push = [] (std::vector<float>& history, const float* source, int n)
    {
        if (n > size) { source += n - size; n = size; }
        std::copy (history.begin() + n, history.end(), history.begin());
        std::copy (source, source + n, history.end() - n);
    };
    push (historyBefore, proc.tap.before.data() + start1, size1);
    push (historyBefore, proc.tap.before.data() + start2, size2);
    push (historyAfter,  proc.tap.after.data() + start1, size1);
    push (historyAfter,  proc.tap.after.data() + start2, size2);
    proc.tap.fifo.finishedRead (size1 + size2);

    if (size1 + size2 == 0)      // lecture arrêtée : la courbe retombe
    {
        for (auto* levels : { &before, &after })
            for (auto& v : *levels)
                v = jmax (bottomDb, v - 3.0f);
        return;
    }
    analyse (historyBefore, before);
    analyse (historyAfter, after);
}

void SpectrumDisplay::analyse (const std::vector<float>& history, Levels& levels)
{
    std::fill (work.begin(), work.end(), 0.0f);
    std::copy (history.begin(), history.end(), work.begin());
    window.multiplyWithWindowingTable (work.data(), (size_t) size);
    fft.performFrequencyOnlyForwardTransform (work.data(), true);

    for (size_t i = 0; i < levels.size(); ++i)
    {
        const float db = Decibels::gainToDecibels (work[i] * 2.0f / (float) size, bottomDb);
        levels[i] += (std::isfinite (db) ? db - levels[i] : 0.0f) * 0.25f;     // lissage dans le temps
    }
}

Path SpectrumDisplay::makePath (const Levels& levels, Rectangle<float> area) const
{
    Path path;
    bool started = false;       // Path::isEmpty() reste vrai après un simple startNewSubPath
    const float binHz = (float) jmax (1.0, proc.getSampleRate()) / (float) size;

    for (float x = 0.0f; x <= area.getWidth(); x += 1.0f)
    {
        auto hz = [&] (float px) { return minHz * std::pow (maxHz / minHz, px / area.getWidth()); };
        const int first = (int) (hz (x) / binHz), last = jmax (first, (int) (hz (x + 1.0f) / binHz) - 1);
        if (last >= (int) levels.size())
            break;
        float db = bottomDb;
        for (int i = first; i <= last; ++i)
            db = jmax (db, levels[(size_t) i]);          // le maximum : un pic étroit reste visible

        const Point<float> point (area.getX() + x, jmap (jlimit (bottomDb, topDb, db), bottomDb, topDb, area.getBottom(), area.getY()));
        if (started) path.lineTo (point);
        else         path.startNewSubPath (point);
        started = true;
    }
    return path;
}

void SpectrumDisplay::timerCallback()
{
    readTap();
    const auto& core = proc.getCore();
    for (int i = 0; i < core.getNumBands(); ++i)
    {
        auto& s = shown[(size_t) i];
        const float now = core.getBandReductionDb (i);
        s = now > s ? now : jmax (now, s * 0.85f);     // montée directe, retombée douce
    }
    repaint();
}

void SpectrumDisplay::paint (Graphics& g)
{
    g.fillAll (theme::panel);
    auto area = getLocalBounds().toFloat().reduced (12.0f, 8.0f);
    auto axis = area.removeFromBottom (18.0f);
    area.removeFromLeft (44.0f);
    area.removeFromTop (22.0f);
    area.removeFromBottom (8.0f);

    const auto p = proc.getCoreParams();
    const float scale = jmax (1.0f, p.maxReductionDb);
    auto xFor = [&] (float f) { return area.getX() + area.getWidth() * std::log (f / minHz) / std::log (maxHz / minHz); };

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

    // Les barres descendent du haut sur la moitié de la hauteur, le spectre occupe tout le fond.
    const float barHeight = area.getHeight() * 0.5f;
    for (int i = 0; i <= 2; ++i)
    {
        const float y = area.getY() + barHeight * (float) i / 2.0f;
        g.setColour (theme::outline);
        g.drawHorizontalLine (roundToInt (y), area.getX(), area.getRight());
        g.setColour (theme::dim);
        g.drawText (i == 0 ? String ("0 dB") : String (-scale * (float) i / 2.0f, 1),
                    Rectangle<float> (area.getX() - 48.0f, y - 8.0f, 42.0f, 16.0f), Justification::centredRight);
    }

    const auto beforePath = makePath (before, area);
    if (! beforePath.isEmpty())
    {
        auto fill = beforePath;
        fill.lineTo (fill.getCurrentPosition().x, area.getBottom());
        fill.lineTo (area.getX(), area.getBottom());
        fill.closeSubPath();
        g.setColour (theme::dim.withAlpha (0.35f));
        g.fillPath (fill);
        g.setColour (p.delta ? theme::warm : theme::text);
        g.strokePath (makePath (after, area), PathStrokeType (1.2f));
    }

    const auto& core = proc.getCore();
    const int n = core.getNumBands();
    bool anyBand = false;
    for (int i = 0; i < n; ++i)
        anyBand = anyBand || core.getBandFrequency (i) > 0.0f;
    const float width = p.mode == DynamicNotchCore::modeAuto ? 6.0f : n > 100 ? 2.0f : n > 20 ? 4.0f : 9.0f;
    g.setColour ((p.enabled ? theme::accent : theme::dim).withAlpha (0.8f));
    for (int i = 0; i < n; ++i)
        if (core.getBandFrequency (i) >= minHz)          // 0 = emplacement libre du mode Auto
            g.fillRect (Rectangle<float> (xFor (core.getBandFrequency (i)) - width * 0.5f, area.getY(), width,
                                      jmax (2.0f, barHeight * jlimit (0.0f, 1.0f, shown[(size_t) i] / scale))));

    auto legend = getLocalBounds().toFloat().reduced (12.0f, 6.0f).removeFromTop (18.0f);
    auto entry = [&] (const String& name, Colour colour, float w)
    {
        auto cell = legend.removeFromRight (w);
        g.setColour (colour);
        g.fillRect (cell.removeFromLeft (12.0f).withSizeKeepingCentre (12.0f, 4.0f));
        g.setColour (theme::dim);
        g.drawText (name, cell.withTrimmedLeft (6.0f), Justification::centredLeft);
    };
    entry (p.delta ? fr ("Retiré") : fr ("Après"), p.delta ? theme::warm : theme::text, 64.0f);
    entry ("Avant", theme::dim.withAlpha (0.6f), 64.0f);
    entry (fr ("Réduction"), theme::accent, 90.0f);

    g.setColour (theme::dim);
    if (n == 0)
        g.drawText (fr ("Lancez la lecture pour voir la réduction par bande"), area, Justification::centred);
    else if (p.enabled && p.mode == DynamicNotchCore::modeAuto && ! anyBand)
        g.drawText (fr ("Aucun pic à corriger pour l'instant"), area.withHeight (area.getHeight() * 0.25f), Justification::centred);
    else if (! p.enabled)
        g.drawText (fr ("Traitement désactivé"), area, Justification::centred);
}
