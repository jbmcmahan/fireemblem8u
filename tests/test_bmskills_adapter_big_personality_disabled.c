// Host test for the disabled Big Personality build: no SKILL_TEST_HACK
// define selects the empty default catalog, so the adapter must report no
// ownership and leave every staff range at its vanilla value even for the
// playtest stand-in character.
#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"

#include "constants/characters.h"
#include "constants/items.h"

#define ADAPTER_MAX_ID 256
#define MAP_W 16
#define MAP_H 16

static struct Unit sUnits[ADAPTER_MAX_ID];
static u8 sUnitAllocated[ADAPTER_MAX_ID];
static struct CharacterData sCharacterData[ADAPTER_MAX_ID];
static struct ClassData sClassData[ADAPTER_MAX_ID];

static u8 sMapRows[MAP_H][MAP_W];
static u8 * sMapPtrs[MAP_H];
static u8 sHiddenRows[MAP_H][MAP_W];
static u8 * sHiddenPtrs[MAP_H];
struct Vec2 gBmMapSize;
u8 ** gBmMapUnit = sMapPtrs;
u8 ** gBmMapHidden = sHiddenPtrs;

u8 gGenericBuffer[0x2000];
struct PlaySt gPlaySt;
struct ProcCmd gProcScr_SkillPhaseHealDisplay[1];
struct Unit * gActiveUnit;
u8 gActiveUnitId;
struct Vec2 gActiveUnitMoveOrigin;
struct BmSt gBmSt;

static int sItemMaxRangeValues[256];
static s32 sMagBy2RangeValue;

struct Unit * GetUnit(int id)
{
    if (id < 1 || id >= ADAPTER_MAX_ID)
        return NULL;
    if (!sUnitAllocated[id])
        return NULL;
    return &sUnits[id];
}

int GetUnitMaxHp(struct Unit * unit)
{
    if (unit == NULL)
        return 0;
    return unit->maxHP;
}

void AddUnitHp(struct Unit * unit, int amount)
{
    if (unit == NULL)
        return;
    unit->curHP = (s8)((s32)unit->curHP + (s32)amount);
}

ProcPtr Proc_StartBlocking(const struct ProcCmd * script, ProcPtr parent)
{
    (void)script;
    (void)parent;
    return NULL;
}

void SkillPhaseHealDisplay_Fill(ProcPtr proc, const struct SkillPhaseDisplayQueue * queue)
{
    (void)proc;
    (void)queue;
}

int GetItemHpBonus(int item)
{
    (void)item;
    return 0;
}

u16 GetUnitEquippedWeapon(struct Unit * unit)
{
    (void)unit;
    return 0;
}

int GetItemIndex(int item)
{
    return item & 0xFF;
}

int GetItemMaxRange(int item)
{
    return sItemMaxRangeValues[item & 0xFF];
}

int GetItemEncodedRange(int item)
{
    switch (item & 0xFF)
    {
    case ITEM_STAFF_PHYSIC:
    case ITEM_STAFF_FORTIFY:
    case ITEM_STAFF_SILENCE:
    case ITEM_STAFF_RESCUE:
        return 0x10;
    case ITEM_STAFF_LATONA:
        return 0xFF;
    default:
        return 0x11;
    }
}

int GetUnitMagBy2Range(struct Unit * unit)
{
    (void)unit;
    return sMagBy2RangeValue;
}

