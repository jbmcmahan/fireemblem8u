#ifndef FE8U_HOST_STUB_BMUNIT_H
#define FE8U_HOST_STUB_BMUNIT_H

#include "global.h"

struct CharacterData
{
    u8 number;
    u32 attributes;
    u8 growthHP, growthPow, growthSkl, growthSpd, growthDef, growthRes, growthLck;
};

struct ClassData
{
    u8 number;
    u32 attributes;
    s8 growthHP, growthPow, growthSkl, growthSpd, growthDef, growthRes, growthLck;
};

struct Unit
{
    const struct CharacterData * pCharacterData;
    const struct ClassData * pClassData;
    u8 aiFlags;
    s8 index;
    u32 state;
    s8 xPos;
    s8 yPos;
    s8 maxHP;
    s8 curHP;
    s8 pow;
    s8 def;
    s8 res;
    s8 skl;
    s8 lck;
    u16 items[5];
};

#define UNIT_IS_VALID(aUnit) ((aUnit) && (aUnit)->pCharacterData)
#define UNIT_CHAR_ID(aUnit) ((aUnit)->pCharacterData->number)
#define UNIT_CLASS_ID(aUnit) ((aUnit)->pClassData->number)
#define UNIT_FACTION(aUnit) ((aUnit)->index & 0xC0)
#define UNIT_CATTRIBUTES(aUnit) ((aUnit)->pCharacterData->attributes | (aUnit)->pClassData->attributes)

enum { UNIT_SPECIAL_DANCE = (1 << 7), CA_DANCE = (1 << 4) };

enum { CA_FEMALE = (1 << 14) };
enum { CA_BOSS = (1 << 15) };

enum
{
    FACTION_BLUE = 0x00,
    FACTION_GREEN = 0x40,
    FACTION_RED = 0x80,
    FACTION_PURPLE = 0xC0,
};

enum
{
    US_HIDDEN = (1 << 0),
    US_UNSELECTABLE = (1 << 1),
    US_DEAD = (1 << 2),
    US_NOT_DEPLOYED = (1 << 3),
    US_RESCUING = (1 << 4),
    US_RESCUED = (1 << 5),
    US_HAS_MOVED = (1 << 6),
    US_IN_BALLISTA = (1 << 11),
    US_CANTOING = US_HAS_MOVED,
    US_BIT8 = (1 << 8),
    US_BIT9 = (1 << 9),
    US_BIT16 = (1 << 16),
    US_BROKEN = (1 << 24),
    US_WAIT_DEFENSE = (1 << 28),
    US_ENERGIZED = (1 << 29),
    US_GET_BEHIND_ME = (1u << 30),
    US_HOBBLED = (1u << 31),
};

#define US_UNAVAILABLE (US_DEAD | US_NOT_DEPLOYED | US_BIT16)

struct Unit * GetUnit(int id);
static inline const s8 * GetUnitMovementCost(struct Unit * unit)
{
    (void)unit;
    return NULL;
}

int GetUnitMaxHp(struct Unit * unit);
void AddUnitHp(struct Unit * unit, int amount);
int GetUnitMagBy2Range(struct Unit * unit);

#endif
