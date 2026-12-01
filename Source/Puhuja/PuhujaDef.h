#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Puhuja.h"

namespace synp
{
class PuhujaEngine : public Engine
{
public:
    explicit PuhujaEngine (bool st) : station (st) {}
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Puhuja::P q;
        q.speed = p ("speed"); q.shift = p ("shift"); q.breath = p ("breath"); q.vib = p ("vib"); q.inton = p ("inton"); q.lofi = p ("lofi");
        q.loop = p.b ("loop"); q.a = p ("att"); q.r = p ("rel"); q.volDb = p ("vol"); q.octave = p.i ("oct"); q.bendRange = p ("bend");
        q.station = station;
        if (station) { q.radio = p ("radio"); q.jammer = p ("jammer"); q.chime = p ("chime"); }
        k.set (q);
    }
    void setText (const std::string& t) override { k.setText (t); }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    syn::Puhuja k;
    bool station = false;
};

inline Section puheSection (float lofi)
{
    return { "Ääni", {
        pf ("speed", "Nopeus", 0.3f, 2.5f, 1.0f, "x", "Puheen nopeus", 1),
        pf ("shift", "Formantit", 0.6f, 1.6f, 1.0f, "x", "Äänen koko: pieni = iso ja tumma, iso = pieni ja kirkas", 1),
        pf ("breath", "Hengitys", 0, 1, 0.1f, "%", "Kuiskaava kohina äänessä"),
        pf ("vib", "Vibrato", 0, 1, 0.2f, "%", "Laulun vibrato"),
        pf ("inton", "Intonaatio", 0, 1, 0.5f, "%", "0 = robotti (tasainen sävel), 1 = lause laskee loppua kohti ja elää"),
        pf ("lofi", "80-luku", 0, 1, lofi, "%", "Näytetaajuus ja bitit alas"),
        pt ("loop", "Toisto", false, "Teksti alkaa alusta niin kauan kuin kosketin on pohjassa"),
        pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
    } };
}

inline SynthDef puhujaDef()
{
    SynthDef d;
    d.name = "Puhuja";
    d.desc = "80-luvun puhesyntetisaattori, joka laulaa kirjoitetun suomenkielisen tekstin soitetulla sävelellä. Jokainen kosketin "
             "aloittaa tekstin alusta omalla sävelellään. Numerot luetaan suomeksi. Kokeellinen: selkeys vaihtelee.";
    d.text = true; d.textDefault = "hyvää huomenta, tämä on suomenkielinen puhesyntetisaattori";
    d.textTip = "Laulettava teksti (kirjoita kuten äännetään: kaksoiskirjain = pitkä äänne)";
    d.sections = {
        puheSection (0.5f),
        { "Yleiset", {
            pf ("att", "Attack", 0.001f, 1, 0.005f, "s", "Nousu", 0.05f),
            pf ("rel", "Release", 0.005f, 3, 0.2f, "s", "Lasku", 0.2f),
            pf ("vol", "Voimakkuus", -40, 6, -6, "dB", "Lähtötaso"),
            pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Kotitietokone", PV {}, "hyvää huomenta, tämä on suomenkielinen puhesyntetisaattori" },
        { "Robottikuoro", PV { { "inton", 0 }, { "vib", 0 }, { "lofi", 0.8f }, { "loop", 1 } }, "me olemme koneita" },
        { "Laulava kone", PV { { "inton", 0.2f }, { "vib", 0.6f }, { "speed", 0.6f }, { "lofi", 0.2f } }, "laa laa laa, tuu tuu tuu" },
        { "Pieni ääni", PV { { "shift", 1.35f }, { "speed", 1.3f } }, "hei hei" },
        { "Jättiläinen", PV { { "shift", 0.7f }, { "speed", 0.7f }, { "oct", -1 } }, "minä olen vuori" },
        { "Kuiskaus", PV { { "breath", 0.9f }, { "lofi", 0.3f } }, "älä kerro kenellekään" },
    };
    d.make = [] { return std::make_unique<PuhujaEngine> (false); };
    return d;
}
} // namespace synp