static void ResetWorld(void)
{
    s32 i;
    memset(sUnits, 0, sizeof(sUnits));
    memset(sUnitAllocated, 0, sizeof(sUnitAllocated));
    memset(sCharacterData, 0, sizeof(sCharacterData));
    memset(sClassData, 0, sizeof(sClassData));
    memset(sMapRows, 0, sizeof(sMapRows));
    memset(sHiddenRows, 0, sizeof(sHiddenRows));
    for (i = 0; i < MAP_H; i++)
    {
        sMapPtrs[i] = sMapRows[i];
        sHiddenPtrs[i] = sHiddenRows[i];
    }
    gBmMapUnit = sMapPtrs;
    gBmMapHidden = sHiddenPtrs;
    gBmMapSize.x = MAP_W;
    gBmMapSize.y = MAP_H;
    gPlaySt.faction = FACTION_BLUE;
    gPlaySt.chapterVisionRange = 0;
    gActiveUnit = NULL;
    gActiveUnitId = 0;
    gActiveUnitMoveOrigin.x = 0;
    gActiveUnitMoveOrigin.y = 0;
    gBmSt.gameStateBits = 0;
    memset(gGenericBuffer, 0, sizeof(gGenericBuffer));
    memset(sItemMaxRangeValues, 0, sizeof(sItemMaxRangeValues));
    sItemMaxRangeValues[ITEM_STAFF_HEAL] = 1;
    sItemMaxRangeValues[ITEM_STAFF_MEND] = 1;
    sItemMaxRangeValues[ITEM_STAFF_RECOVER] = 1;
    sItemMaxRangeValues[ITEM_STAFF_WARP] = 1;
    sItemMaxRangeValues[ITEM_STAFF_RESTORE] = 1;
    sMagBy2RangeValue = 5;
}

static struct Unit * SetupUnit(int depId, u8 charId, u8 classId)
{
    struct Unit * unit = &sUnits[depId];
    sCharacterData[depId].number = charId;
    sClassData[depId].number = classId;
    unit->pCharacterData = &sCharacterData[depId];
    unit->pClassData = &sClassData[depId];
    unit->index = (s8)depId;
    unit->state = 0;
    unit->xPos = 4;
    unit->yPos = 5;
    unit->curHP = 20;
    unit->maxHP = 20;
    sUnitAllocated[depId] = 1;
    return unit;
}

static void test_disabled_build_grants_nobody(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasBigPersonality(moulder));
}

static void test_disabled_build_keeps_vanilla_ranges(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_MEND));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RECOVER));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_FORTIFY));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RESCUE));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_SILENCE));
    TEST_ASSERT_EQUAL_INT(15, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_LATONA));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_WARP));
}

static void test_disabled_build_default_catalog_is_empty(void)
{
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_GRANTS_COUNT);
}

static void test_default_catalog_preserves_target_avoid(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    actor.unit = *SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);
    target.unit = *SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE);
    target.unit.xPos++;
    target.battleAvoidRate = 25;
    ApplySkillInitiatorEffects(&actor, &target);
    TEST_ASSERT_EQUAL_INT(25, target.battleAvoidRate);
}

static void test_default_catalog_ignores_opponent_history(void)
{
    struct BattleUnit actor = {0};
    struct BattleUnit target = {0};

    actor.unit = *SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);
    target.unit = *SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE);
    target.battleCritRate = 25;
    SkillHistoryReset();
    TEST_ASSERT_FALSE(SkillUnitUsesOpponentHistory(&actor.unit));
    ApplySkillOpponentEffects(&actor, &target, TRUE);
    TEST_ASSERT_FALSE(SkillHistoryMatches(2, 0x82));
    SkillHistoryRecord(2, 0x82);
    ApplySkillOpponentEffects(&actor, &target, FALSE);
    TEST_ASSERT_EQUAL_INT(25, target.battleCritRate);
}

static void test_default_catalog_neither_grants_nor_uses_wait_defense(void)
{
    struct Unit * unit = SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);
    u32 state = unit->state;

    SkillOnUnitWait(unit);
    TEST_ASSERT_EQUAL_HEX32(state, unit->state);
    unit->state |= US_WAIT_DEFENSE;
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitDefenseBonus(unit));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitResistanceBonus(unit));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitWaitStrengthBonus(unit));
}

void setUp(void) {}
void tearDown(void) {}

int main(void)
{
    ResetWorld();
    UNITY_BEGIN();
    RUN_TEST(test_default_catalog_preserves_target_avoid);
    RUN_TEST(test_default_catalog_ignores_opponent_history);
    RUN_TEST(test_default_catalog_neither_grants_nor_uses_wait_defense);
    RUN_TEST(test_disabled_build_grants_nobody);
    RUN_TEST(test_disabled_build_keeps_vanilla_ranges);
    RUN_TEST(test_disabled_build_default_catalog_is_empty);
    return UNITY_END();
}
