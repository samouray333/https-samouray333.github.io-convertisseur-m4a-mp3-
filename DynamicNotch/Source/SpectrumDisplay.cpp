#include "SpectrumDisplay.h"

using namespace juce;
using theme::fr;

namespace
{
    constexpr float minHz = 100.0f, maxHz = 20000.0f, topDb = -20.0f, bottomDb = -120.0f;
}

SpectrumDisplay::SpectrumDisplay (DynamicNotchProcessor& p) : proc (p)
{
    before.fill (bottomDb);
    after.fill (bottomDb);
    setOpaque (true);
    proc.tap.active = true;
    startTimerHz (30);
}

SpectrumDisplay::~SpectrumDisplay() { proc.tap.active = false; proc.soloBand = -1; }

//==============================================================================
Rectangle<float> SpectrumDisplay::plotArea() const
{
    auto area = getLocalBounds().toFloat().reduced (12.0f, 8.0f);
    area.removeFromBottom (18.0f);
    area.removeFromLeft (44.0f);
    area.removeFromTop (22.0f);
    area.removeFromBottom (8.0f);
    return area;
}

float SpectrumDisplay::xForHz (float hz) const
{
    const auto area = plotArea();
    return area.getX() + area.getWidth() * std::log (hz / minHz) / std::log (maxHz / minHz);
}

float SpectrumDisplay::hzForX (float x) const
{
    const auto area = plotArea();
    return jlimit (minHz, maxHz, minHz * std::pow (maxHz / minHz, (x - area.getX()) / area.getWidth()));
}

float SpectrumDisplay::reductionScale() const
{
    const auto p = proc.getCoreParams();
    return p.mode == DynamicNotchCore::modeManual ? 12.0f : jmax (1.0f, p.maxReductionDb, p.smoothDb);
}

// En manuel, on lit les réglages et non le moteur : l'écran répond même quand le DAW est à l'arrêt.
int SpectrumDisplay::numShownBands() const
{
    return proc.getCoreParams().mode == DynamicNotchCore::modeManual ? DynamicNotchCore::maxManual : proc.getCore().getNumBands();
}

float SpectrumDisplay::shownBandHz (int i) const
{
    const auto p = proc.getCoreParams();
    return p.mode == DynamicNotchCore::modeManual ? p.manualHz[(size_t) i] : proc.getCore().getBandFrequency (i);
}

int SpectrumDisplay::bandAt (Point<float> pos) const
{
    if (! plotArea().expanded (6.0f).contains (pos))
        return -1;
    int best = -1;
    float distance = 8.0f;
    for (int i = 0; i < numShownBands(); ++i)
        if (const float f = shownBandHz (i); f > 0.0f && std::abs (xForHz (f) - pos.x) < distance)
        {
            distance = std::abs (xForHz (f) - pos.x);
            best = i;
        }
    return best;
}

void SpectrumDisplay::mouseMove (const MouseEvent& e)
{
    hovered = bandAt (e.position);
    setMouseCursor (hovered >= 0 && proc.getCoreParams().mode == DynamicNotchCore::modeManual ? MouseCursor::UpDownLeftRightResizeCursor
                                                                                               : MouseCursor::NormalCursor);
}

void SpectrumDisplay::mouseDown (const MouseEvent& e)
{
    const int band = bandAt (e.position);
    if (e.mods.isPopupMenu())
    {
        proc.soloBand = band;
        return;
    }
    if (band >= 0 && proc.getCoreParams().mode == DynamicNotchCore::modeManual)
    {
        dragged = band;
        proc.undo.beginNewTransaction();
    }
}

void SpectrumDisplay::mouseDrag (const MouseEvent& e)
{
    if (dragged < 0 || dragged >= DynamicNotchCore::maxManual || e.getDistanceFromDragStart() < 3)
        return;
    auto bands = proc.getManualBands();
    const auto area = plotArea();
    bands[(size_t) dragged].hz    = hzForX (e.position.x);
    bands[(size_t) dragged].maxDb = jlimit (0.0f, 12.0f, 12.0f * (e.position.y - area.getY()) / (area.getHeight() * 0.5f));
    proc.setManualBands (bands);
    hovered = dragged;
}

void SpectrumDisplay::mouseUp (const MouseEvent&)
{
    proc.soloBand = -1;
    dragged = -1;
}

void SpectrumDisplay::mouseDoubleClick (const MouseEvent& e)
{
    if (e.mods.isPopupMenu() || ! plotArea().contains (e.position))
        return;
    if (proc.getCoreParams().mode != DynamicNotchCore::modeManual)
        proc.freezeBands();                    // garde ce qui était en place, puis on modifie

    auto bands = proc.getManualBands();
    const float hz = hzForX (e.position.x);
    int target = -1, freeSlot = -1;
    for (int i = 0; i < (int) bands.size(); ++i)
    {
        const auto& b = bands[(size_t) i];
        if (b.hz <= 0.0f)                                       { if (freeSlot < 0) freeSlot = i; }
        else if (std::abs (xForHz (b.hz) - e.position.x) < 8.0f)  target = i;
    }
    if (target >= 0)        bands[(size_t) target] = {};
    else if (freeSlot >= 0) bands[(size_t) freeSlot] = { hz, jmax (3.0f, proc.getCoreParams().maxReductionDb) };
    dragged = -1;
    proc.undo.beginNewTransaction();
    proc.setManualBands (bands);
}

