#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace synp
{
enum class PType { Float, Int, Choice, Toggle };
enum class PStyle { Knob, Fader, Small, Step, Action };

struct PSpec
{
    std::string id, name;
    PType type = PType::Float;
    float min = 0, max = 1, def = 0.5f;
    float centre = 0;          // > 0: nupin keskikohta (logaritminen tuntuma), 0 = lineaarinen
    std::string unit;          // "ms", "s", "Hz", "%" (0..1 näytetään prosentteina), "st", "x", "dB", ""
    std::string choices;       // Choice: "A|B|C"
    std::string tip;
    PStyle style = PStyle::Knob;
};

// --- apurit PSpec-listoihin -------------------------------------------------
inline PSpec pf (const char* id, const char* name, float mn, float mx, float def, const char* unit, const char* tip, float centre = 0)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Float; p.min = mn; p.max = mx; p.def = def; p.unit = unit; p.tip = tip; p.centre = centre; return p;
}
inline PSpec pi (const char* id, const char* name, int mn, int mx, int def, const char* tip)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Int; p.min = (float) mn; p.max = (float) mx; p.def = (float) def; p.tip = tip; return p;
}
inline PSpec pc (const char* id, const char* name, const char* choices, int def, const char* tip)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Choice; p.choices = choices; p.min = 0; p.def = (float) def; p.tip = tip;
    int n = 1; for (const char* c = choices; *c; ++c) if (*c == '|') ++n;
    p.max = (float) (n - 1);
    return p;
}
inline PSpec pt (const char* id, const char* name, bool def, const char* tip)
{
    PSpec p; p.id = id; p.name = name; p.type = PType::Toggle; p.min = 0; p.max = 1; p.def = def ? 1.0f : 0.0f; p.tip = tip; return p;
}
inline PSpec pa (const char* id, const char* name, const char* tip)
{
    PSpec p = pt (id, name, false, tip); p.style = PStyle::Action; return p;
}
inline PSpec styled (PSpec p, PStyle s) { p.style = s; return p; }

}
