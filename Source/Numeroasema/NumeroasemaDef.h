#pragma once
#include "../Puhuja/PuhujaDef.h"

namespace synp
{
inline SynthDef numeroasemaDef()
{
    SynthDef d;
    d.name = "Numeroasema";
    d.desc = "Lyhytaaltojen vakoiluasema soittimena: jokainen kosketin lukee seuraavan viiden numeron ryhmän suomeksi sävelellään, "
             "ensimmäistä ennen soi tunnusmelodia. Kaikki kulkee huonon radiokelin ja häirintälähettimen läpi.";
    d.sections = {
        puheSection (0.4f),
        { "Radio", {
            pf ("radio", "Keli", 0, 1, 0.6f, "%", "Kohina, häipyminen ja rätinä"),
            pf ("jammer", "Häirintä", 0, 1, 0.2f, "%", "Kupliva häirintälähetin"),
            pf ("chime", "Tunnus", 0, 1, 0.5f, "%", "Tunnusmelodia ennen ensimmäistä ryhmää"),
        } },
        { "Yleiset", {
            pf ("att", "Attack", 0.001f, 1, 0.005f, "s", "Nousu", 0.05f),
            pf ("rel", "Release", 0.005f, 3, 0.3f, "s", "Lasku", 0.2f),
            pf ("vol", "Voimakkuus", -40, 6, -6, "dB", "Lähtötaso"),
            pf ("bend", "Taivutus", 0, 24, 2, "st", "Pitch bendin alue"),
        } },
    };
    using PV = std::vector<std::pair<std::string, float>>;
    d.presets = {
        { "Asema 1", PV { { "inton", 0.1f }, { "shift", 1.2f } } },
        { "Kaukainen asema", PV { { "radio", 0.9f }, { "jammer", 0.4f }, { "inton", 0.1f }, { "shift", 1.2f } } },
        { "Häiritty", PV { { "radio", 0.7f }, { "jammer", 0.9f }, { "inton", 0 } } },
        { "Selkeä keli", PV { { "radio", 0.15f }, { "jammer", 0 }, { "lofi", 0.2f } } },
    };
    d.make = [] { return std::make_unique<PuhujaEngine> (true); };
    return d;
}
} // namespace synp
