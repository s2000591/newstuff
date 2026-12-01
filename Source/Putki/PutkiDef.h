#pragma once
// Putki: aaltojohdepuhaltimet (huilu, ruoko, didgeridoo).
#include "../Synth/SynthCore.h"
#include "syntikat/Putki.h"

namespace synp
{
class PutkiEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Putki::P q;
        q.mode = p.i ("mode"); q.pressure = p ("press"); q.noise = p ("noise"); q.overblow = p ("over");
        q.vibRate = p ("vrate"); q.vibDepth = p ("vdepth"); q.reed = p ("reed"); q.vowel = p ("vowel"); q.wow = p ("wow"); q.wowRate = p ("wrate");
        q.tone = p ("tone"); q.octave = p.i ("oct");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void modWheel (double v) override { k.modWheel (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    syn::Putki k;
};

inline SynthDef putkiDef()
{
    SynthDef d;
    d.name = "Putki";
    d.desc = "Aaltojohdepuhaltimet: huilu, ruoko (klarinetti/saksofoni) ja didgeridoo. Ylipuhallus (ja modulaatiopyörä) vie "
             "ylempiin rekistereihin ja lopulta kirkumaan.";
    d.sections = {
        { "Puhallin", {
            pc ("mode", "Soitin", "Huilu|Ruoko|Didgeridoo", 0, "Huilu = ilmasuihku, Ruoko = klarinetti/saksofoni, Didgeridoo = huulet pitkässä putkessa"),
            pf ("press", "Puhallus", 0, 1.5f, 0.8f, "%", "Puhalluksen voima"),
            pf ("over", "Ylipuhallus", 0, 1, 0, "%", "Huilu: suihku lyhenee -> ylemmät rekisterit. Ruoko: kiljunta"),
            pf ("noise", "Hengitys", 0, 1, 0.15f, "%", "Hengityskohina"),
            pf ("reed", "Ruoko/huulet", 0, 1, 0.5f, "%", "Ruokon jäykkyys tai huulten jännitys"),
            pf ("tone", "Sävy", 0, 1, 0.7f, "%", "Putken pään heijastuksen kirkkaus"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Elävyys", {
            pf ("vrate", "Vibrato", 0.5f, 9, 5, "Hz", "Vibraton nopeus"),
            pf ("vdepth", "Syvyys", 0, 1, 0.1f, "%", "Vibraton syvyys (vire ja puhallus)"),
            pf ("vowel", "Vokaali", 0, 1, 0.3f, "%", "Didgeridoo: suun muoto (u → a → i)"),
            pf ("wow", "Wow", 0, 1, 0, "%", "Didgeridoo: suun liike"),
            pf ("wrate", "Wow-tahti", 0.2f, 12, 2, "Hz", "Suun liikkeen nopeus"),
        } },
        ampSection (0.05f, 0.2f, 0.9f, 0.15f),
        masterSection (-6.0f, true),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Huilu", PV {} },
        { "Ylipuhallettu huilu", PV { { "over", 0.6f }, { "press", 1.0f }, { "noise", 0.25f } } },
        { "Klarinetti", PV { { "mode", 1 }, { "press", 0.5f }, { "noise", 0.05f }, { "reed", 0.5f }, { "tone", 0.6f }, { "vdepth", 0.05f } } },
        { "Feedback-saksofoni", PV { { "mode", 1 }, { "press", 1.1f }, { "over", 0.7f }, { "noise", 0.2f }, { "reed", 0.2f }, { "tone", 0.9f }, { "glide", 0.05f } } },
        { "Didgeridoo", PV { { "mode", 2 }, { "press", 0.9f }, { "oct", -1 }, { "vowel", 0.2f }, { "wow", 0.6f }, { "wrate", 1.5f }, { "reed", 0.5f },
                              { "att", 0.15f }, { "rel", 0.4f } } },
        { "Kurkkulaulu-didge", PV { { "mode", 2 }, { "press", 1.0f }, { "oct", -1 }, { "vowel", 0.7f }, { "wow", 0.9f }, { "wrate", 4 }, { "reed", 0.5f } } },
        { "Hengittävä pad", PV { { "mono", 0 }, { "press", 0.6f }, { "noise", 0.4f }, { "att", 0.6f }, { "rel", 1.2f }, { "vdepth", 0.2f } } },
    };
    d.make = [] { return std::make_unique<PutkiEngine>(); };
    return d;
}
} // namespace synp
