#include "unity.h"
#include <string.h>
#include "constants/characters.h"

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct SkillDef sSavedDef;
static struct SkillGrant sSavedGrant;

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, US_HIDDEN);
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    gBmMapUnit[4][4] = 0;
    sSavedDef = sSkillDefs[0];
    sSavedGrant = sSkillGrants[0];
}

void tearDown(void)
{
    sSkillDefs[0] = sSavedDef;
    sSkillGrants[0] = sSavedGrant;
}

static void test_convoy_selected_holder_can_open_supply_after_moving(void)
{
    struct Unit before;
    struct Vec2 origin;

    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_CONVOY, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_CONVOY_ACCESS, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(1, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CLASS, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CLASS_PALADIN, sSkillGrants[0].ownerId);

    gActiveUnitMoveOrigin.x = 1;
    gActiveUnitMoveOrigin.y = 2;
    gActiveUnit->items[0] = 0x0C00 | ITEM_SWORD_IRON;
    before = *gActiveUnit;
    origin = gActiveUnitMoveOrigin;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    TEST_ASSERT_EQUAL_MEMORY(&before, gActiveUnit, sizeof(before));
    TEST_ASSERT_EQUAL_MEMORY(&origin, &gActiveUnitMoveOrigin, sizeof(origin));
    TEST_ASSERT_EQUAL_INT(0, gBmMapUnit[4][4]);
}

static void test_convoy_class_grant_does_not_spread_to_allies(void)
{
    sCharacterData[1].number = CHARACTER_FRANZ;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    SetupUnit(2, CHARACTER_SETH, CLASS_CAVALIER, 4, 5, 30, 30, 0);
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
}

static void test_convoy_rejects_invalid_or_unselected_deployment(void)
{
    struct Unit copy = *gActiveUnit;

    TEST_ASSERT_FALSE(SkillUnitHasConvoy(NULL));
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(&copy));
    gActiveUnit = &copy;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(&copy));
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 2;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    gActiveUnitId = 1;
    gActiveUnit->xPos = MAP_W;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    gActiveUnit->xPos = 4;
    sUnitAllocated[1] = FALSE;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
}

static void test_convoy_rejects_blocked_units_and_contexts(void)
{
    const u32 blocked[] = { US_DEAD, US_NOT_DEPLOYED, US_RESCUED, US_UNSELECTABLE };
    unsigned i;

    for (i = 0; i < sizeof(blocked) / sizeof(blocked[0]); ++i)
    {
        gActiveUnit->state = blocked[i];
        TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    }
    gActiveUnit->state = 0;
    gActiveUnit->curHP = 0;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    gActiveUnit->curHP = 1;
    TEST_ASSERT_TRUE(SkillUnitHasConvoy(gActiveUnit));
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    gBmSt.gameStateBits = BM_FLAG_PREPSCREEN;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    gBmSt.gameStateBits = 0;
    gPlaySt.faction = FACTION_RED;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    gPlaySt.faction = FACTION_BLUE;
    SetupUnit(130, CHARACTER_ONEILL, CLASS_PALADIN, 5, 5, 30, 30, 0);
    gActiveUnit = &sUnits[130];
    gActiveUnitId = 130;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
}

static void test_convoy_fails_closed_on_bad_catalog_and_phantom(void)
{
    sSkillDefs[0].bonus = 2;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    sSkillDefs[0] = sSavedDef;
    sSkillGrants[0].skillId = 0;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
    sSkillGrants[0] = sSavedGrant;
    sSkillGrants[0].ownerId = CLASS_PHANTOM;
    sClassData[1].number = CLASS_PHANTOM;
    TEST_ASSERT_FALSE(SkillUnitHasConvoy(gActiveUnit));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_convoy_selected_holder_can_open_supply_after_moving);
    RUN_TEST(test_convoy_class_grant_does_not_spread_to_allies);
    RUN_TEST(test_convoy_rejects_invalid_or_unselected_deployment);
    RUN_TEST(test_convoy_rejects_blocked_units_and_contexts);
    RUN_TEST(test_convoy_fails_closed_on_bad_catalog_and_phantom);
    return UNITY_END();
}
