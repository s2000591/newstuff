#pragma once
// Outo-pluginin algoritmit. Järjestys ja id:t ovat pysyviä: uudet aina loppuun.
#include "../Fx/LambdaAlgo.h"
#include "Spectral.h"
#include "Oudot.h"
#include "Modulators.h"
#include "KhFilters.h"

namespace fxp
{
// ---------------------------------------------------------------------------------------------------
struct HajoavaW
{
    kfx::HajoavaSilmukka h;
    float lastCap = -1, lastRest = -1;
    void prepare (double fs) { h.prepare (fs, 32.0); }
    void reset() {}
    void process (float& l, float& r) { h.process (l, r); }
};

struct ElamaW
{
    kfx::Elama e;
    void prepare (double fs) { e.prepare (fs); }
    void reset() { e.reset(); }
    int latency() const { return e.latency(); }
    void process (float& l, float& r) { e.process (l, r); }
};

// sisäinen kantoaalto vokooderille: sahasointu MIDI-sävelistä tai sävelmaskista
class Kantoaalto
{
public:
    void prepare (double sampleRate) { fs = sampleRate; for (auto& p : ph) p = 0; rng.seedWith (3); }
    void setNotes (uint16_t mask, int octave) { maskNotes = mask; oct = octave; }
    void noteOn (int n) { if (held.size() < 16) held.push_back (n); }
    void noteOff (int n) { held.erase (std::remove (held.begin(), held.end(), n), held.end()); }
    void setNoise (double nz) { noise = nz; }
    void tick (float& l, float& r)
    {
        int notes[16]; int k = 0;
        if (! held.empty()) for (int n : held) { if (k < 16) notes[k++] = n; }
        else for (int i = 0; i < 12; ++i) if ((maskNotes >> i) & 1) notes[k++] = 12 * (oct + 1) + i;
        double sl = 0, sr = 0;
        for (int j = 0; j < k && j < 8; ++j)
        {
            const double f = 440.0 * std::pow (2.0, (notes[j] - 69) / 12.0);
            for (int d = 0; d < 3; ++d)
            {
                const double det = d == 0 ? 1.0 : d == 1 ? 1.006 : 0.994;
                double& p = ph[(size_t) (j * 3 + d)];
                const double dt = f * det / fs;
                p += dt; if (p >= 1.0) p -= 1.0;
                double s = 2 * p - 1;
                if (p < dt) { const double t = p / dt; s -= t + t - t * t - 1.0; }
                else if (p > 1.0 - dt) { const double t = (p - 1.0) / dt; s -= t * t + t + t + 1.0; }
                if (d == 0) { sl += 0.5 * s; sr += 0.5 * s; }
                else if (d == 1) sl += s;
                else sr += s;
            }
        }
        const double nz = noise * rng.bi();
        const double g = k > 0 ? 0.35 / std::sqrt ((double) std::min (k, 8)) : 0.0;
        l = (float) (g * sl * (1.0 - noise) + 0.3 * nz);
        r = (float) (g * sr * (1.0 - noise) + 0.3 * nz);
    }

private:
    double fs = 48000, noise = 0;
    std::array<double, 24> ph {};
    uint16_t maskNotes = 0x091;
    int oct = 3;
    std::vector<int> held;
    kfx::rv::Rng rng;
};

struct VokooderiW
{
    kfx::Spektrimorph m;
    Kantoaalto car;
    int src = 1;
    void prepare (double fs) { m.prepare (fs); car.prepare (fs); }
    void reset() { m.reset(); }
    int latency() const { return m.latency(); }
    void noteOn (int n) { car.noteOn (n); }
    void noteOff (int n) { car.noteOff (n); }
    void process (float& l, float& r, const Transport& t)
    {
        float bl, br;
        car.tick (bl, br);
        if (src == 0 && t.sidechain) { bl = t.scL; br = t.scR; }
        m.process (l, r, bl, br);
    }
};

struct PakkovireW
{
    kfx::Pakkovire p;
    void prepare (double fs) { p.prepare (fs); }
    void reset() { p.reset(); }
    void noteOn (int n) { p.noteOn (n); }
    void noteOff (int n) { p.noteOff (n); }
    void process (float& l, float& r) { p.process (l, r); }
};

struct LofiSuodin
{
    kh::KatkarapuFilter kat[2];
    kh::VillapaitaFilter vil[2];
    kh::KumiankkaFilter kum[2];
    int type = 0;
    void prepare (double fs) { for (int c = 0; c < 2; ++c) { kat[c].prepare (fs); vil[c].prepare (fs); kum[c].prepare (fs); } }
    void reset() { for (int c = 0; c < 2; ++c) { kat[c].reset(); vil[c].reset(); kum[c].reset(); } }
    int latency() const { return kat[0].latencySamples(); }
    void set (int t, double fc, double res, double drive, double bits, double rate, double alias)
    {
        type = t;
        for (int c = 0; c < 2; ++c)
        {
            if (t <= 2) { kat[c].set (fc, res, drive); kat[c].setLofi (bits, rate, alias); }
            else if (t == 3) { vil[c].set (fc, res, drive); vil[c].setLofi (bits, rate, alias); }
            else { kum[c].set (fc, res, drive); kum[c].setLofi (bits, rate, alias); }
        }
    }
    void process (float& l, float& r)
    {
        float* x[2] = { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            if (type <= 2) { const auto o = kat[c].process (*x[c]); *x[c] = type == 0 ? o.lp : type == 1 ? o.bp : o.hp; }
            else if (type == 3) *x[c] = vil[c].process (*x[c]);
            else *x[c] = kum[c].process (*x[c]);
        }
    }
};

struct Logiikka
{
    kfx::Logiikkakohina a, b;
    int mode = 0;
    double amt = 0.5;
    void prepare (double fs) { a.prepare (fs); b.prepare (fs); }
    void reset() {}
    void process (float& l, float& r)
    {
        const double x = a.tick(), y = b.tick();
        const double xa = std::clamp (2.0 * x, -1.0, 1.0), ya = std::clamp (2.0 * y, -1.0, 1.0);
        switch (mode)
        {
            case 0: l = (float) ((1 - amt) * l + amt * l * xa); r = (float) ((1 - amt) * r + amt * r * ya); break;          // rengas
            case 1: l = (float) (l * (1 - amt * 0.5 * (1 - xa))); r = (float) (r * (1 - amt * 0.5 * (1 - ya))); break;   // AM
            default:
            {
                // lisää: kohina seuraa tulon verhoa
                env = std::max ((double) std::max (std::abs (l), std::abs (r)), env * 0.9997);
                l = (float) (l + amt * env * x); r = (float) (r + amt * env * y);
                break;
            }
        }
    }
    double env = 0;
};

inline bool muotoilijaVis (const kfx::Muotoilija& m, std::vector<float>& out)
{
    out.resize (101);
    for (int i = 0; i < 101; ++i) out[(size_t) i] = m.curveAt (-1.0f + 2.0f * i / 100.0f);
    return true;
}
inline bool elamaVis (const ElamaW& w, std::vector<float>& out)
{
    const int R = kfx::Elama::R, C = kfx::Elama::C;
    out.resize ((size_t) (3 + R * C));
    out[0] = (float) R; out[1] = (float) C; out[2] = (float) w.e.column();
    for (int c = 0; c < C; ++c) for (int r = 0; r < R; ++r) out[(size_t) (3 + c * R + r)] = w.e.cell (c, r) ? 1.0f : 0.0f;
    return true;
}

inline std::vector<AlgoDef> outoAlgos()
{
    std::vector<AlgoDef> v;
    // ------------------------------------------------------------------ Pakkaus
    {
        AlgoDef d; d.id = "pakkaus"; d.name = "Pakkaus";
        d.desc = "Huono MP3 efektinä: kaista katoaa, kvantisointi kurlaa, linnut sirisevät, esikaiku sumentaa iskut ja stereo romahtaa. "
                 "Bittinopeus 320 → 8 kbps.";
        d.params = {
            pf ("kbps", "Bittinopeus", 8, 320, 48, "kbps", "320 = lähes läpinäkyvä, 128 = tuttu kiilto, 32 = vedenalainen, 8 = puhelin kuussa", 64),
            pf ("birds", "Linnut", 0, 1, 0.4f, "%", "Korkeiden taajuuksien sirinä (binit vilkkuvat kehyksestä toiseen)"),
            pf ("stereo", "Joint stereo", 0, 1, 0.6f, "%", "Sivusignaali kvantisoidaan karkeammin: stereokuva kutistuu ja pyörii"),
        };
        d.make = maker<kfx::Pakkaus> ([] (kfx::Pakkaus& a, double fs) { a.prepare (fs); },
            [] (kfx::Pakkaus& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Hajoava silmukka
    {
        AlgoDef d; d.id = "hajoava"; d.name = "Hajoava silmukka";
        d.desc = "Nauhasilmukka, joka kuluu joka kierroksella: diskantti katoaa, oksidi varisee ja kohina kasvaa, kunnes jäljellä on muisto. "
                 "Kaappaa uusi silmukka painikkeella (tai automaattisesti ensimmäisestä äänestä). Tahdistettuna pituus = Jako.";
        d.timed = true;
        d.params = {
            pf ("len", "Pituus", 0.25f, 30, 4, "s", "Silmukan pituus (lukittuu kaappauksessa)", 4),
            pf ("wear", "Kuluminen", 0, 1, 0.5f, "%", "Kuinka nopeasti kaikki tapahtuu"),
            pf ("treble", "Diskantti", 0, 1, 0.5f, "%", "Kuinka paljon sävy tummuu joka kierroksella"),
            pf ("flakes", "Katkot", 0, 1, 0.4f, "%", "Oksidin variseminen: kuluneet kohdat kasvavat ja leviävät"),
            pf ("noise", "Kohina", 0, 1, 0.3f, "%", "Nauhakohinan kasvu kierroksittain"),
            pf ("thru", "Läpi", 0, 1, 0.0f, "%", "Tulo kuuluu silmukan päällä"),
            pt ("auto", "Automaattinen", true, "Kaappaa ensimmäisestä äänestä, jos silmukkaa ei vielä ole"),
            pa ("cap", "Kaappaa", "Nauhoittaa uuden silmukan tulosta"),
            pa ("rest", "Uusi nauha", "Palauttaa silmukan alkuperäiseksi (kuluminen alkaa alusta)"),
        };
        d.make = maker<HajoavaW> ([] (HajoavaW& a, double fs) { a.prepare (fs); },
            [] (HajoavaW& a, const float* p, const Ctx& c) {
                a.h.set (c.syncSeconds > 0 ? c.syncSeconds : p[0], p[1], p[2], p[3], p[4], p[5]);
                a.h.setAutoCapture (p[6] > 0.5f);
                if (a.lastCap >= 0 && p[7] != a.lastCap) a.h.capture();
                if (a.lastRest >= 0 && p[8] != a.lastRest) a.h.restore();
                a.lastCap = p[7]; a.lastRest = p[8]; },
            [] (HajoavaW&) {});
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Elämä
    {
        AlgoDef d; d.id = "elama"; d.name = "Elämä";
        d.desc = "Game of Life spektrogrammin päällä: 48 taajuuskaistaa × 16 askelta. Tulo kylvää soluja, säännöt päättävät "
                 "mitkä elävät. Elävät solut avaavat kaistansa ja laulavat sitä. Tahdistettuna askel = Jako.";
        d.timed = true; d.visual = 2;
        d.params = {
            pf ("step", "Askel", 20, 1000, 125, "ms", "Askeleen pituus", 150),
            pc ("rule", "Sääntö", "Conway|HighLife|Siemenet|Päivä ja yö|Labyrintti|Kuolematon", 0, "Conway B3/S23, HighLife B36/S23, Siemenet B2/S, Päivä ja yö B3678/S34678, Labyrintti B3/S12345, Kuolematon B3/S012345678 (B = syntyy naapurimäärällä, S = säilyy)"),
            pf ("seed", "Kylvö", 0, 1, 0.5f, "%", "Kuinka helposti tulon kaistat synnyttävät soluja"),
            pf ("sing", "Laulu", 0, 1, 0.3f, "%", "Elävät solut soivat itse (synteesi kaistan energiasta)"),
            pf ("gate", "Portti", 0, 1, 0.85f, "%", "Kuolleiden kaistojen vaimennus tulosta"),
            pf ("smooth", "Pehmeys", 0, 1, 0.4f, "%", "Kaistojen avautumisen ja sulkeutumisen pehmeys"),
            pc ("gen", "Sukupolvi", "Joka askel|Joka kierros", 0, "Kuinka usein säännöt ajetaan"),
        };
        d.make = maker<ElamaW> ([] (ElamaW& a, double fs) { a.prepare (fs); },
            [] (ElamaW& a, const float* p, const Ctx& c) {
                a.e.set (c.syncSeconds > 0 ? c.syncSeconds : p[0] * 0.001, (int) p[1], p[2], p[3], p[4], p[5], p[6] < 0.5f); },
            nullptr, elamaVis);
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Varjo
    {
        AlgoDef d; d.id = "varjo"; d.name = "Varjo";
        d.desc = "Soittaa vain sen, mitä tulossa ei ole: kohina muotoillaan tulon spektrin aukkoihin. Äänen negatiivi.";
        d.params = {
            pf ("width", "Leveys", 0.05f, 2, 0.3f, "okt", "Spektrin silotus: pieni = tarkka negatiivi, iso = karkea"),
            pf ("time", "Aika", 0.01f, 3, 0.15f, "s", "Ajallinen silotus", 0.3f),
            pf ("contrast", "Kontrasti", 0, 1, 0.5f, "%", "Kuinka jyrkästi soiva kohta hiljenee"),
            pf ("tone", "Sävy", 0, 1, 0, "%", "0 = kohina, 1 = koherentti sävyllinen täyte"),
            pf ("follow", "Seuraa", 0, 1, 1, "%", "1 = varjo hiljenee tulon mukana, 0 = soi hiljaisuudessakin"),
        };
        d.make = maker<kfx::Varjo> ([] (kfx::Varjo& a, double fs) { a.prepare (fs); },
            [] (kfx::Varjo& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kuiskaaja
    {
        AlgoDef d; d.id = "kuiskaaja"; d.name = "Kuiskaaja";
        d.desc = "Yläsävelet korvataan kohinalla, spektrin verho säilyy: mikä tahansa ääni kuiskaa. Kurkku pitää alimmat sävelet soivina.";
        d.params = {
            pf ("amt", "Määrä", 0, 1, 1, "%", "0 = alkuperäinen, 1 = pelkkä kuiskaus"),
            pf ("width", "Leveys", 0.05f, 2, 0.33f, "okt", "Verhon silotus: pieni = sävyjä jää kummittelemaan"),
            pf ("air", "Ilma", -1, 1, 0.2f, "", "Kallistus: + kirkkaampi ja hengittävämpi"),
            pf ("throat", "Kurkku", 0, 1, 0, "%", "Alimmat yläsävelet jäävät sointuviksi"),
        };
        d.make = maker<kfx::Kuiskaaja> ([] (kfx::Kuiskaaja& a, double fs) { a.prepare (fs); },
            [] (kfx::Kuiskaaja& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Modeemi
    {
        AlgoDef d; d.id = "modeemi"; d.name = "Modeemi";
        d.desc = "Ääni koodataan modeemin piipitykseksi (monitaajuus-FSK, yksi sävy per näyte) ja puretaan takaisin. "
                 "Huono linja ja kellovirhe rikkovat purun palasiksi. Linja-nupilla kuulet itse piipityksen.";
        d.params = {
            pf ("baud", "Baud", 50, 16000, 2400, "", "Symboleja sekunnissa = purun näytetaajuus", 2400),
            pi ("bits", "Bitit", 1, 5, 4, "Bittejä per symboli (2–32 sävyä)"),
            pf ("q", "Linjan laatu", 0, 1, 0.85f, "%", "1 = puhdas, alas = kohinaa, vaihehyppyjä ja häipymiä"),
            pf ("clk", "Kellovirhe", 0, 1, 0, "%", "Vastaanottimen kello ajelehtii: symbolit menevät sekaisin"),
            pf ("line", "Linja", 0, 1, 0, "%", "Kuinka paljon itse piipitystä kuuluu"),
            pf ("smooth", "Silotus", 0, 1, 0.3f, "%", "Purun alipäästö"),
        };
        d.make = maker<kfx::Modeemi> ([] (kfx::Modeemi& a, double fs) { a.prepare (fs); },
            [] (kfx::Modeemi& a, const float* p, const Ctx&) { a.set (p[0], (int) p[1], p[2], p[3], p[4], p[5]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kiertorata
    {
        AlgoDef d; d.id = "kiertorata"; d.name = "Kiertorata";
        d.desc = "Ääni kiertää kuulijaa Keplerin ellipsiradalla (kuulija polttopisteessä): nopeus tekee Dopplerin, etäisyys tason ja sävyn. "
                 "Kuulokkeilla paras. Tahdistettuna kierros = Jako.";
        d.timed = true;
        d.params = {
            pi ("n", "Kappaleet", 1, 4, 2, "Kopioita radoilla (tasavälein)"),
            pf ("period", "Kierros", 0.1f, 60, 4, "s", "Yhden kierroksen aika", 4),
            pf ("radius", "Säde", 1, 50, 8, "m", "Radan koko", 8),
            pf ("ecc", "Eksentrisyys", 0, 0.95f, 0.5f, "", "0 = ympyrä, iso = pitkä soikio: kaukana hidas, lähellä vauhti ja Doppler"),
            pf ("incl", "Kallistus", 0, 90, 20, "°", "Radan taso: 0 = vaakataso, 90 = yli pään"),
            pf ("dop", "Doppler", 0, 3, 1, "x", "0 = ei sävelmuutosta, 1 = luonnollinen, yli = liioiteltu"),
            pf ("spread", "Hajonta", 0, 1, 0.5f, "%", "Kappaleiden ratojen suunnat"),
        };
        d.make = maker<kfx::Kiertorata> ([] (kfx::Kiertorata& a, double fs) { a.prepare (fs); },
            [] (kfx::Kiertorata& a, const float* p, const Ctx& c) {
                a.set ((int) p[0], c.syncSeconds > 0 ? c.syncSeconds : p[1], p[2], p[3], p[4], p[5], p[6]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Binauraali
    {
        AlgoDef d; d.id = "binauraali"; d.name = "Binauraali";
        d.desc = "Sijoittaa äänen pään ympärille (kuulokkeille): suunta, korkeus ja etäisyys. Kierto pyörittää, vaeltelu "
                 "liikuttaa kuin mehiläinen pään ympärillä.";
        d.params = {
            pf ("az", "Suunta", -180, 180, 60, "°", "0 = edessä, 90 = oikealla, ±180 = takana"),
            pf ("el", "Korkeus", -40, 90, 0, "°", "Ylös/alas"),
            pf ("dist", "Etäisyys", 0.3f, 20, 1.5f, "m", "Lähellä = kova ja kuiva, kaukana = hiljainen ja tumma", 2),
            pf ("rot", "Kierto", -2, 2, 0, "Hz", "Pyöritys pään ympäri (− = vastapäivään)"),
            pf ("wander", "Vaeltelu", 0, 1, 0, "%", "Satunnainen liike"),
            pf ("width", "Leveys", 0, 1, 0, "%", "Alkuperäistä stereota mukaan"),
        };
        d.make = maker<kfx::Binauraali> ([] (kfx::Binauraali& a, double fs) { a.prepare (fs); },
            [] (kfx::Binauraali& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2], p[3], p[4], p[5]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Pakkovire
    {
        AlgoDef d; d.id = "pakkovire"; d.name = "Pakkovire";
        d.desc = "Resonaattoripankki seuraa soitettua melodiaa (MIDI plugin-raidalle): rummut, puhe tai kohina laulavat sävelmän. "
                 "Ilman MIDIä soi drooni.";
        d.notes = true;
        d.params = {
            pf ("q", "Kapeus", 0, 1, 0.6f, "%", "Resonaattorien kapeus: pieni = sävy aavistuksena, iso = laulaa puhtaasti"),
            pi ("harm", "Yläsävelet", 1, 12, 8, "Resonaattoreita per sävel"),
            pf ("bright", "Kirkkaus", -1, 1, 0, "", "Yläsävelten painotus"),
            pf ("glide", "Liuku", 0, 1, 0.05f, "s", "Mono-tilan liuku sävelestä toiseen", 0.15f),
            pf ("rel", "Release", 0.02f, 4, 0.4f, "s", "Kuinka kauan sävel soi päästämisen jälkeen", 0.5f),
            pf ("mix", "Sekoitus", 0, 1, 1, "%", "Resonaattorien osuus"),
            pt ("mono", "Mono", false, "Yksi sävel kerrallaan, legato liukuu"),
            pc ("drone", "Drooni", "Ei|C|C#|D|D#|E|F|F#|G|G#|A|A#|H", 1, "Soi, kun MIDI-säveliä ei pidetä"),
            pi ("oct", "Oktaavi", 1, 6, 2, "Droonin oktaavi"),
        };
        d.make = maker<PakkovireW> ([] (PakkovireW& a, double fs) { a.prepare (fs); },
            [] (PakkovireW& a, const float* p, const Ctx&) {
                a.p.set (p[0], (int) p[1], p[2], p[3], p[4], p[5], p[6] > 0.5f);
                const int dn = (int) p[7];
                a.p.setDrone (dn == 0 ? -1 : 12 * ((int) p[8] + 1) + dn - 1); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Vokooderi / spektrimorph
    {
        AlgoDef d; d.id = "vokooderi"; d.name = "Spektrimorph";
        d.desc = "Kahden äänen spektrit ristiin. Toinen ääni on sivuketju tai sisäinen sahasointu (MIDI tai valitut sävelet). "
                 "Vokooderi: kantoaalto puhuu tulon verholla. Ristiin: tulon voimakkuus, kantoaallon vaihe. Morph: väliltä.";
        d.notes = true;
        d.params = {
            pc ("mode", "Tila", "Vokooderi|Ristiin|Morph|Ristiin käänteinen", 0, "Miten spektrit yhdistetään"),
            pf ("amt", "Määrä", 0, 1, 1, "%", "Vaikutuksen määrä (Morph: tulo → kantoaalto)"),
            pf ("width", "Leveys", 0.05f, 2, 0.25f, "okt", "Verhon silotus: pieni = tarkka, iso = karkea robotti"),
            pf ("formant", "Formantti", -12, 12, 0, "st", "Tulon verhon siirto"),
            pf ("bright", "Kirkkaus", -1, 1, 0.2f, "", "Kantoaallon kallistus"),
            pc ("src", "Kantoaalto", "Sivuketju|Sisäinen saha|Sisäinen kohina", 1, "Sivuketju: isännän sivuketjuväylä (muuten sisäinen)"),
            pi ("oct", "Oktaavi", 1, 6, 3, "Valittujen sävelten oktaavi"),
        };
        addNoteParams (d.params, 0x091);
        d.make = maker<VokooderiW> ([] (VokooderiW& a, double fs) { a.prepare (fs); },
            [] (VokooderiW& a, const float* p, const Ctx&) {
                a.m.set ((int) p[0], p[1], p[2], p[3], p[4]);
                a.src = (int) p[5];
                a.car.setNoise (a.src == 2 ? 1.0 : 0.0);
                a.car.setNotes (noteMask (p, 7), (int) p[6]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Muotoilija
    {
        AlgoDef d; d.id = "muotoilija"; d.name = "Muotoilija";
        d.desc = "Piirrettävä waveshaper: kaksi käyrää faderien pisteinä (x = −1 … 1), Morph liukuu niiden välillä. "
                 "Ylitys päättää, mitä tapahtuu käyrän reunan yli: leikkaus, taitto tai kierto.";
        d.visual = 1;
        d.params = {
            pf ("morph", "Morph", 0, 1, 0, "%", "Käyrä A → käyrä B"),
            pf ("drive", "Drive", -12, 36, 6, "dB", "Tulon vahvistus käyrään"),
            pf ("bias", "Bias", -1, 1, 0, "", "Epäsymmetria (parilliset yläsävelet)"),
            pc ("over", "Ylitys", "Leikkaa|Taita|Kierrä", 0, "Mitä käyrän reunan yli menevälle tehdään"),
            pt ("sym", "Symmetrinen", false, "Vasen puoli peilataan oikeasta"),
            pf ("tone", "Sävy", 0, 1, 1, "%", "Lähdön alipäästö"),
        };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 9; ++i)
            {
                const double x = -1.0 + i / 4.0;
                const double def = c == 0 ? x : std::tanh (2.5 * x) / std::tanh (2.5);
                const std::string id = std::string (c ? "b" : "a") + std::to_string (i);
                const std::string nm = std::string (c ? "B" : "A") + std::to_string (i + 1);
                PSpec ps = pf ("", "", -1, 1, (float) def, "", c ? "Käyrän B piste" : "Käyrän A piste");
                ps.id = id; ps.name = nm; ps.style = PStyle::Fader;
                d.params.push_back (ps);
            }
        d.make = maker<kfx::Muotoilija> ([] (kfx::Muotoilija& a, double fs) { a.prepare (fs); },
            [] (kfx::Muotoilija& a, const float* p, const Ctx&) {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) a.setPoint (c, i, p[6 + c * 9 + i]);
                a.set (p[0], p[1], p[2], (int) p[3], p[4] > 0.5f); a.setTone (p[5]); },
            nullptr, muotoilijaVis);
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Lo-fi-suodin
    {
        AlgoDef d; d.id = "lofi"; d.name = "Lo-fi-suodin";
        d.desc = "Katkarapu, Villapaita tai Kumiankka, joiden ydin lasketaan alennetulla näytetaajuudella ja bittisyvyydellä: "
                 "itse resonanssi särkyy digitaalisesti. Aliasointi 1 = paljas laskostuminen.";
        d.params = {
            pc ("type", "Suodin", "Katkarapu LP|Katkarapu BP|Katkarapu HP|Villapaita|Kumiankka", 0, "Suodin"),
            pf ("cut", "Cutoff", 30, 18000, 1200, "Hz", "Rajataajuus", 1000),
            pf ("res", "Reso", 0, 1, 0.6f, "%", "Resonanssi"),
            pf ("drive", "Drive", 0, 1, 0.3f, "%", "Särö (Villapaidassa tulovahvistus)"),
            pf ("bits", "Bitit", 0, 1, 0.5f, "%", "0 = ohi, 1 = 3 bittiä ytimessä"),
            pf ("rate", "Taajuus", 0, 1, 0.4f, "%", "Ytimen näytetaajuuden pudotus (0 = ohi, 1 = 1/64)"),
            pf ("alias", "Aliasointi", 0, 1, 1, "%", "0 = suodatettu harvennus, 1 = paljas laskostuminen"),
        };
        d.make = maker<LofiSuodin> ([] (LofiSuodin& a, double fs) { a.prepare (fs); },
            [] (LofiSuodin& a, const float* p, const Ctx&) { a.set ((int) p[0], p[1], p[2], p[3], p[4], p[5], p[6]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Logiikka
    {
        AlgoDef d; d.id = "logiikka"; d.name = "Logiikka";
        d.desc = "CMOS-logiikkakohina (XOR-portit, jakaja ja siirtorekisteri) rengasmoduloi, amplitudimoduloi tai lisätään tuloon "
                 "sen verhon mukaan. Paratek-suunta.";
        d.params = {
            pc ("mode", "Tila", "Rengas|AM|Lisää", 0, "Rengas = kerrotaan, AM = pätkii, Lisää = kohina seuraa tulon voimakkuutta"),
            pf ("amt", "Määrä", 0, 1, 0.6f, "%", "Vaikutuksen määrä"),
            pf ("freq", "Taajuus", 2, 8000, 300, "Hz", "Oskillaattorien perustaajuus", 400),
            pf ("spread", "Hajonta", 0, 1, 0.5f, "%", "Oskillaattorien suhteet"),
            pf ("xmod", "Ristimod.", 0, 1, 0.3f, "%", "A heiluttaa B:tä ja C:tä"),
            pi ("pat", "Kuvio", 0, 7, 1, "Porttikytkentä"),
            pf ("reg", "Rekisteri", 0, 1, 0.3f, "%", "Siirtorekisterin DAC:n osuus"),
            pf ("tone", "Sävy", 0, 1, 0.8f, "%", "Logiikan alipäästö"),
            pf ("stereo", "Stereo", 0, 1, 0.3f, "%", "Oikea kanava hieman eri taajuudella"),
        };
        d.make = maker<Logiikka> ([] (Logiikka& a, double fs) { a.prepare (fs); },
            [] (Logiikka& a, const float* p, const Ctx&) {
                a.mode = (int) p[0]; a.amt = p[1];
                a.a.set (p[2], p[3], p[4], (int) p[5], p[6], p[7]);
                a.b.set (p[2] * (1.0 + 0.03 * p[8]), p[3], p[4], (int) p[5], p[6], p[7]); });
        v.push_back (d);
    }
    return v;
}
} // namespace fxp
