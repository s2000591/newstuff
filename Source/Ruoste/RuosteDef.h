#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Ruoste.h"

namespace synp
{
class RuosteEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Ruoste::P q;
        q.wearRate = p ("wrate"); q.wearExtra = p ("wextra");
        q.mix = p ("mix"); q.pw = p ("pw"); q.detune = p ("detune"); q.sub = p ("sub");
        q.cutoff = p ("cut"); q.reso = p ("res"); q.fenv = p ("fenv"); q.fdec = p ("fdec");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol"); q.octave = p.i ("oct");
        k.set (q);
        const float h = p ("service");
        if (lastService >= 0 && h != lastService) k.service();
        lastService = h;
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    std::vector<std::pair<std::string, float>> saveState() const override { return { { "kuluma", (float) k.getWear() } }; }
    void loadState (const std::vector<std::pair<std::string, float>>& st) override { for (auto& kv : st) if (kv.first == "kuluma") k.setWear (kv.second); }
    bool visual (std::vector<float>& out) const override { out.assign (1, (float) (k.wearLevel() / 2.0)); return true; }
    syn::Ruoste k;
    float lastService = -1;
};

inline SynthDef ruosteDef()
{
    SynthDef d;
    d.name = "Ruoste";
    d.desc = "Syntikka, joka vanhenee: jokainen soitettu nuotti kuluttaa sitä. Viritys alkaa ajelehtia, suodin takertelee, kontaktit "
             "rätisevät ja diskantti tummuu. Kuluma tallentuu projektiin ja näkyy alla. Huolto palauttaa uudeksi.";
    d.visual = 3;
    d.sections = {
        { "Kuluminen", {
            pf ("wrate", "Kulumisnopeus", 0, 1, 0.3f, "%", "Kuinka paljon jokainen nuotti kuluttaa (0 = ei kulu)"),
            pf ("wextra", "Lisäkuluma", 0, 1, 0, "%", "Kuluma suoraan nupista (kokeiluun)"),
            pa ("service", "Huolto", "Palauttaa laitteen uudeksi (kuluma nollaan)"),
        } },
        { "Oskillaattorit", {
            pf ("mix", "Saha ↔ pulssi", 0, 1, 0.5f, "%", "Oskillaattorien sekoitus"),
            pf ("pw", "Pulssin leveys", 0.05f, 0.95f, 0.5f, "%", "Pulssin leveys"),
            pf ("detune", "Huojunta", 0, 30, 6, "c", "Oskillaattorien viritysero"),
            pf ("sub", "Ali", 0, 1, 0.2f, "%", "Alioktaavi"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Suodin", {
            pf ("cut", "Cutoff", 40, 16000, 1800, "Hz", "24 dB alipäästö", 1500),
            pf ("res", "Reso", 0, 1, 0.3f, "%", "Resonanssi"),
            pf ("fenv", "Verho", 0, 1, 0.4f, "%", "Suodinverhon määrä"),
            pf ("fdec", "Verhon lasku", 0.01f, 3, 0.4f, "s", "Suodinverhon laskuaika", 0.4f),
        } },
        ampSection (0.005f, 0.4f, 0.7f, 0.3f),
        masterSection (-8.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Uusi laite", PV {} },
        { "Kirpputorilöytö", PV { { "wextra", 0.6f }, { "wrate", 0.5f } } },
        { "Kellarin kätköistä", PV { { "wextra", 1.0f }, { "cut", 1200 }, { "res", 0.5f } } },
        { "Kuluva basso", PV { { "oct", -1 }, { "cut", 700 }, { "res", 0.45f }, { "fenv", 0.6f }, { "fdec", 0.25f }, { "mono", 1 }, { "wrate", 0.6f } } },
        { "Hidas rapistuminen -pad", PV { { "att", 0.8f }, { "rel", 1.5f }, { "detune", 14 }, { "cut", 2500 }, { "wrate", 0.15f } } },
    };
    d.make = [] { return std::make_unique<RuosteEngine>(); };
    return d;
}
} // namespace synp
