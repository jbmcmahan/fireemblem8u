#ifndef FE8U_HOST_STUB_BMITEM_H
#define FE8U_HOST_STUB_BMITEM_H

#include "global.h"
#include "constants/items.h"

struct Unit;

enum
{
    IA_NONE = 0,
    IA_WEAPON = (1 << 0),
    IA_MAGIC = (1 << 1),
    IA_STAFF = (1 << 2),
    IA_UNBREAKABLE = (1 << 3),
    IA_MAGICDAMAGE = (1 << 6),
    IA_SMASH          = (1 << 23),
    IA_KNIFE = (1 << 22),
    IA_NEGATE_DEFENSE = (1 << 17),
};

enum
{
    ITYPE_SWORD = 0,
    ITYPE_ANIMA = 5,
    ITYPE_LIGHT = 6,
    ITYPE_DARK = 7,
};

enum
{
    WPN_EFFECT_HPDRAIN = 2,
    WPN_EFFECT_HPHALVE = 3,
};

int GetItemHpBonus(int item);
u16 GetUnitEquippedWeapon(struct Unit * unit);
int GetItemIndex(int item);
int GetItemMaxRange(int item);
int GetItemEncodedRange(int item);
static inline int GetItemRequiredExp(int item)
{
    (void)item;
    return 0;
}

static inline int GetWeaponLevelFromExp(int exp)
{
    (void)exp;
    return 0;
}

static inline int GetItemWeaponEffect(int item)
{
    return (item & 0xFF) == ITEM_DARK_ECLIPSE ? WPN_EFFECT_HPHALVE : 0;
}

#endif
