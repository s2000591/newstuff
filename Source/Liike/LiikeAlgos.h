#pragma once
// Liike-pluginin algoritmit: modulaatio ja dynamiikka. Järjestys ja id:t ovat pysyviä: uudet aina loppuun.
#include "../Fx/LambdaAlgo.h"
#include "Modulators.h"
#include "Dynamics.h"
#include "KhFilters.h"

namespace fxp
{
// ---------------------------------------------------------------------------------------------------
// kääreet, jotka tarvitsevat isännän tahtia
struct FlangerW
{
    kfx::Flanger f;
    double syncBeats = -1;
    void prepare (double fs) { f.prepare (fs); }
    void reset() { f.reset(); }
    int latency() const { return f.latency(); }
    void process (float& l, float& r, const Transport& t)
    {
        if (syncBeats > 0 && t.ppq >= 0) { double p = t.ppq / syncBeats; f.setPhase (p - std::floor (p)); }
        else f.setPhase (-1);
        f.process (l, r);
    }
};

struct GateW
{
    kfx::Trancegate g;
    void prepare (double fs) { g.prepare (fs); }
    void reset() { g.reset(); }
    void process (float& l, float& r, const Transport& t) { g.process (l, r, t.ppq, t.bpm); }
};

struct PumpW
{
    kfx::Pumppu p;
    void prepare (double fs) { p.prepare (fs); }
    void reset() { p.reset(); }
    void process (float& l, float& r, const Transport& t) { p.process (l, r, t.ppq, t.bpm); }
};

// Kaaosmodulaattori: kaaoslähde liikuttaa suodinta, tasoa ja panorointia
class KaaosMod
{
public:
    enum Src { Heiluri = 0, Lorenz, Rungler, Kolme, Ketju };
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        hei.prepare (fs); lor.prepare (fs); run.prepare (fs); kol.prepare (fs); ket.prepare (fs);
        for (auto& f : flt) { f.prepare (fs); f.set (1000, 0.5, 0.2); }
        reset();
    }
    void reset() { for (auto& f : flt) f.reset(); m1 = m2 = m3 = 0; env = 0; cnt = 0; ket.trigger(); }
    void set (int src, double speed, double chaos, double cutoff, double depthOct, double reso, int type, double ampMod, double panMod, double drive, double smooth)
    {
        source = src; spd = speed; ch = chaos; fc = cutoff; dep = depthOct; res = reso; ftype = type; am = ampMod; pm = panMod; drv = drive;
        smA = 1.0 - std::exp (-1.0 / ((0.0005 + 0.2 * smooth * smooth) * fs));
        hei.set (spd, 0.02, 0.6, 1.0 + 2.0 * ch, 1.0);
        lor.set (spd * 2.0, 20.0 + 40.0 * ch);
        run.set (spd * 3.0, spd * 3.0 * 1.37, 0.5 + 2.0 * ch, 0.5 + 1.5 * ch, ch < 0.1);
        kol.set (spd, ch, 0.3);
        ket.set (0.15 / std::max (0.05, spd), 0.25, 2.0 * ch - 1.0, 0.0, false);
    }
    void process (float& l, float& r)
    {
        // lähteen lähdöt -1..1
        double a = 0, b = 0, c = 0;
        switch (source)
        {
            case Heiluri: hei.tick(); a = hei.out1(); b = hei.out2(); c = hei.tipX(); break;
            case Lorenz: lor.tick(); a = lor.outX(); b = lor.outY(); c = lor.outZ(); break;
            case Rungler: run.tick(); a = run.cv() * 2 - 1; b = run.triB(); c = run.triA(); break;
            case Kolme: kol.tick(); a = kol.x (0); b = kol.y (1); c = kol.x (2); break;
            default:
            {
                // iskut laukaisevat verhoketjun
                const double x = std::max (std::abs (l), std::abs (r));
                const double prev = env;
                env = std::max (x, env * 0.9995);
                if (x > 0.05 && x > prev * 1.6) ket.trigger();
                ket.tick();
                a = 2 * (ket.stage (0) + ket.stage (2)) - 1; b = 2 * (ket.stage (1) + ket.stage (3)) - 1; c = 2 * ket.output() - 1;
                break;
            }
        }
        m1 += smA * (a - m1); m2 += smA * (b - m2); m3 += smA * (c - m3);
        if (--cnt <= 0)
        {
            cnt = 16;
            const double hi = 0.45 * fs;
            flt[0].set (std::clamp (fc * std::pow (2.0, dep * m1), 20.0, hi), res, drv);
            flt[1].set (std::clamp (fc * std::pow (2.0, dep * m2), 20.0, hi), res, drv);
        }
        if (ftype < 3)
        {
            const auto ol = flt[0].process (l), orr = flt[1].process (r);
            l = ftype == 0 ? ol.lp : ftype == 1 ? ol.bp : ol.hp;
            r = ftype == 0 ? orr.lp : ftype == 1 ? orr.bp : orr.hp;
        }
        const double g = 1.0 - am * 0.5 * (1.0 - std::clamp (m3, -1.0, 1.0));
        const double pan = std::clamp (pm * m3, -1.0, 1.0);
        l = (float) (l * g * std::min (1.0, 1.0 - pan)); r = (float) (r * g * std::min (1.0, 1.0 + pan));
    }
    int latency() const { return ftype < 3 ? flt[0].latencySamples() : 0; }

private:
    double fs = 48000, spd = 1, ch = 0.5, fc = 1000, dep = 2, res = 0.5, am = 0, pm = 0.3, drv = 0.2, smA = 0.01;
    double m1 = 0, m2 = 0, m3 = 0, env = 0;
    int source = 0, ftype = 0, cnt = 0;
    kfx::Heiluri hei; kfx::Lorenz lor; kfx::Rungler run; kfx::KolmeKappaletta kol; kfx::Ketjuverho ket;
    kh::KatkarapuFilter flt[2];
};

