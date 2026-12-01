#pragma once
// Skanneri: scanned synthesis.
#include "../Synth/SynthCore.h"
#include "syntikat/Skanneri.h"

namespace synp
{
class SkanneriEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Skanneri::P q;
        q.stiff = p ("stiff"); q.centre = p ("centre"); q.damp = p ("damp"); q.mass = p ("mass"); q.speed = p ("speed");
        q.shape = p.i ("shape"); q.hammerPos = p ("hpos"); q.hammerWidth = p ("hwidth"); q.path = p.i ("path"); q.loopString = p.b ("ring");
        q.push = p ("push"); q.pushRate = p ("prate"); q.cutoff = p ("cut"); q.reso = p ("res"); q.octave = p.i ("oct");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void modWheel (double v) override { k.modWheel (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    bool visual (std::vector<float>& out) const override { k.shapeOf (out); return true; }
    syn::Skanneri k;
};

inline SynthDef skanneriDef()
{
    SynthDef d;
    d.name = "Skanneri";
    d.desc = "Scanned synthesis: hitaasti heiluva jousi-massa-ketju luetaan aaltomuodoksi soitetun sävelen tahdissa. "
             "Nuotti tönäisee ketjua, ja sitä voi tönäistä kesken nuotin (Tönäisy tai modulaatiopyörä). Ketju näkyy alla.";
    d.visual = 1;
    d.sections = {
        { "Ketju", {
            pf ("stiff", "Jäykkyys", 0, 1, 0.3f, "%", "Naapurijousten jäykkyys: jäykkä = nopea, kirkas liike"),
            pf ("centre", "Keskitys", 0, 1, 0.05f, "%", "Jousi, joka vetää massoja keskelle"),
            pf ("damp", "Vaimennus", 0, 1, 0.1f, "%", "Kuinka nopeasti liike hiipuu"),
            pf ("mass", "Massa", 0.1f, 4, 1, "x", "Raskaampi = hitaampi", 1),
            pf ("speed", "Nopeus", 0.05f, 10, 1, "x", "Fysiikan aikaskaala: kuinka nopeasti sointi elää", 1),
            pt ("ring", "Rengas", true, "Ketju renkaana (muuten päät kiinni)"),
        } },
        { "Tönäisy", {
            pc ("shape", "Muoto", "Vasara|Sini|Kohina|Näppäys|Kaksi vasaraa", 0, "Nuotin alun tönäisyn muoto"),
            pf ("hpos", "Kohta", 0, 1, 0.3f, "%", "Mihin kohtaan ketjua tönäistään"),
            pf ("hwidth", "Leveys", 0.02f, 0.5f, 0.15f, "%", "Vasaran leveys"),
            pf ("push", "Tönäisy", 0, 1, 0, "%", "Jatkuva tönäisy kesken nuotin (myös modulaatiopyörä)"),
            pf ("prate", "Tahti", 0.2f, 30, 4, "/s", "Jatkuvan tönäisyn tiheys", 4),
        } },
        { "Luku", {
            pc ("path", "Polku", "Suora|Edestakainen|Hyppivä|Satunnainen", 0, "Missä järjestyksessä lukupää käy massat"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
            pf ("cut", "Cutoff", 100, 18000, 12000, "Hz", "Alipäästö", 3000),
            pf ("res", "Reso", 0, 1, 0.1f, "%", "Resonanssi"),
        } },
        ampSection (0.005f, 0.5f, 0.8f, 0.4f),
        masterSection (-6.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Elävä aalto", PV {} },
        { "Hidas meri", PV { { "stiff", 0.15f }, { "damp", 0.02f }, { "speed", 0.3f }, { "shape", 2 }, { "push", 0.3f }, { "prate", 1 }, { "att", 0.8f }, { "rel", 2 } } },
        { "Kellomainen", PV { { "stiff", 0.8f }, { "damp", 0.3f }, { "shape", 3 }, { "hpos", 0.15f }, { "sus", 0 }, { "dec", 1.5f }, { "rel", 1 }, { "path", 2 } } },
        { "Kiukkuinen basso", PV { { "stiff", 0.5f }, { "damp", 0.25f }, { "speed", 2.5f }, { "shape", 0 }, { "hwidth", 0.05f }, { "path", 3 }, { "cut", 2500 },
                                    { "res", 0.4f }, { "oct", -1 }, { "mono", 1 } } },
        { "Kaksi vasaraa -pad", PV { { "shape", 4 }, { "stiff", 0.25f }, { "damp", 0.04f }, { "centre", 0.15f }, { "push", 0.15f }, { "att", 0.5f }, { "rel", 1.5f } } },
        { "Kohinakieli", PV { { "shape", 2 }, { "stiff", 0.6f }, { "damp", 0.5f }, { "speed", 4 }, { "path", 1 }, { "sus", 0.3f } } },
    };
    d.make = [] { return std::make_unique<SkanneriEngine>(); };
    return d;
}
} // namespace synp
