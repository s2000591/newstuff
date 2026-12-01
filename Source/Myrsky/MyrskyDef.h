#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Myrsky.h"

namespace synp
{
class MyrskyEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Myrsky::P q;
        q.morph = p ("morph"); q.wind = p ("wind"); q.whistle = p ("whistle"); q.gust = p ("gust"); q.gustRate = p ("grate");
        q.rain = p ("rain"); q.drops = p ("drops"); q.dropOct = p.i ("doct");
        static const double sync[] = { 0, 0.125, 0.25, 0.5, 1.0 / 6.0, 1.0 / 3.0 };
        q.syncBeats = sync[std::clamp (p.i ("sync"), 0, 5)];
        q.thunder = p ("thunder"); q.rumbleSec = p ("rumble"); q.bass = p ("bass");
        q.width = p ("width"); q.a = p ("att"); q.r = p ("rel"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.playing ? h.ppq : -1.0); }
    syn::Myrsky k;
};

inline SynthDef myrskyDef()
{
    SynthDef d;
    d.name = "Myrsky";
    d.desc = "Tuuli, sade ja ukkonen, jotka morphaavat soitettavaksi: tuuli viheltää sävelen, sadepisarat järjestyvät "
             "pidettyjen sävelten arpeggioksi ja ukkonen on basso. Sää ↔ Soitin -nuppi päättää, kumpi voittaa.";
    d.sections = {
        { "Sää ↔ Soitin", {
            pf ("morph", "Soitin", 0, 1, 0.6f, "%", "0 = luonnollinen myrsky, 1 = viritetty soitin"),
            pf ("width", "Leveys", 0, 1, 0.8f, "%", "Stereoleveys"),
        } },
        { "Tuuli", {
            pf ("wind", "Tuuli", 0, 1, 0.7f, "%", "Tuulen määrä"),
            pf ("whistle", "Vihellys", 0, 1, 0.6f, "%", "Kuinka kapeasti tuuli viheltää"),
            pf ("gust", "Puuskat", 0, 1, 0.5f, "%", "Puuskien voimakkuus"),
            pf ("grate", "Puuskatahti", 0.05f, 3, 0.3f, "Hz", "Puuskien nopeus", 0.4f),
        } },
        { "Sade", {
            pf ("rain", "Sade", 0, 1, 0.5f, "%", "Sateen määrä"),
            pf ("drops", "Pisaroita", 1, 80, 12, "/s", "Satunnaisten pisaroiden tiheys", 15),
            pi ("doct", "Oktaavi", 0, 4, 2, "Arpeggiopisaroiden oktaavi sävelistä"),
            pc ("sync", "Arpeggio", "Vapaa|1/32|1/16|1/8|1/16T|1/8T", 2, "Pisaroiden tahti (soitin-päässä)"),
        } },
        { "Ukkonen", {
            pf ("thunder", "Ukkonen", 0, 1, 0.5f, "%", "Jyrähdys uudesta alimmasta sävelestä"),
            pf ("rumble", "Jyrinä", 0.5f, 15, 4, "s", "Jyrinän pituus", 4),
            pf ("bass", "Basso", 0, 1, 0.5f, "%", "Basso alimmassa sävelessä (soitin-päässä)"),
        } },
        { "Verho", {
            pf ("att", "Nousu", 0.01f, 5, 0.4f, "s", "Tuulen nousu", 0.5f),
            pf ("rel", "Lasku", 0.05f, 10, 1.5f, "s", "Tuulen lasku", 1.5f),
            pf ("vol", "Voimakkuus", -40, 6, -8, "dB", "Lähtötaso"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Soittava myrsky", PV {} },
        { "Pelkkä sää", PV { { "morph", 0 }, { "rain", 0.8f }, { "drops", 40 } } },
        { "Viheltävä tuuli", PV { { "morph", 1 }, { "whistle", 0.9f }, { "rain", 0 }, { "thunder", 0 }, { "bass", 0 } } },
        { "Sadearpeggio", PV { { "morph", 0.9f }, { "wind", 0.2f }, { "rain", 1.0f }, { "sync", 2 }, { "thunder", 0.2f } } },
        { "Ukkosbasso", PV { { "morph", 0.8f }, { "wind", 0.3f }, { "rain", 0.2f }, { "thunder", 0.9f }, { "bass", 0.9f }, { "rumble", 8 } } },
        { "Talvimyrsky", PV { { "morph", 0.3f }, { "wind", 1.0f }, { "whistle", 0.4f }, { "gust", 0.9f }, { "grate", 0.6f }, { "rain", 0 } } },
    };
    d.make = [] { return std::make_unique<MyrskyEngine>(); };
    return d;
}
} // namespace synp
