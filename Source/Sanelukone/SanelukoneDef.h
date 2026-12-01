#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Sanelukone.h"

namespace synp
{
class SanelukoneEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Sanelukone::P q;
        q.lengthSec = p ("len"); q.root = p.i ("root"); q.loop = p.b ("loop"); q.armed = p.b ("armed");
        q.wow = p ("wow"); q.flutter = p ("flutter"); q.wear = p ("wear"); q.hiss = p ("hiss"); q.sat = p ("sat"); q.start = p ("start");
        q.a = p ("att"); q.r = p ("rel"); q.volDb = p ("vol"); q.bendRange = p ("bend");
        k.set (q);
        const float rec = p ("rec");
        if (lastRec >= 0 && rec != lastRec) k.record();
        lastRec = rec;
    }
    void input (const float* l, const float* r, int n) override { k.input (l, r, n); }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    bool visual (std::vector<float>& out) const override { k.waveform (out); return true; }
    syn::Sanelukone k;
    float lastRec = -1;
};

inline SynthDef sanelukoneDef()
{
    SynthDef d;
    d.name = "Sanelukone";
    d.desc = "Äänittää muutaman sekunnin plugin-raidan audiotulosta (sivuketju/tulo) ja soittaa sen koskettimilta kuluneelta nauhalta: "
             "oma Mellotron mistä tahansa äänestä. C4 = alkuperäinen sävel. Nauha ei tallennu projektiin.";
    d.visual = 3;
    d.audioInput = true;
    d.sections = {
        { "Nauhoitus", {
            pa ("rec", "Nauhoita", "Nauhoittaa uuden pätkän tulosta"),
            pt ("armed", "Valmiustila", true, "Nauhoittaa automaattisesti ensimmäisestä äänestä, jos nauha on tyhjä"),
            pf ("len", "Pituus", 0.2f, 8, 2, "s", "Nauhoituksen pituus", 2),
            pi ("root", "Juurisävel", 24, 96, 60, "Sävel, jolla nauha soi alkuperäisellä nopeudella (60 = C4)"),
            pf ("start", "Aloituskohta", 0, 0.95f, 0, "%", "Mistä kohtaa nauhaa soitto alkaa"),
            pt ("loop", "Silmukka", false, "Nauha kiertää (muuten loppuu kuten Mellotronissa)"),
        } },
        { "Nauha", {
            pf ("wow", "Wow", 0, 1, 0.3f, "%", "Hidas sävelen huojunta"),
            pf ("flutter", "Flutter", 0, 1, 0.2f, "%", "Nopea väreily"),
            pf ("wear", "Kuluminen", 0, 1, 0.3f, "%", "Diskantin katoaminen"),
            pf ("hiss", "Kohina", 0, 1, 0.2f, "%", "Nauhakohina"),
            pf ("sat", "Saturaatio", 0, 1, 0.3f, "%", "Nauhan kyllästys"),
        } },
        { "Yleiset", {
            pf ("att", "Attack", 0.001f, 2, 0.005f, "s", "Nousu", 0.1f),
            pf ("rel", "Release", 0.005f, 4, 0.15f, "s", "Lasku", 0.3f),
            pf ("vol", "Voimakkuus", -40, 6, -4, "dB", "Lähtötaso"),
            pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Sanelukone", PV {} },
        { "Mellotron", PV { { "wow", 0.4f }, { "flutter", 0.3f }, { "wear", 0.45f }, { "sat", 0.4f }, { "att", 0.06f }, { "rel", 0.4f } } },
        { "Puhdas sampleri", PV { { "wow", 0 }, { "flutter", 0 }, { "wear", 0 }, { "hiss", 0 }, { "sat", 0 }, { "loop", 1 } } },
        { "Kulunut C-kasetti", PV { { "wow", 0.8f }, { "flutter", 0.6f }, { "wear", 0.8f }, { "hiss", 0.6f }, { "sat", 0.6f } } },
    };
    d.make = [] { return std::make_unique<SanelukoneEngine>(); };
    return d;
}
} // namespace synp
