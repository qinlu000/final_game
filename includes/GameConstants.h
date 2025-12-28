#pragma once

namespace GameConstants {
constexpr float ArenaHalfExtent = 48.0f;         // keep objects inside the 100x100 floor ([-50, 50])
constexpr float ArenaSpawnMinRadius = 18.0f;     // avoid spawning too close to the player/origin
constexpr float ArenaSpawnMaxRadius = 44.0f;     // prevent spawning outside the floor as waves increase
constexpr float ProjectileKillExtent = 60.0f;    // bullets despawn if they fly too far away
} // namespace GameConstants

