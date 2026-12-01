// Algoritmikerroksen testi ilman JUCEa: jokainen Liike- ja Outo-algoritmi oletusarvoilla ja satunnaisilla
// parametreilla (myös isännän soitto ja sivuketju), algoritmin vaihto kesken soiton ja suoritinkuorma.
// g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/AlgoTest.cpp -o algo_test && ./algo_test
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include "../Source/Fx/FxEngine.h"
#include "../Source/Liike/LiikeAlgos.h"
#include "../Source/Outo/OutoAlgos.h"

using namespace fxp;
static int fails = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.c_str()); if (! ok) ++fails; }
static const double fs = 48000.0;
static const int B = 256;

struct Stats { bool finite = true; float peak = 0; double e = 0; long n = 0; };
static void acc (Stats& s, const float* l, const float* r, int n)
{
    for (int i = 0; i < n; ++i)
    {
        s.finite &= std::isfinite (l[i]) && std::isfinite (r[i]);
        s.peak = std::max (s.peak, std::max (std::abs (l[i]), std::abs (r[i])));
        s.e += (double) l[i] * l[i] + (double) r[i] * r[i]; s.n += 2;
    }
}
static double dbOf (const Stats& s) { return 10.0 * std::log10 (s.e / std::max (1L, s.n) + 1e-30); }

