#pragma once
// Kaikki syntikat (testit ja kuvakaappaukset käyttävät tätä listaa)
#include "Kupla/KuplaDef.h"

namespace synp
{
inline std::vector<SynthDef> allSynths()
{
    return { kuplaDef() };
}
} // namespace synp
