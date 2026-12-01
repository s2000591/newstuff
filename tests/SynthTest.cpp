// Syntikoiden testi ilman JUCEa: jokainen syntikka ja presetti soitetaan (sointu, melodia, taivutus),
// tarkistetaan äärellisyys, taso, hiljeneminen ja suoritinkuorma. Valinnaisesti WAV-demot presetteistä.
// g++ -std=c++17 -O2 -Ilib/kirjasto/include tests/SynthTest.cpp -o synth_test && ./synth_test [wav-kansio]
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include "../Source/Synths.h"

using namespace synp;
static int fails = 0;
static void check (bool ok, const std::string& what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what.c_str()); if (! ok) ++fails; }
static const double FS = 48000.0;

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return;
    float pk = 1e-9f; for (size_t i = 0; i < L.size(); ++i) pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])));
    const float g = std::min (1.0f, 0.89f / pk);
    auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t n = (uint32_t) L.size();
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n * 4); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 ((uint32_t) FS); u32 ((uint32_t) FS * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (n * 4);
    for (uint32_t i = 0; i < n; ++i) for (float v : { L[i], R[i] }) { int16_t s = (int16_t) std::lround (std::clamp (v * g, -1.f, 1.f) * 32767); std::fwrite (&s, 2, 1, f); }
    std::fclose (f);
}

struct Ev { double t; int note; bool on; };
// demo: sointu 2 s, melodia 16-osina 120 bpm (2 tahtia), matala sävel, hiljaisuus
static std::vector<Ev> demoEvents (bool bass)
{
    std::vector<Ev> e;
    const int root = bass ? 36 : 57;
    for (int n : { 0, 3, 7, 10 }) { e.push_back ({ 0.0, root + 12 + n, true }); e.push_back ({ 2.0, root + 12 + n, false }); }
    const int mel[16] = { 0, 0, 12, 0, 10, 0, 7, 0, 0, 3, 0, 12, 7, 0, 5, 3 };
    for (int i = 0; i < 16; ++i) { const double t = 2.5 + i * 0.125; e.push_back ({ t, root + mel[i], true }); e.push_back ({ t + 0.11, root + mel[i], false }); }
    e.push_back ({ 4.7, root - (bass ? 0 : 12), true }); e.push_back ({ 6.2, root - (bass ? 0 : 12), false });
    std::sort (e.begin(), e.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && ! a.on && b.on); });
    return e;
}

static void play (Engine& eng, const std::vector<Ev>& ev, double secs, std::vector<float>& L, std::vector<float>& R, bool bendTest)
{
    const int B = 256, N = (int) (secs * FS);
    L.assign ((size_t) N, 0); R.assign ((size_t) N, 0);
    size_t k = 0;
    Host h; h.bpm = 120; h.playing = true;
    for (int pos = 0; pos < N; pos += B)
    {
        const int n = std::min (B, N - pos);
        while (k < ev.size() && ev[k].t * FS < pos + n)
        {
            if (ev[k].on) eng.noteOn (ev[k].note, 0.8f); else eng.noteOff (ev[k].note);
            ++k;
        }
        if (bendTest) eng.pitchBend (std::sin (pos / FS * 3.0));
        { std::vector<float> il (n), ir (n); for (int i = 0; i < n; ++i) { const double t = (pos + i) / FS; il[(size_t) i] = ir[(size_t) i] = t < 0.5 ? (float) (0.4 * std::sin (2 * 3.14159265 * 261.6 * t)) : 0.0f; } eng.input (il.data(), ir.data(), n); }
        h.ppq = pos / FS * 2.0;
        eng.render (L.data() + pos, R.data() + pos, n, h);
    }
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "";
    for (auto& def : allSynths())
    {
        std::printf ("\n== %s: %zu presettiä ==\n", def.name.c_str(), def.presets.size());
        const auto idx = def.index();
        bool specOk = true;
        for (auto* p : def.flat()) specOk &= p->min < p->max && p->def >= p->min && p->def <= p->max && ! p->id.empty();
        check (specOk && idx.size() == def.flat().size(), "parametrit kunnossa (" + std::to_string (idx.size()) + ", id:t uniikkeja)");
        for (int pi = -1; pi < (int) def.presets.size(); ++pi)
        {
            auto v = def.presetValues (pi);
            // presetin avaimet olemassa
            if (pi >= 0) for (auto& kv : def.presets[(size_t) pi].v) if (! idx.count (kv.first)) { check (false, "presetin avain puuttuu: " + kv.first); }
            auto eng = def.make();
            eng->prepare (FS);
            Params p; p.v = &v; p.m = &idx; eng->apply (p);
            if (def.text) eng->setText (pi >= 0 && ! def.presets[(size_t) pi].text.empty() ? def.presets[(size_t) pi].text : def.textDefault);
            const bool bass = pi >= 0 && def.presets[(size_t) pi].name.find ("asso") != std::string::npos;
            std::vector<float> L, R;
            play (*eng, demoEvents (bass), 9.0, L, R, false);
            float pk = 0; double e = 0; bool fin = true;
            for (size_t i = 0; i < L.size(); ++i) { fin &= std::isfinite (L[i]) && std::isfinite (R[i]); pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i]))); if (i < (size_t) (6.5 * FS)) e += L[i] * L[i]; }
            double tail = 0; for (size_t i = (size_t) (8.5 * FS); i < L.size(); ++i) tail = std::max (tail, (double) std::abs (L[i]));
            const double rmsDb = 10 * std::log10 (e / (6.5 * FS) + 1e-20);
            const std::string nm = pi < 0 ? std::string ("oletus") : def.presets[(size_t) pi].name;
            char b[300];
            std::snprintf (b, sizeof b, "%-28s äärellinen, rms %.1f dB, huippu %.2f, häntä %.4f", nm.c_str(), rmsDb, pk, tail);
            check (fin && rmsDb > -45 && rmsDb < 3 && pk < 4.0f, b);
            if (! dir.empty() && pi >= 0)
            {
                std::string fn = def.name + "_" + std::to_string (pi + 1);
                writeWav (dir + "/" + fn + ".wav", L, R);
            }
        }
        // taivutus, mono ja kaikki pois
        {
            auto v = def.defaults();
            auto eng = def.make(); eng->prepare (FS);
            Params p; p.v = &v; p.m = &idx;
            if (idx.count ("mono")) v[(size_t) idx.at ("mono")] = 1.0f;
            if (idx.count ("glide")) v[(size_t) idx.at ("glide")] = 0.1f;
            eng->apply (p);
            std::vector<float> L, R; play (*eng, demoEvents (false), 6.0, L, R, true);
            bool fin = true; for (float x : L) fin &= std::isfinite (x);
            eng->allOff();
            check (fin, "mono + liuku + taivutus: äärellinen");
        }
        // kuorma: 8 ääntä
        {
            auto v = def.defaults(); auto eng = def.make(); eng->prepare (FS);
            Params p; p.v = &v; p.m = &idx; eng->apply (p);
            for (int n : { 48, 52, 55, 59, 60, 64, 67, 71 }) eng->noteOn (n, 0.8f);
            std::vector<float> L (256), R (256); Host h;
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < (int) (2 * FS / 256); ++i) eng->render (L.data(), R.data(), 256, h);
            const double pct = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2.0 * 100.0;
            std::printf ("  kuorma 8 ääntä: %.2f %%\n", pct);
        }
    }
    std::printf (fails ? "\n%d testiä epäonnistui\n" : "\nKaikki testit ok\n", fails);
    return fails ? 1 : 0;
}
