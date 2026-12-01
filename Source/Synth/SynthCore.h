#pragma once
// Syntikkarunko (ei JUCEa): syntikka kuvataan osioina (Section) ja PSpec-parametreina. Plugin rakentaa
// parametrit, käyttöliittymän ja presetit automaattisesti. Parametri-id:t ovat pysyviä: uudet aina loppuun.
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../Fx/AlgoCore.h"

namespace synp
{
using fxp::PSpec; using fxp::PType; using fxp::PStyle;
using fxp::pf; using fxp::pi; using fxp::pc; using fxp::pt; using fxp::pa; using fxp::styled;

struct Section { std::string name; std::vector<PSpec> params; };
struct Preset { std::string name; std::vector<std::pair<std::string, float>> v; std::string text; };

// parametrit nimellä (apply-kutsuissa, ei äänisäikeen sisäsilmukassa)
struct Params
{
    const std::vector<float>* v = nullptr;
    const std::unordered_map<std::string, int>* m = nullptr;
    float operator() (const char* id) const
    {
        auto it = m->find (id);
        return it == m->end() ? 0.0f : (*v)[(size_t) it->second];
    }
    int i (const char* id) const { return (int) std::lround ((*this) (id)); }
    bool b (const char* id) const { return (*this) (id) > 0.5f; }
};

struct Host
{
    double bpm = 120.0;
    double ppq = -1.0;      // < 0 = ei soi
    bool playing = false;
};

class Engine
{
public:
    virtual ~Engine() = default;
    virtual void prepare (double fs) = 0;
    virtual void reset() = 0;
    virtual void apply (const Params& p) = 0;
    virtual void noteOn (int note, float vel) = 0;
    virtual void noteOff (int note) = 0;
    virtual void allOff() = 0;
    virtual void pitchBend (double semis) { (void) semis; }
    virtual void modWheel (double v01) { (void) v01; }
    // kirjoittaa n stereonäytettä (ei lisää)
    virtual void render (float* L, float* R, int n, const Host& h) = 0;
    // pysyvä tila (esim. Ruosteen kuluminen): avain → arvo
    virtual std::vector<std::pair<std::string, float>> saveState() const { return {}; }
    virtual void loadState (const std::vector<std::pair<std::string, float>>&) {}
    virtual bool visual (std::vector<float>&) const { return false; }
    // tekstikenttä (Morse, Puhuja): kutsutaan blokin alussa, kun teksti on muuttunut
    virtual void setText (const std::string&) {}
    // audiotulo (Sanelukone): kutsutaan ennen renderiä samalla blokilla
    virtual void input (const float*, const float*, int) {}
};

struct SynthDef
{
    std::string name, desc;
    std::vector<Section> sections;
    std::vector<Preset> presets;
    int visual = 0;
    bool audioInput = false;
    bool text = false;              // käyttöliittymässä tekstikenttä
    std::string textDefault, textTip;
    std::function<std::unique_ptr<Engine>()> make;

    std::vector<const PSpec*> flat() const
    {
        std::vector<const PSpec*> f;
        for (auto& s : sections) for (auto& p : s.params) f.push_back (&p);
        return f;
    }
    std::unordered_map<std::string, int> index() const
    {
        std::unordered_map<std::string, int> m;
        int i = 0;
        for (auto& s : sections) for (auto& p : s.params) m[p.id] = i++;
        return m;
    }
    std::vector<float> defaults() const
    {
        std::vector<float> v;
        for (auto& s : sections) for (auto& p : s.params) v.push_back (p.def);
        return v;
    }
    // presetin arvot (määrittelemättömät = oletus)
    std::vector<float> presetValues (int i) const
    {
        auto v = defaults();
        if (i < 0 || i >= (int) presets.size()) return v;
        const auto m = index();
        for (auto& kv : presets[(size_t) i].v)
        {
            auto it = m.find (kv.first);
            if (it != m.end()) v[(size_t) it->second] = kv.second;
        }
        return v;
    }
};

// yhteiset osiot: Ääni (ADSR + taso + mono + liuku) — useimmat syntikat käyttävät
inline Section ampSection (float a = 0.005f, float d = 0.3f, float s = 0.8f, float r = 0.3f)
{
    return { "Verho", {
        pf ("att", "Attack", 0.0005f, 10, a, "s", "Voimakkuuden nousuaika", 0.2f),
        pf ("dec", "Decay", 0.005f, 10, d, "s", "Laskuaika sustainiin", 0.5f),
        pf ("sus", "Sustain", 0, 1, s, "%", "Pitotaso"),
        pf ("rel", "Release", 0.005f, 15, r, "s", "Häipymisaika päästön jälkeen", 0.5f),
    } };
}
inline Section masterSection (float vol = -6.0f, bool monoDef = false)
{
    return { "Yleiset", {
        pf ("vol", "Voimakkuus", -40, 6, vol, "dB", "Lähtötaso"),
        pt ("mono", "Mono", monoDef, "Yksi ääni kerrallaan, legato liukuu"),
        pf ("glide", "Liuku", 0, 2, 0.0f, "s", "Liukuaika (mono)", 0.2f),
        pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
    } };
}
} // namespace synp
