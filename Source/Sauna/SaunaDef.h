#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Sauna.h"

namespace synp
{
class SaunaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Sauna::P q;
        q.loyly = p ("loyly"); q.loylyTime = p ("ltime"); q.sizzle = p ("sizzle"); q.creak = p ("creak"); q.creakRough = p ("rough");
        q.vihta = p ("vihta"); q.vihtaLen = p ("vlen"); q.kiuas = p ("kiuas"); q.temp = p ("temp");
        q.a = p ("att"); q.r = p ("rel"); q.volDb = p ("vol"); q.octave = p.i ("oct"); q.width = p ("width"); q.bendRange = p ("bend");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    syn::Sauna k;
};

inline SynthDef saunaDef()
{
    SynthDef d;
    d.name = "Sauna";
    d.desc = "Löyly on luonnon oma riser: kohinapyyhkäisy nousee soitettuun säveleen ja sihisee kivillä. Lauteet narisevat sävelessä, "
             "vihta on virveli ja kiuas naksuu. Lämpötila muuttaa kaiken sävyä.";
    d.sections = {
        { "Löyly", {
            pf ("loyly", "Löyly", 0, 1, 0.7f, "%", "Kohinapyyhkäisy säveleen"),
            pf ("ltime", "Nousu", 0.05f, 8, 1.2f, "s", "Kuinka kauan löyly nousee", 1),
            pf ("sizzle", "Sihinä", 0, 1, 0.5f, "%", "Kivien sihinä heiton alussa"),
            pf ("temp", "Lämpötila", 0, 1, 0.6f, "%", "Haalea = tumma ja harva, kuuma = kirkas ja rätisevä"),
        } },
        { "Lauteet ja vihta", {
            pf ("creak", "Narina", 0, 1, 0.4f, "%", "Lauteiden kitkanarina sävelessä"),
            pf ("rough", "Karheus", 0, 1, 0.5f, "%", "Narinan epätasaisuus"),
            pf ("vihta", "Vihta", 0, 1, 0.5f, "%", "Lehtevä isku nuotin alussa"),
            pf ("vlen", "Iskun pituus", 0.02f, 0.5f, 0.12f, "s", "Vihtaiskun kesto", 0.12f),
            pf ("kiuas", "Kiuas", 0, 1, 0.3f, "%", "Kiukaan naksahdukset, kun jotain soi"),
        } },
        { "Yleiset", {
            pf ("att", "Attack", 0.001f, 4, 0.01f, "s", "Nousu", 0.2f),
            pf ("rel", "Release", 0.01f, 8, 0.8f, "s", "Lasku", 1),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
            pf ("width", "Leveys", 0, 1, 0.6f, "%", "Stereoleveys"),
            pf ("vol", "Voimakkuus", -40, 6, -8, "dB", "Lähtötaso"),
            pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Lauantaisauna", PV {} },
        { "Löylyriser", PV { { "loyly", 1 }, { "ltime", 4 }, { "creak", 0 }, { "vihta", 0 }, { "kiuas", 0.2f }, { "rel", 2 } } },
        { "Narisevat lauteet", PV { { "loyly", 0 }, { "creak", 0.9f }, { "rough", 0.7f }, { "vihta", 0 }, { "oct", -1 } } },
        { "Vihtavirveli", PV { { "loyly", 0 }, { "creak", 0 }, { "vihta", 1 }, { "vlen", 0.18f }, { "kiuas", 0 }, { "rel", 0.2f } } },
        { "Savusauna", PV { { "temp", 0.9f }, { "kiuas", 0.8f }, { "sizzle", 0.9f }, { "ltime", 2.5f } } },
        { "Haalea mökki", PV { { "temp", 0.15f }, { "loyly", 0.5f }, { "creak", 0.6f }, { "kiuas", 0.1f } } },
    };
    d.make = [] { return std::make_unique<SaunaEngine>(); };
    return d;
}
} // namespace synp
