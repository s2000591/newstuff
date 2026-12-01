#pragma once
// Usva: atmosfäärisen black metalin tremolokitaraseinä koskettimilta.
#include "../Synth/SynthCore.h"
#include "syntikat/Usva.h"

namespace synp
{
class UsvaEngine : public Engine
{
public:
    void prepare (double fs) override { k.prepare (fs); }
    void reset() override { k.reset(); }
    void apply (const Params& p) override
    {
        syn::Usva::P q;
        q.tremHz = p ("trem");
        static const double sync[] = { 0, 0.125, 1.0 / 6.0, 0.0625, 1.0 / 12.0, 0.25 };
        q.syncBeats = sync[std::clamp (p.i ("sync"), 0, 5)];
        q.human = p ("human"); q.pick = p ("pick"); q.palm = p ("palm"); q.power = p.i ("power"); q.detuneCents = p ("double");
        q.sustain = p ("sustain"); q.bright = p ("bright");
        q.gain = p ("gain"); q.tone = p ("tone"); q.bass = p ("bass"); q.mid = p ("mid"); q.treble = p ("treble");
        q.room = p ("room"); q.size = p ("size"); q.decay = p ("decay"); q.cellar = p ("cellar");
        q.attack = p ("att"); q.release = p ("rel");
        q.mono = p.b ("mono"); q.glide = p ("glide"); q.bendRange = p ("bend"); q.volDb = p ("vol");
        k.set (q);
    }
    void noteOn (int n, float v) override { k.noteOn (n, v); }
    void noteOff (int n) override { k.noteOff (n); }
    void allOff() override { k.allOff(); }
    void pitchBend (double v) override { k.pitchBend (v); }
    void render (float* L, float* R, int n, const Host& h) override { k.render (L, R, n, h.bpm, h.playing ? h.ppq : -1.0); }
    syn::Usva k;
};

inline SynthDef usvaDef()
{
    SynthDef d;
    d.name = "Usva";
    d.desc = "Atmosfäärisen black metalin tremolokitaraseinä koskettimilta: tuplatut kielet tremolona, HM-2-särö, "
             "vahvistin ja kaappi, etäinen kylmä tila. Kellari vie siististä kellarinauhoitukseen.";
    d.sections = {
        { "Soitto", {
            pf ("trem", "Tremolo", 4, 30, 14, "Hz", "Näppäyksiä sekunnissa (kun tahdistus on pois)", 12),
            pc ("sync", "Tahdistus", "Ei|1/32|1/16T|1/64|1/32T|1/16", 0, "Näppäys joka jaolla isännän tahtiin"),
            pf ("human", "Inhimillisyys", 0, 1, 0.3f, "%", "Ajoituksen ja voiman vaihtelu, tuplauksen eriaikaisuus"),
            pf ("pick", "Plektra", 0, 1, 0.5f, "%", "Iskun kirkkaus"),
            pf ("palm", "Vaimennus", 0, 1, 0, "%", "Kämmenvaimennus: lyhyempi ja tummempi"),
            pc ("power", "Sointu", "Yksi kieli|+ kvintti|+ kvintti + oktaavi", 1, "Lisää jokaiseen koskettimeen voimasoinnun"),
            pf ("double", "Tuplaus", 0, 30, 8, "c", "Vasemman ja oikean oton viritysero (senttiä)"),
        } },
        { "Kieli", {
            pf ("sustain", "Soiminen", 0.2f, 8, 2, "s", "Kielen soimisaika", 2),
            pf ("bright", "Kirkkaus", 0, 1, 0.55f, "%", "Kielen kirkkaus"),
        } },
        { "Särö ja vahvistin", {
            pf ("gain", "Särö", 0, 1, 0.7f, "%", "HM-2-henkinen särö"),
            pf ("tone", "Sävy", 0, 1, 0.5f, "%", "Särön sävy (basso ja yläkeski yhtä aikaa)"),
            pf ("bass", "Basso", -12, 12, 2, "dB", "Vahvistimen basso"),
            pf ("mid", "Keski", -12, 12, -4, "dB", "Keskialue (miinus = kuopattu)"),
            pf ("treble", "Diskantti", -12, 12, 1, "dB", "Vahvistimen diskantti"),
        } },
        { "Tila", {
            pf ("room", "Tila", 0, 1, 0.35f, "%", "Etäisen kylmän tilan määrä"),
            pf ("size", "Koko", 0, 1, 0.8f, "%", "Tilan koko"),
            pf ("decay", "Häntä", 0.5f, 15, 4.5f, "s", "Tilan jälkikaiku", 4),
            pf ("cellar", "Kellari", 0, 1, 0.2f, "%", "0 = siisti tuotanto, 1 = kellarinauhoitus (kaista, kohina, huojunta, puristus)"),
        } },
        { "Verho", {
            pf ("att", "Attack", 0.001f, 4, 0.02f, "s", "Seinän nousu", 0.3f),
            pf ("rel", "Release", 0.01f, 6, 0.4f, "s", "Häipyminen päästön jälkeen", 0.6f),
        } },
        masterSection (-8.0f),
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Kylmä seinä", PV {} },
        { "Kellarin demo", PV { { "cellar", 0.85f }, { "gain", 0.85f }, { "room", 0.25f }, { "mid", -2 }, { "treble", 3 }, { "human", 0.5f } } },
        { "Usva järvellä", PV { { "trem", 10 }, { "gain", 0.45f }, { "room", 0.7f }, { "decay", 9 }, { "size", 1.0f }, { "att", 1.2f }, { "rel", 3.0f },
                                 { "power", 2 }, { "bright", 0.4f }, { "cellar", 0.1f } } },
        { "Talvimetsä", PV { { "trem", 18 }, { "gain", 0.9f }, { "mid", -7 }, { "bass", 4 }, { "room", 0.45f }, { "double", 14 }, { "power", 0 } } },
        { "Puhdas tremolo", PV { { "gain", 0.0f }, { "tone", 0.6f }, { "mid", 0 }, { "bass", 0 }, { "room", 0.4f }, { "power", 0 }, { "bright", 0.7f },
                                  { "sustain", 3 } } },
        { "Hiillos", PV { { "trem", 8 }, { "gain", 0.6f }, { "cellar", 0.5f }, { "room", 0.55f }, { "att", 0.6f }, { "bright", 0.35f }, { "decay", 7 } } },
        { "Vaimennettu ryske", PV { { "palm", 0.75f }, { "trem", 16 }, { "gain", 0.95f }, { "room", 0.15f }, { "power", 1 }, { "rel", 0.1f } } },
        { "Synkka tahti 1/32", PV { { "sync", 1 }, { "gain", 0.8f }, { "room", 0.4f } } },
    };
    d.make = [] { return std::make_unique<UsvaEngine>(); };
    return d;
}
} // namespace synp
