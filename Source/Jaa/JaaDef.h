#pragma once
// Jää: dispersiivinen jääpingi ja laser-zap samasta mallista.
#include "../Synth/SynthCore.h"
#include "syntikat/Jaa.h"

namespace synp
{
class JaaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Jaa::P q;
        q.disp = p ("disp"); q.stages = p.i ("stages"); q.stretch = p.i ("stretch"); q.up = p.i ("dir") == 1;
        q.crack = p ("crack"); q.ring = p ("ring"); q.bright = p ("bright"); q.repeat = p ("repeat"); q.chirpMix = p ("chirp");
        q.octave = p.i ("oct"); q.width = p ("width");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    syn::Jaa k;
};

inline SynthDef jaaDef()
{
    SynthDef d;
    d.name = "Jää";
    d.desc = "Järven jään laulu: jäässä korkeat taajuudet kulkevat nopeammin, joten napsahdus saapuu laskevana vihellyksenä. "
             "Sama ilmiö on laser-zap. Pitkä soitto = jääpingi, toisto = goa-zapit.";
    d.sections = {
        { "Jää", {
            pf ("disp", "Dispersio", 0, 0.99f, 0.85f, "%", "Vihellyksen voimakkuus ja pituus"),
            pi ("stages", "Vaiheet", 1, 64, 32, "Allpass-vaiheita: enemmän = pidempi vihellys"),
            pi ("stretch", "Venytys", 1, 8, 1, "Vaiheiden venytys: 1 = yksi vihellys, isompi = monta rinnakkaista (jousimainen boing)"),
            pc ("dir", "Suunta", "Laskeva|Nouseva", 0, "Laskeva = luonnollinen jää, nouseva = käänteinen"),
            pf ("crack", "Halkeama", 0, 1, 0.2f, "%", "0 = puhdas napsahdus, 1 = pitkä rätisevä halkeama"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Soitto", {
            pf ("ring", "Soitto", 0, 0.999f, 0.85f, "%", "Viritetyn silmukan takaisinkytkentä"),
            pf ("bright", "Kirkkaus", 0, 1, 0.6f, "%", "Silmukan vaimennus"),
            pf ("chirp", "Vihellys", 0, 1, 0.4f, "%", "Suoran vihellyksen osuus (loput = viritetty soitto)"),
            pf ("repeat", "Toisto", 0, 40, 0, "Hz", "Uusi napsahdus toistuvasti nuotin aikana (zapit)", 8),
            pf ("width", "Leveys", 0, 1, 0.5f, "%", "Äänten satunnainen panorointi"),
        } },
        ampSection (0.001f, 1.2f, 0.0f, 1.0f),
        masterSection (-6.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Jääpingi", PV {} },
        { "Järven laulu", PV { { "disp", 0.95f }, { "stages", 48 }, { "stretch", 1 }, { "crack", 0.5f }, { "ring", 0.95f }, { "chirp", 0.6f },
                                { "oct", 1 }, { "dec", 4 }, { "rel", 3 } } },
        { "Goa-zap", PV { { "disp", 0.96f }, { "stages", 48 }, { "stretch", 1 }, { "ring", 0.3f }, { "chirp", 0.9f }, { "repeat", 8 },
                           { "sus", 0.8f }, { "rel", 0.3f } } },
        { "Laser-piu", PV { { "disp", 0.985f }, { "stages", 64 }, { "stretch", 1 }, { "ring", 0.0f }, { "chirp", 1.0f }, { "crack", 0 },
                             { "dec", 0.6f }, { "oct", 1 } } },
        { "Jääkello", PV { { "disp", 0.5f }, { "stages", 12 }, { "stretch", 2 }, { "ring", 0.99f }, { "bright", 0.8f }, { "chirp", 0.1f },
                            { "dec", 5 }, { "rel", 4 } } },
        { "Nouseva kipinä", PV { { "dir", 1 }, { "disp", 0.93f }, { "stages", 40 }, { "repeat", 3 }, { "chirp", 0.8f }, { "ring", 0.6f }, { "sus", 0.5f } } },
        { "Jousibasso", PV { { "disp", 0.7f }, { "stages", 16 }, { "stretch", 3 }, { "ring", 0.97f }, { "bright", 0.35f }, { "chirp", 0.2f },
                              { "oct", -1 }, { "sus", 0.6f }, { "mono", 1 } } },
    };
    d.make = [] { return std::make_unique<JaaEngine>(); };
    return d;
}
} // namespace synp