static void runSet (const char* plugin, const std::vector<AlgoDef>& defs)
{
    std::printf ("\n== %s: %zu algoritmia ==\n", plugin, defs.size());
    char b[300];
    std::mt19937 rng (7);
    std::normal_distribution<float> N (0.0f, 1.0f);
    std::uniform_real_distribution<float> U (0.0f, 1.0f);
    for (size_t a = 0; a < defs.size(); ++a)
    {
        const auto& d = defs[a];
        // parametrien järkevyys
        bool specOk = true;
        for (auto& p : d.params) specOk &= p.min < p.max && p.def >= p.min && p.def <= p.max && ! p.id.empty();
        FxEngine eng; eng.init (defs);
        Globals g; g.algo = (int) a; g.mix = 1.0f;
        eng.setGlobals (g); eng.prepare (fs);
        // 1) oletusarvot: 1 s kohinaa (−12 dBFS rms), sitten hiljaisuutta 3 s
        Stats sIn, sOn, sTail;
        std::vector<float> L (B), R (B);
        for (int blk = 0; blk < (int) (4 * fs / B); ++blk)
        {
            const bool on = blk * B < fs;
            // musiikillinen testisignaali: sahasointu + vähän kohinaa (pelkkä valkoinen kohina ei sovi esim. Varjolle)
            for (int i = 0; i < B; ++i)
            {
                const double t = (blk * B + i) / fs;
                double s = 0; for (double f : { 110.0, 164.8, 220.0, 329.6 }) s += 2.0 * std::fmod (t * f, 1.0) - 1.0;
                L[(size_t) i] = on ? (float) (0.12 * s + 0.05 * N (rng)) : 0.0f;
                R[(size_t) i] = on ? (float) (0.12 * s + 0.05 * N (rng)) : 0.0f;
            }
            if (on) acc (sIn, L.data(), R.data(), B);
            eng.process (L.data(), R.data(), B, 120.0);
            acc (on ? sOn : sTail, L.data(), R.data(), B);
        }
        const double rel = dbOf (sOn) - dbOf (sIn);
        std::snprintf (b, sizeof b, "%-18s oletus: äärellinen, %+.1f dB tuloon nähden, huippu %.2f, viive %d%s", d.name.c_str(), rel, std::max (sOn.peak, sTail.peak), eng.latency(), specOk ? "" : " (PSpec virhe!)");
        check (specOk && sOn.finite && sTail.finite && rel > -30 && rel < 12 && std::max (sOn.peak, sTail.peak) < 3.0f, b);

        // 2) satunnaiset parametrit, kova tulo, jäädytys ja tahdistus päälle/pois
        Stats sR;
        for (int it = 0; it < 24; ++it)
        {
            auto& v = eng.values ((int) a);
            for (size_t k = 0; k < d.params.size(); ++k)
            {
                const auto& p = d.params[k];
                float x = p.min + U (rng) * (p.max - p.min);
                if (p.type != PType::Float) x = std::round (x);
                v[k] = x;
            }
            g.freeze = d.freeze && (it % 5 == 3);
            g.sync = d.timed && (it % 3 == 1);
            g.div = (int) (U (rng) * 15);
            g.width = 2.0f * U (rng); g.locut = 20 + 500 * U (rng); g.hicut = 2000 + 18000 * U (rng);
            eng.setGlobals (g);
            if (d.notes) { eng.noteOn (48 + it % 24); if (it % 4 == 0) eng.noteOff (48 + (it + 23) % 24); }
            const double bpm = 60.0 + 120.0 * U (rng);
            double ppq = it % 2 ? 3.7 * it : -1.0;
            std::vector<float> scl (B), scr (B);
            for (int blk = 0; blk < (int) (0.4 * fs / B); ++blk)
            {
                for (int i = 0; i < B; ++i) { L[(size_t) i] = 0.7f * N (rng); R[(size_t) i] = 0.7f * N (rng); scl[(size_t) i] = 0.3f * std::sin (0.05f * (blk * B + i)); scr[(size_t) i] = scl[(size_t) i]; }
                eng.process (L.data(), R.data(), B, bpm, ppq, it % 3 == 0 ? scl.data() : nullptr, scr.data());
                if (ppq >= 0) ppq += B * bpm / 60.0 / fs;
                acc (sR, L.data(), R.data(), B);
            }
        }
        std::snprintf (b, sizeof b, "%-18s satunnaiset parametrit: äärellinen, huippu %.2f", d.name.c_str(), sR.peak);
        check (sR.finite && sR.peak < 8.0f, b); // tulon huiput ~3, turvaketju rajaa pluginissa
    }

    // 3) vaihto kesken soiton: kaikki algoritmit peräkkäin 0,25 s välein
    {
        FxEngine eng; eng.init (defs);
        Globals g; g.mix = 1.0f; eng.setGlobals (g); eng.prepare (fs);
        Stats s; std::vector<float> L (B), R (B);
        float maxJump = 0, prev = 0;
        for (int blk = 0; blk < (int) (0.25 * fs / B) * (int) defs.size() * 2; ++blk)
        {
            g.algo = (int) ((blk * B / (0.25 * fs))) % (int) defs.size();
            eng.setGlobals (g);
            for (int i = 0; i < B; ++i) { const float x = 0.2f * std::sin (2 * 3.14159265f * 220.0f * (blk * B + i) / (float) fs); L[(size_t) i] = x; R[(size_t) i] = x; }
            eng.process (L.data(), R.data(), B, 120.0);
            for (int i = 0; i < B; ++i) { maxJump = std::max (maxJump, std::abs (L[(size_t) i] - prev)); prev = L[(size_t) i]; }
            acc (s, L.data(), R.data(), B);
        }
        std::snprintf (b, sizeof b, "%s: algoritmin vaihto kesken soiton, äärellinen (suurin näyteaskel %.3f)", plugin, maxJump);
        check (s.finite && maxJump < 0.6f, b);
    }

    // 4) suoritinkuorma oletusarvoilla
    std::printf ("Suoritinkuorma (48 kHz, oletusarvot, sis. moottori):\n");
    for (size_t a = 0; a < defs.size(); ++a)
    {
        FxEngine eng; eng.init (defs);
        Globals g; g.algo = (int) a; g.mix = 0.5f; eng.setGlobals (g); eng.prepare (fs);
        std::vector<float> L (B), R (B);
        const int blocks = (int) (2.0 * fs / B);
        const auto t0 = std::chrono::steady_clock::now();
        for (int blk = 0; blk < blocks; ++blk)
        {
            for (int i = 0; i < B; ++i) { L[(size_t) i] = 0.2f * N (rng); R[(size_t) i] = 0.2f * N (rng); }
            eng.process (L.data(), R.data(), B, 120.0);
        }
        const double pct = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2.0 * 100.0;
        std::printf ("  %-18s %5.2f %%\n", defs[a].name.c_str(), pct);
    }
}

int main()
{
    runSet ("Liike", liikeAlgos());
    runSet ("Outo", outoAlgos());
    std::printf (fails ? "\n%d testiä epäonnistui\n" : "\nKaikki testit ok\n", fails);
    return fails ? 1 : 0;
}
