#pragma once

#include <array>
#include "DSP/DereverbEngine.h"

namespace alpha
{

struct FactoryPreset
{
    const char* name;
    float amount;            // %
    int   mode;              // 0 dialogue, 1 vocal
    float tail, early, presence;   // %
    std::array<float, kNumBands> strength;  // %
};

inline constexpr FactoryPreset factoryPresets[] = {
    // name                       amt  mode tail early pres   B1    B2    B3    B4    B5    B6
    { "Default",                  80, 0,   35,  40,  25,  { 100,  100,  100,  100,  100,  100 } },
    { "Dialogue - Light",         55, 0,   50,  30,  20,  {  90,  100,  100,  100,  100,   90 } },
    { "Dialogue - Strong",       100, 0,   25,  60,  35,  { 130,  120,  110,  110,  120,  130 } },
    { "Podcast - Untreated Room", 85, 0,   35,  50,  30,  { 140,  120,  100,  100,  110,  120 } },
    { "Video Interview",          75, 0,   45,  40,  30,  { 130,  110,  100,   95,  100,  110 } },
    { "Large Hall Rescue",       100, 0,   20,  75,  40,  { 180,  160,  140,  140,  160,  170 } },
    { "Vocal - Natural",          60, 1,   55,  25,  20,  { 100,  100,   90,   90,  100,  100 } },
    { "Vocal - Dry Booth",        95, 1,   30,  55,  30,  { 130,  120,  110,  110,  120,  130 } },
    { "Tame Low & High Tails",    85, 0,   40,  40,  25,  { 180,  140,   70,   70,  140,  180 } },
    { "Ambience Keeper",          40, 0,   70,  15,  15,  {  80,   90,  100,  100,   90,   80 } },
};

inline constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));

} // namespace alpha
