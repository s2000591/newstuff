#pragma once
// Efektimoottori (ei JUCEa): algoritmin vaihto häivyttäen, viivekompensoitu kuiva/märkä-sekoitus,
// märän suotimet ja leveys, ulostulotaso. Pluginin processBlock ja testit käyttävät tätä samaa.
#include <algorithm>
#include <cmath>
#include <vector>
#include "AlgoCore.h"
#include "Reverbs.h"

namespace fxp
{
struct Globals
{
    int algo = 0;
    float mix = 1.0f;         // 0..1 (lineaarinen: insert-efektit)
    float locut = 20, hicut = 20000;
    float width = 1;          // 0..2
    float outDb = 0;
    bool freeze = false, sync = false;
    int div = 9;              // divisions()-indeksi (1/4)
};

class FxEngine
{
public:
    void init (const std::vector<AlgoDef>& d)
    {
        defs = &d;
        algos.clear();
        for (auto& a : d) { algos.push_back (a.make()); algos.back()->tr = &tr; }
        vals.assign (d.size(), {});
        applied.assign (d.size(), {});
        for (size_t i = 0; i < d.size(); ++i)
            for (auto& p : d[i].params) vals[i].push_back (p.def);
    }
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& a : algos) { a->prepare (fs); a->reset(); }
        for (auto& a : applied) a.clear();
        for (auto& p : dry) p.allocate ((int) (0.25 * fs) + 16);
        fadeStep = 1.0f / (float) (0.02 * fs);
        smoothA = (float) (1.0 - std::exp (-1.0 / (0.02 * fs)));
        cur = pending = std::clamp (g.algo, 0, (int) algos.size() - 1);
        fade = 1.0f;
        reset();
        prepared = true;
    }
    void reset()
    {
        for (auto& p : dry) p.clear();
        for (int c = 0; c < 2; ++c) { hp[c].reset(); lp[c].reset(); }
        if (! algos.empty()) algos[(size_t) cur]->reset();
    }
    void setGlobals (const Globals& gl)
    {
        g = gl;
        pending = std::clamp (g.algo, 0, (int) algos.size() - 1);
    }
    std::vector<float>& values (int algo) { return vals[(size_t) algo]; }
    int current() const { return cur; }
    int latency() const { return algos.empty() ? 0 : algos[(size_t) cur]->latency(); }
    const Algo* algo (int i) const { return algos[(size_t) i].get(); }
    void noteOn (int n) { for (auto& a : algos) a->noteOn (n); }
    void noteOff (int n) { for (auto& a : algos) a->noteOff (n); }

    // käsittelee n näytettä paikallaan. ppq0 < 0 = isäntä ei soita. sc = sivuketju (voi olla nullptr)
    void process (float* L, float* R, int n, double bpm, double ppq0 = -1.0, const float* scL = nullptr, const float* scR = nullptr)
    {
        if (! prepared || algos.empty()) return;
        Ctx ctx;
        ctx.bpm = bpm > 0 ? bpm : 120.0;
        ctx.freeze = g.freeze;
        ctx.syncSeconds = g.sync ? 60.0 / ctx.bpm * divisionBeats (g.div) : -1.0;
        applyIfChanged (cur, ctx);
        tr.bpm = ctx.bpm; tr.playing = ppq0 >= 0; tr.sidechain = scL != nullptr;
        const double ppqStep = ctx.bpm / 60.0 / fs;

        const bool hpOn = g.locut > 21.0f, lpOn = g.hicut < 19500.0f;
        if (g.locut != lastLo) { for (auto& f : hp) f.set (g.locut, 0.707, fs); lastLo = g.locut; }
        if (g.hicut != lastHi) { for (auto& f : lp) f.set (g.hicut, 0.707, fs); lastHi = g.hicut; }
        const float mix = std::clamp (g.mix, 0.0f, 1.0f);
        const float outT = std::pow (10.0f, g.outDb / 20.0f);
        const float widthT = std::clamp (g.width, 0.0f, 2.0f);

        for (int i = 0; i < n; ++i)
        {
            if (pending != cur)
            {
                fade -= fadeStep;
                if (fade <= 0.0f)
                {
                    fade = 0.0f;
                    algos[(size_t) cur]->reset();
                    cur = pending;
                    algos[(size_t) cur]->reset();
                    applied[(size_t) cur].clear();
                    applyIfChanged (cur, ctx);
                }
            }
            else if (fade < 1.0f) fade = std::min (1.0f, fade + fadeStep);

            mixG += smoothA * (mix - mixG);
            outG += smoothA * (outT - outG); widthG += smoothA * (widthT - widthG);

            tr.ppq = ppq0 >= 0 ? ppq0 + i * ppqStep : -1.0;
            if (scL) { tr.scL = scL[i]; tr.scR = scR ? scR[i] : scL[i]; }

            const float dl = L[i], dr = R[i];
            dry[0].push (dl); dry[1].push (dr);
            const int lat = algos[(size_t) cur]->latency();
            const float ddl = lat > 0 ? dry[0].get (lat + 1) : dl, ddr = lat > 0 ? dry[1].get (lat + 1) : dr;
            float wl = dl, wr = dr;
            algos[(size_t) cur]->process (wl, wr);
            if (! std::isfinite (wl) || ! std::isfinite (wr)) { wl = wr = 0; algos[(size_t) cur]->reset(); }
            double bp, h;
            if (hpOn) { hp[0].tick (wl, bp, h); wl = (float) h; hp[1].tick (wr, bp, h); wr = (float) h; }
            if (lpOn) { wl = (float) lp[0].tick (wl, bp, h); wr = (float) lp[1].tick (wr, bp, h); }
            const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * widthG;
            wl = m + s; wr = m - s;
            // vaihdon aikana märkä häivytetään ja kuiva soi
            const float w = mixG * fade;
            L[i] = outG * ((1.0f - w) * ddl + w * wl);
            R[i] = outG * ((1.0f - w) * ddr + w * wr);
        }
    }

private:
    void applyIfChanged (int a, const Ctx& ctx)
    {
        auto& v = vals[(size_t) a];
        auto& ap = applied[(size_t) a];
        const bool ctxChanged = ctx.syncSeconds != lastCtx.syncSeconds || ctx.freeze != lastCtx.freeze || ctx.bpm != lastCtx.bpm;
        if (ap.size() == v.size() && ! ctxChanged && std::equal (v.begin(), v.end(), ap.begin())) return;
        algos[(size_t) a]->apply (v.data(), ctx);
        ap = v;
        lastCtx = ctx;
    }

    const std::vector<AlgoDef>* defs = nullptr;
    std::vector<std::unique_ptr<Algo>> algos;
    std::vector<std::vector<float>> vals, applied;
    Globals g;
    Ctx lastCtx;
    Transport tr;
    double fs = 48000;
    int cur = 0, pending = 0;
    bool prepared = false;
    float fade = 1, fadeStep = 0.001f, smoothA = 0.001f;
    float mixG = 1, outG = 1, widthG = 1, lastLo = -1, lastHi = -1;
    kfx::rv::Delay dry[2];
    kfx::Svf hp[2], lp[2];
};
} // namespace fxp
