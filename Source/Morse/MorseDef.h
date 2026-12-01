#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Morse.h"

namespace synp
{
class MorseEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Morse::P q;
        q.wpm = p ("wpm");
        static const double sync[] = { 0, 0.0625, 0.125, 0.25, 1.0 / 6.0 };
        q.syncBeats = sync[std::clamp (p.i ("sync"), 0, 4)];
        q.wave = p.i ("wave"); q.edge = p ("edge"); q.chirp = p ("chirp"); q.noise = p ("noise"); q.fade = p ("fade"); q.fadeRate = p ("frate");
        q.loop = p.b ("loop"); q.tone = p ("tone"); q.r = p ("rel"); q.volDb = p ("vol"); q.octave = p.i ("oct"); q.bendRange = p ("bend");
        k.set (q);
    }
    void setText (const std::string& t) override { k.setText (t); }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    syn::Morse k;
};

inline SynthDef morseDef()
{
    SynthDef d;
    d.name = "Morse";
    d.desc = "Kirjoitettu teksti soi morsena nuotin korkeudella. Jokainen kosketin lähettää saman viestin omalla sävelellään, "
             "joten sointu on monta lennätintä päällekkäin. Rytmi tulee tekstistä (myös Ä, Ö ja Å).";
    d.text = true; d.textDefault = "CQ CQ DE OH1 K";
    d.textTip = "Lähetettävä teksti (kirjaimet, numerot, välimerkit; välilyönti = sanaväli)";
    d.sections = {
        { "Lähetys", {
            pf ("wpm", "Nopeus", 3, 60, 18, "wpm", "Sanoja minuutissa (PARIS)", 18),
            pc ("sync", "Tahdistus", "Ei|1/64|1/32|1/16|1/16T", 0, "Yksikkö = jako isännän tahdista"),
            pt ("loop", "Toisto", true, "Viesti alkaa alusta niin kauan kuin kosketin on pohjassa"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Lähetin", {
            pc ("wave", "Aalto", "Sini|Kantti|Saha", 0, "Äänen aaltomuoto"),
            pf ("edge", "Reunat", 0.0005f, 0.03f, 0.005f, "s", "Avainnuksen reunojen pehmeys (pieni = napsuva)"),
            pf ("chirp", "Sirkutus", 0, 1, 0, "%", "Vanhan lähettimen taajuushyppy avainnettaessa"),
            pf ("tone", "Sävy", 300, 18000, 8000, "Hz", "Vastaanottimen alipäästö", 3000),
        } },
        { "Ilmakehä", {
            pf ("noise", "Kohina", 0, 1, 0, "%", "Taustakohina"),
            pf ("fade", "Häipyminen", 0, 1, 0, "%", "Hidas häipyminen (QSB)"),
            pf ("frate", "Häipymisnopeus", 0.02f, 3, 0.3f, "Hz", "Häipymisen tahti", 0.3f),
        } },
        { "Yleiset", {
            pf ("rel", "Release", 0.005f, 3, 0.05f, "s", "Hiljenemisaika kosketinta päästettäessä", 0.2f),
            pf ("vol", "Voimakkuus", -40, 6, -10, "dB", "Lähtötaso"),
            pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Radioamatööri", PV {}, "CQ CQ DE OH1 K" },
        { "Hätäviesti", PV { { "wpm", 12 }, { "noise", 0.4f }, { "fade", 0.5f }, { "tone", 2500 } }, "SOS SOS SOS" },
        { "Rytmikone", PV { { "sync", 3 }, { "wave", 1 }, { "edge", 0.001f }, { "tone", 6000 } }, "KIITOS" },
        { "Kaukainen asema", PV { { "noise", 0.6f }, { "fade", 0.8f }, { "frate", 0.15f }, { "chirp", 0.6f }, { "tone", 1800 } }, "TERVEISIÄ SUOMESTA" },
        { "Sahalennätin", PV { { "wave", 2 }, { "wpm", 30 }, { "tone", 4000 } }, "MORSE" },
        { "Hidas tahti", PV { { "sync", 2 }, { "edge", 0.01f } }, "ÄÖÅ" },
    };
    d.make = [] { return std::make_unique<MorseEngine>(); };
    return d;
}
} // namespace synp
