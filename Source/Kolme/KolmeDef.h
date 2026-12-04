#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/KolmeKappaletta.h"

namespace synp
{
class KolmeEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::KolmeKappalettaSyna::P q;
        q.r2 = p ("r2"); q.r3 = p ("r3"); q.fm = p ("fm"); q.chaos = p ("chaos"); q.speed = p ("speed"); q.bind = p ("bind");
        q.spread = p ("spread"); q.bright = p ("bright"); q.octave = p.i ("oct");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    bool visual (std::vector<float>& out) const override { k.bodies (out); return true; }
    syn::KolmeKappalettaSyna k;
};

inline SynthDef kolmeDef()
{
    SynthDef d;
    d.name = "Kolme kappaletta";
    d.desc = "Kolme toisiaan kiertävää kappaletta, joista jokainen on oskillaattori. Etäisyydet määräävät FM:n, paikat panoroinnin. "
             "Vakaa rata = hengittävä sointu, kaaos = kappaleet sinkoilevat ja sointi hajoaa. Radat näkyvät alla.";
    d.visual = 2;
    d.sections = {
        { "Kappaleet", {
            pf ("r2", "Suhde 2", 0.25f, 8, 1.5f, "x", "Toisen kappaleen taajuussuhde", 1.5f),
            pf ("r3", "Suhde 3", 0.25f, 8, 2.0f, "x", "Kolmannen kappaleen taajuussuhde", 2.0f),
            pf ("fm", "FM", 0, 2, 0.5f, "", "Kappaleiden välinen modulaatio (lähellä voimakkaampi). Pysyy sävynä; Kaaos lisää ristikkäistä takaisinkytkentää, joka hajottaa sointia"),
            pf ("bright", "Kirkkaus", 0, 1, 0.3f, "%", "Kunkin kappaleen oma takaisinkytkentä"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Rata", {
            pf ("chaos", "Kaaos", 0, 1, 0.1f, "%", "0 = vakaa kahdeksikkorata, 1 = massat eroavat ja radat hajoavat"),
            pf ("speed", "Nopeus", 0.05f, 40, 1, "x", "Ratojen nopeus", 1),
            pf ("bind", "Sidonta", 0, 1, 0.3f, "%", "Keskusjousi, joka tuo karkurit takaisin"),
            pf ("spread", "Leveys", 0, 1, 0.8f, "%", "Panorointi kappaleiden paikoista"),
        } },
        ampSection (0.05f, 0.5f, 0.8f, 0.8f),
        masterSection (-8.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Vakaa rata", PV {} },
        { "Hengittävä kvinttisointu", PV { { "r2", 1.5f }, { "r3", 3.0f }, { "fm", 0.25f }, { "speed", 0.3f }, { "att", 0.8f }, { "rel", 2 } } },
        { "Kaoottinen kello", PV { { "r2", 2.76f }, { "r3", 5.4f }, { "fm", 0.8f }, { "chaos", 0.6f }, { "sus", 0 }, { "dec", 2.5f }, { "rel", 2 } } },
        { "Sinkoileva basso", PV { { "r2", 1.0f }, { "r3", 2.0f }, { "fm", 1.2f }, { "chaos", 0.8f }, { "speed", 4 }, { "oct", -1 }, { "mono", 1 } } },
        { "Kiertolaiset", PV { { "r2", 1.25f }, { "r3", 1.5f }, { "fm", 0.4f }, { "speed", 0.15f }, { "spread", 1.0f }, { "att", 2 }, { "rel", 4 } } },
        { "Hajoava kohina", PV { { "fm", 2.0f }, { "chaos", 1.0f }, { "speed", 15 }, { "bright", 0.9f } } },
    };
    d.make = [] { return std::make_unique<KolmeEngine>(); };
    return d;
}
} // namespace synp
