#ifndef FE8U_HOST_STUB_BMBATTLE_H
#define FE8U_HOST_STUB_BMBATTLE_H

#include "global.h"
#include "bmunit.h"

struct BattleUnit
{
    struct Unit unit;
    u16 weapon;
    u32 weaponAttributes;
    short battleHitRate;
    short battleAvoidRate;
    short battleCritRate;
    short battleAttack;
    short battleDefense;
    s8 canCounter;
    s8 hpInitial;
};

#endif