//==============================================================================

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
    const auto& wide = proc.getWide();
    for (int i = 0; i < wide.getNumBands(); ++i)
        wideShown[(size_t) i] += 0.3f * (wide.getBandReductionDb (i) - wideShown[(size_t) i]);
    repaint();
}

void SpectrumDisplay::paint (Graphics& g)
{
    g.fillAll (theme::panel);
    const auto area = plotArea();
    const auto axis = Rectangle<float> (area.getX() - 44.0f, area.getBottom() + 8.0f, area.getWidth() + 44.0f, 18.0f);
    const auto p = proc.getCoreParams();
    const float scale = reductionScale();
    auto xFor = [this] (float f) { return xForHz (f); };

    g.setFont (theme::font (12.0f));
    for (float f : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
    {
        const float x = xFor (f);
        g.setColour (theme::outline);
        g.drawVerticalLine (roundToInt (x), area.getY(), area.getBottom());
        g.setColour (theme::dim);
        g.drawText (f < 1000.0f ? String (roundToInt (f)) + " Hz" : String (roundToInt (f / 1000.0f)) + " kHz",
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

    const int n = numShownBands();
    bool anyBand = false;
    for (int i = 0; i < n; ++i)
        anyBand = anyBand || shownBandHz (i) > 0.0f;
    const float width = p.mode == DynamicNotchCore::modeAuto ? 6.0f : n > 100 ? 2.0f : n > 20 ? 4.0f : 9.0f;
    const bool manual = p.mode == DynamicNotchCore::modeManual;
    for (int i = 0; i < n; ++i)
    {
        const float f = shownBandHz (i);
        if (f < minHz)                       // 0 = emplacement libre (Auto et Manuel)
            continue;
        const bool focus = i == hovered || i == p.soloBand;
        const float x = xFor (f), h = barHeight * jlimit (0.0f, 1.0f, shown[(size_t) i] / scale);
        g.setColour ((focus ? theme::warm : p.enabled ? theme::accent : theme::dim).withAlpha (0.8f));
        g.fillRect (Rectangle<float> (x - width * 0.5f, area.getY(), width, jmax (2.0f, h)));
        if (manual && i < DynamicNotchCore::maxManual)
        {
            const float y = area.getY() + barHeight * p.manualMaxDb[(size_t) i] / 12.0f;     // poignée = plafond
            g.drawVerticalLine (roundToInt (x), area.getY(), y);
            g.fillEllipse (Rectangle<float> (10.0f, 10.0f).withCentre ({ x, y }));
        }
    }

    if (p.enabled && p.smoothDb > 0.0f)
    {
        Path curve;
        const auto& wide = proc.getWide();
        for (int i = 0; i < wide.getNumBands(); ++i)
        {
            const Point<float> point (xFor (wide.getBandFrequency (i)), area.getY() + barHeight * jlimit (0.0f, 1.0f, wideShown[(size_t) i] / scale));
            if (i == 0) curve.startNewSubPath (point);
            else        curve.lineTo (point);
        }
        g.setColour (theme::accent);
        g.strokePath (curve, PathStrokeType (2.0f, PathStrokeType::curved));
    }

    if (hovered >= 0 && hovered < n && shownBandHz (hovered) > 0.0f)
    {
        String text (roundToInt (shownBandHz (hovered)));
        text << " Hz   -" << String (shown[(size_t) hovered], 1) << " dB";
        if (manual && hovered < DynamicNotchCore::maxManual)
            text << "   max " << String (p.manualMaxDb[(size_t) hovered], 1) << " dB";
        if (p.soloBand == hovered)
            text << fr ("   (écoute seule)");
        g.setColour (theme::warm);
        g.setFont (theme::font (14.0f, true));
        g.drawText (text, Rectangle<float> (area.getX(), 6.0f, 440.0f, 20.0f), Justification::centredLeft);
        g.setFont (theme::font (12.0f));
    }
    else if (isMouseOver())
    {
        g.setColour (theme::dim);
        g.drawText (fr (manual ? "Double-clic : ajouter ou retirer.  Glisser : fréquence et plafond.  Clic droit : écouter une bande seule."
                               : "Double-clic : ajouter une bande.  Clic droit maintenu sur une barre : l'écouter seule."),
                    Rectangle<float> (area.getX(), 6.0f, area.getWidth() - 230.0f, 20.0f), Justification::centredLeft);
    }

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
    else if (manual && ! anyBand)
        g.drawText (fr ("Double-cliquez pour poser une bande"), area.withHeight (area.getHeight() * 0.25f), Justification::centred);
    else if (p.enabled && p.mode == DynamicNotchCore::modeAuto && ! anyBand)
        g.drawText (fr ("Aucun pic à corriger pour l'instant"), area.withHeight (area.getHeight() * 0.25f), Justification::centred);
    else if (! p.enabled)
        g.drawText (fr ("Traitement désactivé"), area, Justification::centred);
}
