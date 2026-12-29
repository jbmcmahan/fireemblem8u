// Host tests for the Big Personality adapter in src/bmskills.c, compiled
// against the opt-in skill_grants_catalog_big_personality.h catalog (Moulder
// grant). Item range and magic-reach sources are stubbed so the effective
// range math can be checked directly: Heal/Mend/Recover extend 1 -> 2,
// Physic/Fortify extend GetUnitMagBy2Range -> GetUnitMagBy2Range + 1, and
// every other item keeps its vanilla range.
#define BIG_PERSONALITY_TEST_HACK

#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"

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

// Stand-ins for the item data and unit power lookups that feed the adapter.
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
    // Vanilla encoded max ranges for the staff ids under test.
    sItemMaxRangeValues[ITEM_STAFF_HEAL] = 1;
    sItemMaxRangeValues[ITEM_STAFF_MEND] = 1;
    sItemMaxRangeValues[ITEM_STAFF_RECOVER] = 1;
    sItemMaxRangeValues[ITEM_STAFF_WARP] = 1;
    sItemMaxRangeValues[ITEM_STAFF_RESTORE] = 1;
    sItemMaxRangeValues[ITEM_STAFF_SILENCE] = 1;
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

static void test_moulder_owns_big_personality(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasBigPersonality(moulder));
}

static void test_non_holders_do_not_own_big_personality(void)
{
    struct Unit * eirika = SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);
    struct Unit * seth = SetupUnit(2, CHARACTER_SETH, CLASS_PALADIN);
    struct Unit * orphan = &sUnits[3];

    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasBigPersonality(eirika));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasBigPersonality(seth));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasBigPersonality(NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasBigPersonality(orphan));
}

static void test_stale_g_active_unit_does_not_change_result(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);
    struct Unit * eirika = SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);

    // A stale gActiveUnit pointing at a non-holder must not leak into the
    // explicit-unit query.
    gActiveUnit = eirika;
    gActiveUnitId = 2;

    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasBigPersonality(moulder));
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_HEAL));
}

static void test_heal_mend_recover_reach_two_for_holder(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_MEND));
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RECOVER));
}

static void test_heal_mend_recover_reach_one_without_holder(void)
{
    struct Unit * eirika = SetupUnit(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);

    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_MEND));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_RECOVER));
}

static void test_durability_bits_do_not_change_effect(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    // 0x014B is Heal with a used-durability byte in the high half; the
    // adapter must mask to the item id before the eligibility check.
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, 0x014B));
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, 0x0200 | ITEM_STAFF_MEND));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD), 0x014B));
}

static void test_physic_and_fortify_extend_magic_reach(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);
    struct Unit * eirika = SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);

    // Base reach (Power 8 -> magic reach 5).
    sMagBy2RangeValue = 5;
    TEST_ASSERT_EQUAL_INT(6, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(6, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_FORTIFY));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_FORTIFY));

    // Base reach 6 (Power 12).
    sMagBy2RangeValue = 6;
    TEST_ASSERT_EQUAL_INT(7, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(7, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_FORTIFY));
    TEST_ASSERT_EQUAL_INT(6, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_PHYSIC));

    // Base reach 7 (Power 14): the bonus applies after the usual minimum.
    sMagBy2RangeValue = 7;
    TEST_ASSERT_EQUAL_INT(8, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(8, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_FORTIFY));
    TEST_ASSERT_EQUAL_INT(7, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_PHYSIC));
}

static void test_unaffected_items_keep_vanilla_range(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);
    struct Unit * eirika = SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD);

    sMagBy2RangeValue = 5;
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RESCUE));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_RESCUE));
    TEST_ASSERT_EQUAL_INT(15, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_LATONA));
    TEST_ASSERT_EQUAL_INT(15, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_LATONA));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_SILENCE));
    TEST_ASSERT_EQUAL_INT(5, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_SILENCE));

    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_WARP));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(eirika, ITEM_STAFF_WARP));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RESTORE));

    sItemMaxRangeValues[0x80] = 3;
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(moulder, 0x80));
    TEST_ASSERT_EQUAL_INT(1, SkillStaffEffectiveMaxRange(eirika, 0x80));
}

static void test_mixed_heal_and_rescue_inventory(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    sMagBy2RangeValue = 6;
    TEST_ASSERT_EQUAL_INT(2, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(6, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RESCUE));
}

static void test_mixed_physic_and_rescue_inventory(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);

    sMagBy2RangeValue = 6;
    TEST_ASSERT_EQUAL_INT(7, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_PHYSIC));
    TEST_ASSERT_EQUAL_INT(6, SkillStaffEffectiveMaxRange(moulder, ITEM_STAFF_RESCUE));
}

static void test_empty_and_missing_inputs_are_inert(void)
{
    struct Unit * moulder = SetupUnit(1, CHARACTER_MOULDER, CLASS_MONK);
    struct Unit * orphan = &sUnits[10];

    TEST_ASSERT_EQUAL_INT(0, SkillStaffEffectiveMaxRange(moulder, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillStaffEffectiveMaxRange(NULL, ITEM_STAFF_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillStaffEffectiveMaxRange(orphan, ITEM_STAFF_HEAL));
}

void setUp(void) {}
void tearDown(void) {}

int main(void)
{
    ResetWorld();
    UNITY_BEGIN();
    RUN_TEST(test_moulder_owns_big_personality);
    RUN_TEST(test_non_holders_do_not_own_big_personality);
    RUN_TEST(test_stale_g_active_unit_does_not_change_result);
    RUN_TEST(test_heal_mend_recover_reach_two_for_holder);
    RUN_TEST(test_heal_mend_recover_reach_one_without_holder);
    RUN_TEST(test_durability_bits_do_not_change_effect);
    RUN_TEST(test_physic_and_fortify_extend_magic_reach);
    RUN_TEST(test_unaffected_items_keep_vanilla_range);
    RUN_TEST(test_mixed_heal_and_rescue_inventory);
    RUN_TEST(test_mixed_physic_and_rescue_inventory);
    RUN_TEST(test_empty_and_missing_inputs_are_inert);
    return UNITY_END();
}