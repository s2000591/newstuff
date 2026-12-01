#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Voimala.h"

namespace synp
{
class VoimalaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Voimala::P q;
        q.hum = p ("hum"); q.load = p ("load"); q.arc = p ("arc"); q.relay = p ("relay"); q.geiger = p ("geiger");
        static const double sync[] = { 0, 0.125, 0.25, 0.5, 1.0 };
        q.relayBeats = sync[std::clamp (p.i ("rsync"), 0, 4)]; q.relayProb = p ("rprob");
        q.width = p ("width"); q.a = p ("att"); q.r = p ("rel"); q.volDb = p ("vol"); q.octave = p.i ("oct"); q.bendRange = p ("bend");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.playing ? h.ppq : -1.0); }
    syn::Voimala k;
};

inline SynthDef voimalaDef()
{
    SynthDef d;
    d.name = "Voimala";
    d.desc = "Muuntajan hurina, valokaari, releet ja Geiger-rätinä viritettyinä soittimeksi. Hurina ja kaari soivat soitetussa "
             "sävelessä (G1 ≈ 50 Hz verkko), releet napsahtavat tahtiin ja Geiger rätisee sitä tiheämmin, mitä enemmän soi.";
    d.sections = {
        { "Muuntaja", {
            pf ("hum", "Hurina", 0, 1, 0.7f, "%", "Verkkohurina sävelessä"),
            pf ("load", "Kuorma", 0, 1, 0.3f, "%", "Kyllästys ja surina"),
            pf ("arc", "Valokaari", 0, 1, 0.2f, "%", "Rätisevä kaari, syttyy kahdesti jaksossa"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Releet ja säteily", {
            pf ("relay", "Releet", 0, 1, 0.3f, "%", "Releiden napsahdukset"),
            pc ("rsync", "Tahti", "Vain nuotit|1/32|1/16|1/8|1/4", 2, "Releet isännän tahtiin (pidettäessä)"),
            pf ("rprob", "Todennäköisyys", 0, 1, 0.5f, "%", "Releen napsahduksen todennäköisyys askeleella"),
            pf ("geiger", "Geiger", 0, 1, 0.2f, "%", "Säteily: harvasta rätinästä kohinaksi"),
        } },
        { "Yleiset", {
            pf ("att", "Nousu", 0.001f, 4, 0.02f, "s", "Hurinan nousu", 0.2f),
            pf ("rel", "Lasku", 0.005f, 6, 0.3f, "s", "Hurinan lasku", 0.5f),
            pf ("width", "Leveys", 0, 1, 0.5f, "%", "Äänten panorointi"),
            pf ("vol", "Voimakkuus", -40, 6, -8, "dB", "Lähtötaso"),
            pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Muuntamo", PV {} },
        { "Ylikuormitus", PV { { "load", 0.9f }, { "arc", 0.5f }, { "relay", 0.5f } } },
        { "Valokaarilead", PV { { "hum", 0.3f }, { "arc", 0.9f }, { "load", 0.6f }, { "relay", 0 }, { "geiger", 0 } } },
        { "Relekone", PV { { "hum", 0.2f }, { "relay", 1.0f }, { "rsync", 2 }, { "rprob", 0.7f }, { "geiger", 0 } } },
        { "Säteilyvyöhyke", PV { { "hum", 0.4f }, { "geiger", 0.8f }, { "arc", 0.1f }, { "relay", 0.1f } } },
        { "Hiljainen asema", PV { { "hum", 0.5f }, { "load", 0.1f }, { "arc", 0 }, { "relay", 0.1f }, { "rsync", 4 }, { "geiger", 0.05f }, { "att", 1.5f }, { "rel", 3 } } },
    };
    d.make = [] { return std::make_unique<VoimalaEngine>(); };
    return d;
}
} // namespace synp
