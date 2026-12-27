#include "PeakFinder.h"
#include <algorithm>
#include <cmath>

void PeakFinder::prepare (double sampleRate)
{
    constexpr double pi = 3.14159265358979323846;
    sr = sampleRate;
    size = 8192;                                   // environ 6 Hz par case, quelle que soit la fréquence
    while (size < 65536 && sr / size > 7.0)
        size *= 2;
    hop = size / 4;
    smoothing = 1.0 - std::exp (-hop / (0.5 * sr));    // moyenne sur 0,5 s : ignore les pics passagers

    const auto n = (size_t) size;
    ring.resize (n);  work.resize (n);  twiddles.resize (n / 2);  reversed.resize (n);  window.resize (n);
    power.resize (n / 2 + 1);  levelDb.resize (n / 2 + 1);  excess.resize (n / 2 + 1);  sums.resize (n / 2 + 2);
    found.resize ((size_t) maxPeaks);

    int bits = 0;
    while ((1 << bits) < size) ++bits;
    for (size_t i = 0; i < n; ++i)
    {
        window[i] = 0.5 - 0.5 * std::cos (2.0 * pi * (double) i / (double) n);
        reversed[i] = i == 0 ? 0 : (reversed[i / 2] >> 1) | ((i & 1) != 0 ? 1 << (bits - 1) : 0);
        if (i < n / 2)
            twiddles[i] = std::polar (1.0, -2.0 * pi * (double) i / (double) n);
    }
    reset();
}

void PeakFinder::reset()
{
    std::fill (ring.begin(), ring.end(), std::complex<double> {});
    std::fill (power.begin(), power.end(), 0.0);
    std::fill (excess.begin(), excess.end(), 0.0);
    writePos = sinceLast = frames = count = 0;
}

void PeakFinder::transform()
{
    for (int i = 0; i < size; ++i)
        work[(size_t) reversed[(size_t) i]] = ring[(size_t) ((writePos + i) & (size - 1))] * window[(size_t) i];

    for (int half = 1; half < size; half *= 2)
    {
        const int stride = size / (2 * half);
        for (int start = 0; start < size; start += 2 * half)
            for (int k = 0; k < half; ++k)
            {
                const auto w = twiddles[(size_t) (k * stride)];
                auto& a = work[(size_t) (start + k)];
                auto& b = work[(size_t) (start + k + half)];
                // Produit écrit à la main : std::complex ajoute des tests NaN coûteux.
                const std::complex<double> t { b.real() * w.real() - b.imag() * w.imag(),
                                               b.real() * w.imag() + b.imag() * w.real() };
                b = a - t;
                a += t;
            }
    }
}

void PeakFinder::analyse (double lowHz, double highHz, double minExcessDb)
{
    transform();
    count = 0;
    ++frames;

    // Gauche = partie réelle, droite = imaginaire : une seule FFT donne la puissance des deux canaux.
    const int half = size / 2;
    const double a = std::max (smoothing, 1.0 / frames);       // moyenne simple au démarrage
    for (int k = 1; k < half; ++k)
    {
        const double p = std::norm (work[(size_t) k]) + std::norm (work[(size_t) (size - k)]);
        power[(size_t) k] += a * (p - power[(size_t) k]);
    }

    const double bin = binWidth();
    const int guard = 4;                                       // largeur du pic lui-même (fenêtre de Hann)
    const int first = std::max (guard + 2, (int) (lowHz * 0.85 / bin));
    const int last  = std::min (half - 1, (int) (highHz * 1.15 / bin));
    if (last - first < 64)
        return;

    sums[(size_t) first] = 0.0;
    for (int k = first; k <= last; ++k)
    {
        levelDb[(size_t) k] = 10.0 * std::log10 (power[(size_t) k] + 1.0e-20);
        sums[(size_t) k + 1] = sums[(size_t) k] + levelDb[(size_t) k];
    }

    // Référence : niveau moyen en dB sur environ un sixième d'octave de chaque côté, sans le pic.
    for (int k = first; k <= last; ++k)
    {
        const int reach = std::max (24, (int) (k * 0.11));
        const int lo = std::max (first, k - reach), hi = std::min (last, k + reach);
        const int inLo = std::max (first, k - guard), inHi = std::min (last, k + guard);
        const double total = sums[(size_t) hi + 1] - sums[(size_t) lo] - (sums[(size_t) inHi + 1] - sums[(size_t) inLo]);
        excess[(size_t) k] = levelDb[(size_t) k] - total / ((hi - lo) - (inHi - inLo));
    }

    // On attend quelques analyses : une seule trame de bruit contient trop de faux pics.
    const double floorDb = 10.0 * std::log10 (1.0e-12 * size * size);      // environ -120 dBFS
    if (frames < 6)
        return;

    const int from = std::max (first + 2, (int) std::ceil (lowHz / bin)), to = std::min (last - 2, (int) (highHz / bin));
    for (int k = from; k <= to; ++k)
    {
        const double e = excess[(size_t) k];
        if (e < minExcessDb || levelDb[(size_t) k] < floorDb
            || levelDb[(size_t) k] < levelDb[(size_t) k - 1] || levelDb[(size_t) k] <= levelDb[(size_t) k + 1]
            || levelDb[(size_t) k] < levelDb[(size_t) k - 2] || levelDb[(size_t) k] < levelDb[(size_t) k + 2])
            continue;

        // Sommet de la parabole passant par trois cases : précision bien meilleure qu'une case.
        const double l = levelDb[(size_t) k - 1], c = levelDb[(size_t) k], r = levelDb[(size_t) k + 1];
        const double curve = l - 2.0 * c + r;
        const Peak p { (k + (curve < 0.0 ? 0.5 * (l - r) / curve : 0.0)) * bin, e };

        // Garde les maxPeaks plus marqués, triés.
        int at = count;
        while (at > 0 && found[(size_t) at - 1].excessDb < p.excessDb) --at;
        if (at >= maxPeaks)
            continue;
        if (count < maxPeaks) ++count;
        for (int i = count - 1; i > at; --i) found[(size_t) i] = found[(size_t) i - 1];
        found[(size_t) at] = p;
    }
}

double PeakFinder::excessNear (double freq) const
{
    const int k = (int) std::lround (freq / binWidth());
    double best = -100.0;
    for (int i = std::max (0, k - 2); i <= std::min ((int) excess.size() - 1, k + 2); ++i)
        best = std::max (best, excess[(size_t) i]);
    return best;
}
