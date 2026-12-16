#pragma once
#include <unordered_map>
#include <unordered_set>

namespace Zono {
// Common lethal object IDs used by classic and 2.2 Geometry Dash levels.
// This is deliberately conservative; custom/decorative objects may be missed.
inline const std::unordered_set<int> LETHAL_IDS = {
    8, 39, 103, 177, 178, 179, 216, 217, 218, 392, 458, 459, // classic spikes
    9, 61, 135, 243, 244, 1711, 1712, 1713, 1714, 1715, 1719, 1720, 1721,
    183, 184, 185, 186,                        // saws
    397, 398, 399, 421, 422, 446,             // blades / wide / round hazards
    461, 462, 463, 464, 465, 466, 467,       // slope hazards
    678, 679, 680, 681,                        // small block spikes
    1329, 1330, 1331, 1332, 1333,             // 2.2 hazard set
    1337, 1338, 1339, 1340,                   // long spikes
    1705, 1706, 1707, 1708,                   // pixel hazards
    3003, 3004, 3005                           // newer hazard objects
};

inline bool isLethal(int id) { return LETHAL_IDS.count(id) != 0; }

struct PadInfo { float jumpVelocity; bool flipGravity; };
inline const std::unordered_map<int, PadInfo> PAD_IDS = {
    {35, {10.5f, false}}, {67, {7.5f, false}}, {140, {16.0f, false}},
    {1332, {9.0f, true}}, {1595, {9.0f, false}}
};
inline bool isPad(int id) { return PAD_IDS.count(id) != 0; }

struct OrbInfo { float jumpVelocity; bool flipGravity; };
inline const std::unordered_map<int, OrbInfo> ORB_IDS = {
    {36, {10.5f, false}}, {141, {7.5f, false}}, {1022, {16.0f, false}},
    {84, {10.5f, true}}, {1333, {7.0f, true}}, {1594, {10.5f, true}}
};
inline bool isOrb(int id) { return ORB_IDS.count(id) != 0; }
} // namespace Zono
