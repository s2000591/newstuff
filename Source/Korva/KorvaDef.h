#pragma once
#include "../Synth/SynthCore.h"
#include "syntikat/Korva.h"

namespace synp
{
class KorvaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Korva::P q;
        q.mode = p.i ("mode"); q.carrier = p ("carrier"); q.spread = p ("spread"); q.help = p ("help");
        q.beat = p ("beat"); q.beatTrack = p.b ("track"); q.shepCentre = p ("scentre"); q.shepWidth = p ("swidth"); q.shepGlide = p ("sglide");
        q.a = p ("att"); q.d = p ("dec"); q.s = p ("sus"); q.r = p ("rel"); q.bendRange = p ("bend"); q.volDb = p ("vol"); q.octave = p.i ("oct");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.ppq); }
    syn::Korva k;
};

inline SynthDef korvaDef()
{
    SynthDef d;
    d.name = "Korva";
    d.desc = "Ääni, joka syntyy vasta korvassa. Erotussävel: kaksi korkeaa siniä, melodia kuuluu niiden erotuksena. "
             "Huojunta: binauraalinen (kuulokkeet). Shepard: sävel, joka nousee loputtomasti. Voimakkuus kohtuullinen!";
    d.sections = {
        { "Ilmiö", {
            pc ("mode", "Tila", "Erotussävel|Huojunta|Shepard", 0, "Mikä korvan ilmiö"),
            pi ("oct", "Oktaavi", -3, 3, 0, "Oktaavisiirto"),
        } },
        { "Erotussävel", {
            pf ("carrier", "Kantoaalto", 800, 9000, 3000, "Hz", "Ensimmäisen korkean sinin taajuus", 3000),
            pf ("spread", "Hajonta", 0, 800, 0, "Hz", "Äänten kantoaaltojen satunnainen ero"),
            pf ("help", "Apu", 0, 1, 0, "%", "Heikko todellinen erotussävel (kun ilmiö kuuluu huonosti)"),
        } },
        { "Huojunta", {
            pf ("beat", "Huojunta", 0.2f, 40, 6, "Hz", "Vasemman ja oikean taajuusero", 6),
            pt ("track", "Seuraa säveltä", false, "Huojunta = prosenttia sävelestä"),
        } },
        { "Shepard", {
            pf ("scentre", "Keskikohta", 100, 4000, 500, "Hz", "Kellokäyrän keskikohta", 500),
            pf ("swidth", "Leveys", 0.5f, 3, 1.5f, "okt", "Kellon leveys"),
            pf ("sglide", "Liuku", -1, 1, 0, "okt", "Loputon liuku (oktaavia sekunnissa)"),
        } },
        ampSection (0.05f, 0.3f, 0.9f, 0.5f),
        { "Yleiset", { pf ("vol", "Voimakkuus", -40, 6, -12, "dB", "Lähtötaso"), pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue") } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Erotusmelodia", PV {} },
        { "Erotus apu kaiuttimille", PV { { "help", 0.5f } } },
        { "Korkea pilli", PV { { "carrier", 6000 }, { "spread", 200 } } },
        { "Binauraalinen alfa", PV { { "mode", 1 }, { "beat", 10 }, { "att", 2 }, { "rel", 3 } } },
        { "Huojuva sointu", PV { { "mode", 1 }, { "beat", 1.5f }, { "track", 1 } } },
        { "Shepard nousee", PV { { "mode", 2 }, { "sglide", 0.08f }, { "att", 1 }, { "rel", 2 } } },
        { "Shepard laskee", PV { { "mode", 2 }, { "sglide", -0.05f }, { "scentre", 300 }, { "att", 1 }, { "rel", 2 } } },
        { "Shepard-sointu", PV { { "mode", 2 }, { "sglide", 0 }, { "swidth", 1.0f } } },
    };
    d.make = [] { return std::make_unique<KorvaEngine>(); };
    return d;
}
} // namespace synp
