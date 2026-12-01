#pragma once
// Kupla: fysikaalinen kuplasyntikka. Määrittely ilman JUCEa (testit käyttävät samaa).
#include "../Synth/SynthCore.h"
#include "syntikat/Kupla.h"

namespace synp
{
class KuplaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Kupla::P q;
        q.mode = p.i ("mode");
        q.rate = p ("rate");
        static const double sync[] = { 0, 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.5, 1.0 };
        q.syncBeats = sync[std::clamp (p.i ("sync"), 0, 6)];
        q.jitter = p ("jitter"); q.spread = p ("spread");
        q.chirp = p ("chirp"); q.cycles = p ("cycles"); q.shape = p ("shape"); q.click = p ("click");
        q.octave = p.i ("oct");
        q.body = p ("body"); q.bodyWave = p.i ("bodyw"); q.boil = p ("boil");
        q.cutoff = p ("cut"); q.reso = p ("res"); q.envAmt = p ("fenv"); q.drive = p ("drive");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.playing ? h.ppq : -1.0); }
    syn::Kupla k;
};

inline SynthDef kuplaDef()
{
    SynthDef d;
    d.name = "Kupla";
    d.desc = "Fysikaalinen kuplamalli: jokainen nuotti on virta resonoivia kuplia, joiden sävel nousee pintaa kohti. "
             "Sävel-tilassa pulputtava goa-basso, Luonnollinen-tilassa kiehuva kattila, Pisara-tilassa vesipisarat.";
    d.sections = {
        { "Kuplat", {
            pc ("mode", "Tila", "Sävel|Luonnollinen|Pisara", 0, "Sävel = kuplat soitetussa sävelessä, Luonnollinen = koot arvotaan, Pisara = yksi pisara per nuotti"),
            pf ("rate", "Tiheys", 0.5f, 120, 8, "/s", "Kuplia sekunnissa (kun tahdistus on pois)", 10),
            pc ("sync", "Tahdistus", "Ei|1/32|1/16T|1/16|1/8T|1/8|1/4", 3, "Kupla joka jaolla isännän tahtiin (soitettaessa)"),
            pf ("jitter", "Hajonta", 0, 1, 0.1f, "%", "Ajoituksen satunnaisuus (vapaassa tilassa)"),
            pf ("spread", "Koot", 0, 24, 0, "st", "Kuplien koon (sävelen) hajonta"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Kuplien oktaavi"),
        } },
        { "Kupla", {
            pf ("chirp", "Nousu", 0, 3, 0.6f, "", "Kuinka paljon sävel nousee kuplan aikana (0 = puhdas pling)"),
            pf ("cycles", "Soiton pituus", 0.5f, 60, 6, "", "Jaksoja ennen vaimenemista: pieni = bloop, iso = soiva", 8),
            pf ("shape", "Muoto", 0, 1, 0.2f, "%", "Sinistä tukevampaan (saturaatio)"),
            pf ("click", "Isku", 0, 1, 0.15f, "%", "Kuplan syntymän napsahdus"),
            pf ("boil", "Kiehunta", 0, 1, 0, "%", "Pieniä korkeita kuplia taustalle"),
        } },
        { "Runko ja suodin", {
            pf ("body", "Runko", 0, 1, 0.3f, "%", "Jatkuva ääni kuplien alla"),
            pc ("bodyw", "Rungon aalto", "Sini|Saha", 0, "Rungon aaltomuoto"),
            pf ("cut", "Cutoff", 40, 16000, 2500, "Hz", "Alipäästö", 1500),
            pf ("res", "Reso", 0, 1, 0.3f, "%", "Resonanssi"),
            pf ("fenv", "Verho", 0, 1, 0.3f, "%", "Nuotin alun suodinavautuma"),
            pf ("drive", "Särö", 0, 1, 0.2f, "%", "Saturaatio"),
        } },
        ampSection (0.003f, 0.3f, 0.9f, 0.25f),
        masterSection (-6.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Pulputtava goa-basso", PV { { "mode", 0 }, { "sync", 3 }, { "chirp", 0.8f }, { "cycles", 3 }, { "shape", 0.5f }, { "body", 0.35f },
                                        { "bodyw", 1 }, { "cut", 900 }, { "res", 0.45f }, { "fenv", 0.5f }, { "drive", 0.4f }, { "oct", -1 },
                                        { "rel", 0.08f }, { "mono", 1 }, { "glide", 0.03f } } },
        { "Bloop-basso", PV { { "mode", 0 }, { "sync", 5 }, { "chirp", 1.6f }, { "cycles", 2 }, { "shape", 0.3f }, { "body", 0.1f },
                               { "cut", 1400 }, { "res", 0.3f }, { "oct", -1 }, { "mono", 1 } } },
        { "Vesipisarat", PV { { "mode", 2 }, { "chirp", 1.2f }, { "cycles", 12 }, { "click", 0.35f }, { "body", 0 }, { "cut", 12000 },
                               { "res", 0.0f }, { "oct", 2 }, { "sus", 0 }, { "dec", 1.5f }, { "rel", 1.2f }, { "vol", -4 } } },
        { "Kiehuva kattila", PV { { "mode", 1 }, { "rate", 35 }, { "jitter", 0.9f }, { "spread", 10 }, { "chirp", 0.9f }, { "cycles", 5 },
                                   { "boil", 0.7f }, { "body", 0 }, { "cut", 9000 }, { "res", 0.1f }, { "oct", 2 }, { "att", 0.4f }, { "rel", 1.5f } } },
        { "Akvaario", PV { { "mode", 1 }, { "rate", 4 }, { "jitter", 0.7f }, { "spread", 5 }, { "chirp", 0.5f }, { "cycles", 9 },
                            { "body", 0 }, { "cut", 6000 }, { "oct", 1 }, { "att", 0.2f }, { "rel", 2.0f } } },
        { "Kuplaplingit", PV { { "mode", 2 }, { "chirp", 0.15f }, { "cycles", 30 }, { "shape", 0.1f }, { "click", 0.05f }, { "body", 0 },
                                { "cut", 10000 }, { "oct", 1 }, { "sus", 0 }, { "dec", 2.5f }, { "rel", 2.0f } } },
        { "Suokaasu", PV { { "mode", 1 }, { "rate", 2 }, { "jitter", 1.0f }, { "spread", 7 }, { "chirp", 1.4f }, { "cycles", 3 },
                            { "shape", 0.6f }, { "body", 0.15f }, { "cut", 700 }, { "res", 0.5f }, { "drive", 0.5f }, { "oct", -2 } } },
        { "Chip-kuplat", PV { { "mode", 0 }, { "sync", 1 }, { "chirp", 2.5f }, { "cycles", 1.5f }, { "shape", 1.0f }, { "body", 0 },
                               { "cut", 8000 }, { "drive", 0.7f }, { "oct", 1 } } },
    };
    d.make = [] { return std::make_unique<KuplaEngine>(); };
    return d;
}
} // namespace synp
