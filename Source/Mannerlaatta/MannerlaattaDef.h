#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Mannerlaatta.h"

namespace synp
{
class MannerlaattaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Mannerlaatta::P q;
        q.era = p ("era"); q.relief = p ("relief"); q.erosion = p ("erosion"); q.stretch = p ("stretch"); q.drift = p ("drift");
        q.quake = p ("quake"); q.width = p ("width"); q.glideSec = p ("glide"); q.a = p ("att"); q.r = p ("rel"); q.volDb = p ("vol"); q.octave = p.i ("oct");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    bool visual (std::vector<float>& out) const override { k.landscape (out); return true; }
    syn::Mannerlaatta k;
};

inline SynthDef mannerlaattaDef()
{
    SynthDef d;
    d.name = "Mannerlaatta";
    d.desc = "Drooni geologisella aikaskaalalla: 40 osasävelen maisema, jossa vuoristot nousevat ja vajoavat. Sävelen muutos "
             "kestää minuutteja, ja yksi sointu riittää koko biisiin. Maisema näkyy alla.";
    d.visual = 3;
    d.sections = {
        { "Maisema", {
            pf ("era", "Aikakausi", 2, 600, 30, "s", "Kuinka nopeasti maisema muuttuu", 30),
            pf ("relief", "Vuoristot", 0, 1, 0.7f, "%", "0 = tasainen spektri, 1 = jyrkät yksittäiset huiput"),
            pf ("erosion", "Eroosio", 0, 1, 0.5f, "%", "Korkeiden osasävelten kuluminen"),
            pf ("stretch", "Venytys", -1, 1, 0, "", "Epäharmonisuus: + venyttää, − kutistaa"),
            pf ("drift", "Ajelehdinta", 0, 1, 0.2f, "%", "Osasävelten hidas vireen vaeltelu"),
            pf ("quake", "Maanjäristys", 0, 1, 0, "%", "Äkilliset maiseman siirrot ja jyrinä"),
        } },
        { "Aika", {
            pf ("glide", "Liuku", 0.1f, 600, 60, "s", "Sävelen muutoksen kesto (legato)", 30),
            pf ("att", "Nousu", 0.05f, 120, 8, "s", "Äänen nousuaika", 10),
            pf ("rel", "Lasku", 0.05f, 300, 20, "s", "Häipymisaika", 20),
        } },
        { "Yleiset", {
            pf ("width", "Leveys", 0, 1, 0.7f, "%", "Osasävelten levitys stereokuvaan"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
            pf ("vol", "Voimakkuus", -40, 6, -10, "dB", "Lähtötaso"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Kilpi", PV {} },
        { "Vuoristo", PV { { "relief", 0.95f }, { "erosion", 0.3f }, { "era", 15 } } },
        { "Hidas laatta", PV { { "era", 240 }, { "glide", 300 }, { "att", 40 }, { "rel", 60 } } },
        { "Basaltti", PV { { "stretch", 0.4f }, { "relief", 0.8f }, { "erosion", 0.7f }, { "oct", -1 } } },
        { "Maanjäristys", PV { { "quake", 0.6f }, { "era", 20 }, { "relief", 0.85f } } },
        { "Kristallit", PV { { "stretch", -0.3f }, { "erosion", 0.1f }, { "relief", 0.9f }, { "oct", 1 }, { "drift", 0.5f } } },
        { "Nopea eroosio", PV { { "era", 3 }, { "glide", 2 }, { "att", 1 }, { "rel", 4 } } },
    };
    d.make = [] { return std::make_unique<MannerlaattaEngine>(); };
    return d;
}
} // namespace synp
