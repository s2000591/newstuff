#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Lumi.h"

namespace synp
{
class LumiEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Lumi::P q;
        q.frost = p ("frost"); q.stepLen = p ("step"); q.grain = p ("grain"); q.squeak = p ("squeak"); q.walk = p ("walk");
        static const double sync[] = { 0, 0.25, 0.5, 1.0, 1.0 / 3.0 };
        q.syncBeats = sync[std::clamp (p.i ("sync"), 0, 4)];
        q.heelToe = p ("heel"); q.width = p ("width"); q.volDb = p ("vol"); q.octave = p.i ("oct");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.playing ? h.ppq : -1.0); }
    syn::Lumi k;
};

inline SynthDef lumiDef()
{
    SynthDef d;
    d.name = "Lumi";
    d.desc = "Askeleet lumella: kiteiden murtumien parvi (kantapää, rulla, varvas). Pakkasella lumi narisee korkeammalta, joten "
             "lämpötila on sävelkorkeus. Pidetty kosketin kävelee.";
    d.sections = {
        { "Lumi", {
            pf ("frost", "Pakkanen", 0, 1, 0.6f, "%", "0 = suojakeli (pehmeä, tumma), 1 = kova pakkanen (kirskuva, korkea)"),
            pf ("grain", "Rakeisuus", 0, 1, 0.5f, "%", "Harvat isot kiteet ↔ tiheät pienet"),
            pf ("squeak", "Narina", 0, 1, 0.5f, "%", "Sävyllinen kirskunta soitetussa sävelessä"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Narinan oktaavi"),
        } },
        { "Askel", {
            pf ("step", "Askeleen pituus", 0.08f, 1.5f, 0.35f, "s", "Yhden askeleen kesto", 0.35f),
            pf ("heel", "Kantapää–varvas", 0, 1, 0.5f, "%", "Kantapään ja varpaan välinen aika"),
            pf ("walk", "Kävely", 0, 4, 0, "/s", "Askelia sekunnissa pidettäessä (0 = yksi askel)"),
            pc ("sync", "Tahdistus", "Ei|1/16|1/8|1/4|1/8T", 0, "Kävely isännän tahtiin"),
        } },
        { "Yleiset", {
            pf ("width", "Leveys", 0, 1, 0.5f, "%", "Vasen ja oikea jalka"),
            pf ("vol", "Voimakkuus", -40, 6, -6, "dB", "Lähtötaso"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Pakkasaamu", PV {} },
        { "Suojakeli", PV { { "frost", 0.1f }, { "squeak", 0.1f }, { "grain", 0.3f } } },
        { "Kirskuva kävely", PV { { "frost", 0.95f }, { "squeak", 0.9f }, { "walk", 1.8f } } },
        { "Lumirytmi 1/8", PV { { "sync", 2 }, { "step", 0.18f }, { "frost", 0.7f } } },
        { "Hanki", PV { { "grain", 0.9f }, { "step", 0.6f }, { "squeak", 0.2f } } },
    };
    d.make = [] { return std::make_unique<LumiEngine>(); };
    return d;
}
} // namespace synp
