#ifndef FE8U_HOST_STUB_BMBATTLE_H
#define FE8U_HOST_STUB_BMBATTLE_H

#include "global.h"
#include "bmunit.h"

struct BattleUnit
{
    struct Unit unit;
    u16 weapon;
    u16 weaponBefore;
    u32 weaponAttributes;
    s8 terrainAvoid;
    u8 terrainId;
    short battleSpeed;
    short battleHitRate;
    short battleAvoidRate;
    short battleCritRate;
    short battleAttack;
    short battleDefense;
    s8 canCounter;
    s8 hpInitial;
    u8 weaponType;
    u8 weaponSlotIndex;
};

struct BattleHit
{
    unsigned attributes : 19;
    unsigned info : 5;
    signed hpChange : 8;
};

enum
{
    BATTLE_HIT_MAX = 7,
    BATTLE_MAX_DAMAGE = 127,
    BATTLE_HIT_ATTR_SILENCER = (1 << 11),
    BATTLE_HIT_ATTR_GREATSHLD = (1 << 15),
    BATTLE_HIT_ATTR_PIERCE = (1 << 16),
    BATTLE_HIT_ATTR_CRIT = (1 << 0),
    BATTLE_HIT_ATTR_MISS = (1 << 1),
    BATTLE_HIT_ATTR_FOLLOWUP = (1 << 2),
    BATTLE_HIT_ATTR_RETALIATE = (1 << 3),
    BATTLE_HIT_ATTR_BRAVE = (1 << 4),
    BATTLE_HIT_ATTR_POISON = (1 << 6),
    BATTLE_HIT_ATTR_DEVIL = (1 << 7),
    BATTLE_HIT_ATTR_HPSTEAL = (1 << 8),
    BATTLE_HIT_ATTR_HPHALVE = (1 << 9),
    BATTLE_HIT_ATTR_PETRIFY = (1 << 13),
    BATTLE_HIT_ATTR_CHAIN = (1 << 17),
    BATTLE_HIT_ATTR_SOL = (1 << 18),
};

enum
{
    BATTLE_HIT_INFO_BEGIN = (1 << 0),
    BATTLE_HIT_INFO_FINISHES = (1 << 1),
    BATTLE_HIT_INFO_KILLS_TARGET = (1 << 2),
    BATTLE_HIT_INFO_RETALIATION = (1 << 3),
    BATTLE_HIT_INFO_END = (1 << 4),
};

#endif