inline std::vector<AlgoDef> liikeAlgos()
{
    std::vector<AlgoDef> v;
    // ------------------------------------------------------------------ Flanger
    {
        AlgoDef d; d.id = "flanger"; d.name = "Flanger";
        d.desc = "Perus, through-zero (märkä ohittaa kuivan: täysi nolla), jet (eksponentiaalinen pyyhkäisy) ja barberpole "
                 "(loputtomasti nouseva tai laskeva). Tahdistettuna yksi kierros = Jako.";
        d.timed = true;
        d.params = {
            pc ("mode", "Tila", "Perus|Through-zero|Jet|Barberpole", 0, "Perus = klassinen, Through-zero = nauhaflanger (kuiva viivästyy hieman), Jet = suihkukone, Barberpole = loputon"),
            pf ("rate", "Nopeus", 0.01f, 10, 0.25f, "Hz", "LFO:n nopeus (barberpolessa kierroksia sekunnissa)", 0.5f),
            pf ("depth", "Syvyys", 0, 1, 0.7f, "%", "Pyyhkäisyn laajuus"),
            pf ("manual", "Manual", 0, 1, 0.4f, "%", "Keskiviive: pieni = korkea ja ohut, iso = matala ja syvä"),
            pf ("fb", "Feedback", -0.98f, 0.98f, 0.5f, "", "Resonanssi: + = kirkuva, − = ontto"),
            pf ("mix", "Sekoitus", 0, 1, 0.5f, "%", "Flangerin oma kuiva/märkä: 50 % = klassinen syvä kampa"),
            pf ("stereo", "Stereo", 0, 1, 0.25f, "%", "LFO:n vaihe-ero kanavien välillä"),
            pc ("dir", "Suunta", "Ylös|Alas", 0, "Barberpolen suunta"),
            pt ("inv", "Käännetty", true, "Through-zero: märkä käännetty -> täysi nolla kohtaamispisteessä"),
        };
        d.make = maker<FlangerW> ([] (FlangerW& a, double fs) { a.prepare (fs); },
            [] (FlangerW& a, const float* p, const Ctx& c) {
                double rate = p[1];
                a.syncBeats = -1;
                if (c.syncSeconds > 0) { rate = 1.0 / c.syncSeconds; a.syncBeats = c.syncSeconds * c.bpm / 60.0; }
                if ((int) p[0] == 3 && p[7] > 0.5f) rate = -rate;
                a.f.set ((int) p[0], rate, p[2], p[3], p[4], p[5], p[6]);
                a.f.setInvert (p[8] > 0.5f); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Trancegate
    {
        AlgoDef d; d.id = "gate"; d.name = "Trancegate";
        d.desc = "Tahdistettu portti kuvioineen. Kuvio Oma käyttää alla olevia askelia. Ilman soittoa portti juoksee isännän tempossa.";
        d.params = {
            pc ("pat", "Kuvio", "Tasainen|Off-beat|Laukka|Goa 1|Goa 2|Pumppaus|Tripletti-tuntu|Harva|Tikitys|Break|Kaksoisisku|Oma", 3, "Valmis kuvio tai Oma (askeleet alla)"),
            pc ("step", "Askel", "1/32|1/16T|1/16|1/8T|1/8|1/4", 2, "Yhden askeleen pituus"),
            pi ("steps", "Askelia", 1, 16, 16, "Kuvion pituus askelina"),
            pf ("depth", "Syvyys", 0, 1, 1.0f, "%", "Kuinka paljon suljettu askel vaimentaa"),
            pf ("len", "Pituus", 0.05f, 1, 0.6f, "%", "Portin pituus askeleesta"),
            pf ("att", "Attack", 0.1f, 50, 2, "ms", "Avautumisen pehmeys", 5),
            pf ("rel", "Release", 0.5f, 200, 15, "ms", "Sulkeutumisen pehmeys", 20),
            pf ("swing", "Swing", 0, 0.75f, 0, "%", "Parittomat askeleet myöhemmin"),
            pt ("pp", "Ping-pong", false, "Oikea kanava soittaa kuviota askeleen edellä"),
        };
        addStepParams (d.params, 16, 0xB6DB, "Oma kuvio: askel auki/kiinni");
        d.make = maker<GateW> ([] (GateW& a, double fs) { a.prepare (fs); },
            [] (GateW& a, const float* p, const Ctx&) {
                static const double sb[] = { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.5, 1.0 };
                a.g.setPattern ((int) p[0]);
                a.g.set (sb[std::clamp ((int) p[1], 0, 5)], (int) p[2], p[3], p[4], p[5], p[6], p[7]);
                a.g.setStereo (p[8] > 0.5f ? 1.0 : 0.0);
                uint16_t m = 0; for (int i = 0; i < 16; ++i) if (p[9 + i] > 0.5f) m |= (uint16_t) (1u << i);
                a.g.setCustomMask (m); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Pumppu
    {
        AlgoDef d; d.id = "pump"; d.name = "Pumppu";
        d.desc = "Sidechain-pumppu ilman sivuketjua: taso painuu iskulla ja palaa käyrää pitkin. Kuuntele = tulon omat iskut laukaisevat.";
        d.params = {
            pf ("depth", "Syvyys", 0, 1, 0.8f, "%", "Kuinka syvälle taso painuu"),
            pf ("rec", "Palautus", 0.05f, 1, 0.6f, "%", "Osuus jaksosta, jossa taso palaa"),
            pf ("shape", "Muoto", -1, 1, 0, "", "− = nopea palautus alussa, + = pitkä pohja"),
            pc ("per", "Jakso", "1/16|1/8|1/4|1/2|1/1", 2, "Pumppauksen tahti"),
            pf ("att", "Isku", 0, 30, 2, "ms", "Alasajon pituus (0 = välitön)"),
            pt ("listen", "Kuuntele", false, "Tulon iskut laukaisevat käyrän tempon sijaan"),
            pf ("thr", "Kynnys", 0, 1, 0.3f, "%", "Kuuntele-tilan herkkyys"),
        };
        d.make = maker<PumpW> ([] (PumpW& a, double fs) { a.prepare (fs); },
            [] (PumpW& a, const float* p, const Ctx&) {
                static const double pb[] = { 0.25, 0.5, 1.0, 2.0, 4.0 };
                a.p.set (p[0], p[1], p[2], pb[std::clamp ((int) p[3], 0, 4)], p[4]);
                a.p.setListen (p[5] > 0.5f, p[6]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kompressori
    {
        AlgoDef d; d.id = "comp"; d.name = "Kompressori";
        d.desc = "Vähillä nupeilla: Määrä yhdistää kynnyksen ja suhteen, Luonne vie puhtaasta VCA:sta pehmeään optoon. Automaattinen taso.";
        d.params = {
            pf ("amt", "Määrä", 0, 1, 0.4f, "%", "0 = ohi, 1 = raju (kynnys −40 dB, 10:1)"),
            pf ("speed", "Nopeus", 0, 1, 0.5f, "%", "Hidas (pumppaava liima) → nopea (iskut kiinni)"),
            pf ("char", "Luonne", 0, 1, 0.3f, "%", "0 = puhdas VCA, 1 = opto: pehmeä polvi, palautuminen hidastuu pitkässä kompressiossa"),
            pf ("mix", "Rinnakkais", 0, 1, 1.0f, "%", "Rinnakkaiskompressio: osa kompressoimatonta mukaan"),
            pt ("auto", "Autotaso", true, "Automaattinen tasonkorjaus"),
        };
        d.make = maker<kfx::Kompressori> ([] (kfx::Kompressori& a, double fs) { a.prepare (fs); },
            [] (kfx::Kompressori& a, const float* p, const Ctx&) { a.setMakeup (p[4] > 0.5f); a.set (p[0], p[1], p[2], p[3]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Transientti
    {
        AlgoDef d; d.id = "trans"; d.name = "Transientti";
        d.desc = "Transienttimuotoilija: Isku terävöittää tai pehmentää alkuja, Sustain pidentää tai kuivattaa häntiä. Toimii tasosta riippumatta.";
        d.params = {
            pf ("att", "Isku", -1, 1, 0.5f, "", "− = pehmeämpi, + = terävämpi isku"),
            pf ("sus", "Sustain", -1, 1, 0, "", "− = kuivempi, + = pidempi häntä"),
            pf ("out", "Taso", -12, 12, 0, "dB", "Lähtötaso"),
        };
        d.make = maker<kfx::Transientti> ([] (kfx::Transientti& a, double fs) { a.prepare (fs); },
            [] (kfx::Transientti& a, const float* p, const Ctx&) { a.set (p[0], p[1], p[2]); });
        v.push_back (d);
    }
    // ------------------------------------------------------------------ Kaaosmodulaattori
    {
        AlgoDef d; d.id = "kaaos"; d.name = "Kaaosmodulaattori";
        d.desc = "Kaaoslähde (kaksoisheiluri, Lorenz, Rungler, kolme kappaletta tai iskujen laukaisema verhoketju) liikuttaa "
                 "Katkarapu-suodinta, tasoa ja panorointia. Ei koskaan täsmälleen samaa kahdesti.";
        d.params = {
            pc ("src", "Lähde", "Heiluri|Lorenz|Rungler|Kolme kappaletta|Verhoketju", 0, "Kaaoslähde. Verhoketju: tulon iskut laukaisevat neljä peräkkäistä verhoa"),
            pf ("speed", "Nopeus", 0.02f, 30, 1, "x", "Lähteen nopeus", 1),
            pf ("chaos", "Kaaos", 0, 1, 0.5f, "%", "Lähteen luonne: heilurin massat, Lorenzin rho, runglerin syvyys, kappaleiden massaerot, verhojen skew"),
            pf ("cut", "Cutoff", 40, 12000, 900, "Hz", "Suotimen keskitaajuus", 1000),
            pf ("dep", "Suodinmod.", 0, 5, 2, "", "Modulaation syvyys oktaaveina"),
            pf ("res", "Reso", 0, 1, 0.55f, "%", "Resonanssi"),
            pc ("type", "Suodin", "LP|BP|HP|Ohi", 0, "Suotimen tyyppi (Ohi = vain taso ja panorointi)"),
            pf ("drive", "Drive", 0, 1, 0.25f, "%", "Särö suotimen sisällä"),
            pf ("amp", "Tasomod.", 0, 1, 0, "%", "Lähde liikuttaa tasoa"),
            pf ("pan", "Panmod.", 0, 1, 0.3f, "%", "Lähde liikuttaa panorointia"),
            pf ("smooth", "Silotus", 0, 1, 0.3f, "%", "Modulaation pehmennys (0 = portaat ja hypyt kuuluvat)"),
        };
        d.make = maker<KaaosMod> ([] (KaaosMod& a, double fs) { a.prepare (fs); },
            [] (KaaosMod& a, const float* p, const Ctx&) { a.set ((int) p[0], p[1], p[2], p[3], p[4], p[5], (int) p[6], p[8], p[9], p[7], p[10]); });
        v.push_back (d);
    }
    return v;
}
} // namespace fxp
