#pragma once
// Pulsari: pulsarisynteesi, rytmistä säveleen.
#include "../Synth/SynthCore.h"
#include "syntikat/Pulsari.h"

namespace synp
{
class PulsariEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Pulsari::P q;
        q.pitchMode = p.i ("pmode"); q.rate = p ("rate");
        static const double sync[] = { 0, 0.125, 0.25, 0.5, 1.0, 1.0 / 3.0, 1.0 / 6.0 };
        q.syncBeats = sync[std::clamp (p.i ("sync"), 0, 6)];
        q.formant = p ("formant"); q.formantSweep = p ("fsweep"); q.wave = p.i ("wave"); q.window = p.i ("win"); q.duty = p ("duty");
        q.drop = p ("drop"); q.dropTime = p ("droptime");
        uint8_t m = 0; for (int i = 0; i < 8; ++i) if (p.b (("m" + std::to_string (i)).c_str())) m |= (uint8_t) (1u << i);
        q.mask = m; q.maskLen = p.i ("mlen"); q.chance = p ("chance");
        q.cutoff = p ("cut"); q.reso = p ("res"); q.drive = p ("drive");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.pultsari = p.b ("pultsari"); q.promille = p ("promille");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.playing ? h.ppq : -1.0); }
    syn::Pulsari k;
};

inline SynthDef pulsariDef()
{
    SynthDef d;
    d.name = "Pulsari";
    d.desc = "Pulsarisynteesi (Curtis Roads): pulssijono, jonka tahti liukuu rytmistä säveleen. Pudotus vie potkurummusta bassoon, "
             "maski pudottaa pulsseja pois kuviona tai sattumalta. Pultsari-nappi: pulsari, joka on ollut liian pitkään baarissa.";
    Section mask { "Maski", {} };
    for (int i = 0; i < 8; ++i)
    {
        PSpec s = pt (("m" + std::to_string (i)).c_str(), std::to_string (i + 1).c_str(), true, "Pulssi soi tällä askeleella");
        mask.params.push_back (s);
    }
    mask.params.push_back (pi ("mlen", "Pituus", 1, 8, 8, "Maskin pituus askelina"));
    mask.params.push_back (pf ("chance", "Todennäköisyys", 0, 1, 1, "%", "Pulssin soimisen todennäköisyys"));
    d.sections = {
        { "Pulsari", {
            pc ("pmode", "Tila", "Sävel|Rytmi", 0, "Sävel = pulssitahti = soitettu sävel (formantti muotoilee). Rytmi = tahti Tiheydestä, sävel = formantti"),
            pf ("rate", "Tiheys", 0.25f, 40, 4, "/s", "Rytmitilan pulssia sekunnissa", 4),
            pc ("sync", "Tahdistus", "Ei|1/32|1/16|1/8|1/4|1/8T|1/16T", 0, "Rytmitila isännän tahtiin"),
            pf ("formant", "Formantti", 1, 16, 3, "x", "Pulsaretin taajuus suhteessa tahtiin", 4),
            pf ("fsweep", "F-liuku", -3, 3, 0, "okt", "Formantin liuku nuotin aikana"),
            pc ("wave", "Pulsaretti", "Sini|Saha|Kantti|Kohina|Sini³", 0, "Pulsaretin aaltomuoto"),
            pc ("win", "Ikkuna", "Suora|Gauss|Lasku|Nousu", 1, "Pulsaretin verho"),
            pf ("duty", "Osuus", 0.02f, 1, 0.5f, "%", "Pulsaretin pituus jaksosta (loput hiljaa)"),
        } },
        { "Pultsari", {
            pt ("pultsari", "Pultsari", false, "Pulsari, joka on ollut liian pitkään baarissa: hoipertelee, sammaltaa, kompastuu ja hikkailee"),
            pf ("promille", "Promillet", 0, 1, 0.5f, "%", "Kuinka pahasti: vähän = elävä ja huojuva, paljon = mikään ei ole enää tahdissa"),
        } },
        { "Pudotus", {
            pf ("drop", "Pudotus", 0, 6, 0, "okt", "Alun tahti ja formantti oktaaveina ylempää (potku)"),
            pf ("droptime", "Aika", 0.005f, 1, 0.06f, "s", "Pudotuksen nopeus", 0.08f),
        } },
        mask,
        { "Suodin", {
            pf ("cut", "Cutoff", 40, 18000, 18000, "Hz", "Alipäästö", 2000),
            pf ("res", "Reso", 0, 1, 0.1f, "%", "Resonanssi"),
            pf ("drive", "Särö", 0, 1, 0, "%", "Saturaatio"),
        } },
        ampSection (0.001f, 0.4f, 0.8f, 0.2f),
        masterSection (-6.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Pulsaribasso", PV { { "formant", 2.5f }, { "win", 2 }, { "duty", 0.7f }, { "cut", 3000 }, { "drive", 0.3f }, { "mono", 1 } } },
        { "Potku", PV { { "pmode", 0 }, { "formant", 1.0f }, { "wave", 0 }, { "win", 0 }, { "duty", 1.0f }, { "drop", 4.5f }, { "droptime", 0.035f },
                         { "sus", 0 }, { "dec", 0.35f }, { "rel", 0.2f } } },
        { "Kosminen tikitys", PV { { "pmode", 1 }, { "rate", 6 }, { "formant", 3 }, { "win", 2 }, { "duty", 0.3f }, { "chance", 0.7f }, { "att", 0.1f },
                                    { "rel", 1.0f } } },
        { "Rytmistä säveleen", PV { { "pmode", 1 }, { "rate", 2 }, { "fsweep", 0 }, { "drop", -0.0f }, { "formant", 6 }, { "win", 1 }, { "duty", 0.4f } } },
        { "Formanttikuoro", PV { { "formant", 5.5f }, { "fsweep", 1.5f }, { "win", 1 }, { "duty", 0.35f }, { "att", 0.3f }, { "rel", 1.5f } } },
        { "Maskattu goa", PV { { "pmode", 1 }, { "sync", 2 }, { "formant", 3 }, { "win", 2 }, { "duty", 0.5f }, { "m2", 0 }, { "m5", 0 }, { "m7", 0 },
                                { "cut", 2500 }, { "res", 0.5f }, { "drive", 0.4f } } },
        { "Kohinapulsari", PV { { "wave", 3 }, { "formant", 8 }, { "win", 2 }, { "duty", 0.25f }, { "pmode", 1 }, { "rate", 12 }, { "chance", 0.5f } } },
        { "Pultsari", PV { { "pultsari", 1 }, { "promille", 0.55f }, { "formant", 2.5f }, { "win", 2 }, { "duty", 0.7f }, { "cut", 3000 },
                           { "drive", 0.35f }, { "mono", 1 }, { "glide", 0.08f } } },
        { "Kotimatka", PV { { "pultsari", 1 }, { "promille", 0.8f }, { "pmode", 1 }, { "sync", 2 }, { "formant", 3 }, { "win", 2 }, { "duty", 0.5f },
                             { "cut", 2500 }, { "res", 0.4f } } },
        { "Pudottava lead", PV { { "formant", 4 }, { "drop", 1.0f }, { "droptime", 0.15f }, { "win", 1 }, { "duty", 0.6f }, { "glide", 0.06f }, { "mono", 1 } } },
    };
    d.make = [] { return std::make_unique<PulsariEngine>(); };
    return d;
}
} // namespace synp
