// MoraleStatus.h - small enums of the squads. Values are the Haxe enum indexes.
#pragma once

namespace takeover {

    enum class MoraleStatus { Heroism = 0, HightMorale = 1, Neutral = 2, LowMorale = 3, Feared = 4 };

    /// What a computer squad is used for.
    enum class SquadRole { Defender = 0, Attacker = 1, Scout = 2 };

    enum class SquadState {
        Charging = 0,
        DefendingAndAttack = 1,
        Defending = 2,
        MeleeFighting = 3,
        Moving = 4,
        RangedFighting = 5,
        Repairing = 6,
        Sleeping = 7,
    };

} // namespace takeover
