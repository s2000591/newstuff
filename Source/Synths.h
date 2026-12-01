#pragma once
// Kaikki syntikat (testit ja kuvakaappaukset käyttävät tätä listaa)
#include "Kupla/KuplaDef.h"
#include "Usva/UsvaDef.h"
#include "Jaa/JaaDef.h"
#include "Pulsari/PulsariDef.h"
#include "Skanneri/SkanneriDef.h"
#include "Putki/PutkiDef.h"
#include "Mannerlaatta/MannerlaattaDef.h"
#include "Korva/KorvaDef.h"
#include "Myrsky/MyrskyDef.h"
#include "Voimala/VoimalaDef.h"
#include "Kolme/KolmeDef.h"
#include "Morse/MorseDef.h"

namespace synp
{
inline std::vector<SynthDef> allSynths()
{
    return { kuplaDef(), usvaDef(), jaaDef(), pulsariDef(), skanneriDef(), putkiDef(), mannerlaattaDef(), korvaDef(), myrskyDef(), voimalaDef(), kolmeDef(), morseDef() };
}
} // namespace synp
