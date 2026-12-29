#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

void setUp(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 13, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 4, 20, 20, 0);
}

void tearDown(void) {}

static void CheckAvoid(int id, int x, int y, const struct BattleUnit * other, int bonus)
{
    struct BattleUnit bu = {0};
    struct BattleUnit expected;

    bu.unit = sUnits[id];
    bu.unit.xPos = x;
    bu.unit.yPos = y;
    bu.hpInitial = bu.unit.curHP;
    bu.battleAvoidRate = 25;
    bu.battleHitRate = 80;
    bu.battleCritRate = 6;
    expected = bu;
    expected.battleAvoidRate += bonus;
    if (other)
        ApplySkillRawCritBonusWithOther(&bu, other);
    else
        ApplySkillRawCritBonus(&bu);
    TEST_ASSERT_EQUAL_MEMORY(&expected, &bu, sizeof(bu));
}

static void test_catalog_only_grants_seth_and_names_eirika_as_partner(void)
{
    TEST_ASSERT_EQUAL_INT(10, SKILL_CRIMSON_CHEER);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_CRIMSON_CHEER, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ADJACENCY_AVOID, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillAdjacencyEffects[0].partnerCharId);
    TEST_ASSERT_EQUAL_INT(10, sSkillAdjacencyEffects[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_both_roles_gain_only_avoid_in_battle_and_map_views(void)
{
    struct BattleUnit opponent = {0};

    opponent.unit = sUnits[0x82];
    CheckAvoid(1, 4, 4, NULL, 10);
    CheckAvoid(2, 4, 5, NULL, 10);
    CheckAvoid(1, 4, 4, &opponent, 10);
    CheckAvoid(2, 4, 5, &opponent, 10);
    CheckAvoid(0x82, 5, 4, NULL, 0);
    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    CheckAvoid(1, 4, 4, &opponent, 0);
    CheckAvoid(2, 4, 5, NULL, 0);
}

static void test_forecast_uses_projected_tile_and_preserves_state(void)
{
    struct BattleUnit opponent = {0};
    struct Unit before[3];
    u8 map[MAP_H][MAP_W];

    opponent.unit = sUnits[0x82];
    sUnits[1].xPos = 1;
    sUnits[1].state = US_HIDDEN;
    sMapRows[4][4] = 0;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    memcpy(before, sUnits, sizeof(before));
    memcpy(map, sMapRows, sizeof(map));
    CheckAvoid(1, 4, 4, &opponent, 10);
    CheckAvoid(1, 3, 4, &opponent, 0);
    CheckAvoid(1, 4, 3, &opponent, 0);
    CheckAvoid(1, 4, 4, &opponent, 10);
    TEST_ASSERT_EQUAL_MEMORY(before, sUnits, sizeof(before));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_projected_partner_replaces_the_hidden_active_unit(void)
{
    struct BattleUnit other = {0};

    sMapRows[5][4] = 0;
    sUnits[2].state = US_HIDDEN;
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    CheckAvoid(1, 4, 4, NULL, 10);
    other.unit = sUnits[2];
    other.unit.yPos = 6;
    CheckAvoid(1, 4, 4, &other, 0);
    other.unit.yPos = 5;
    CheckAvoid(1, 4, 4, &other, 10);
}

static void test_dead_rescued_absent_or_wrong_partner_does_not_qualify(void)
{
    static const u32 excluded[] = { US_RESCUED, US_DEAD, US_NOT_DEPLOYED, US_BIT16 };
    unsigned i;

    for (i = 0; i < ARRAY_COUNT(excluded); i++)
    {
        sUnits[2].state = excluded[i];
        CheckAvoid(1, 4, 4, NULL, 0);
        CheckAvoid(2, 4, 5, NULL, 0);
    }
    sUnits[2].state = US_UNSELECTABLE;
    CheckAvoid(1, 4, 4, NULL, 10);
    sUnits[2].curHP = 0;
    CheckAvoid(1, 4, 4, NULL, 0);
    CheckAvoid(2, 4, 5, NULL, 0);
    sUnits[2].curHP = 16;
    sCharacterData[2].number = CHARACTER_FRANZ;
    CheckAvoid(1, 4, 4, NULL, 0);
    sCharacterData[2].number = CHARACTER_EIRIKA;
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    CheckAvoid(1, 4, 4, NULL, 0);
    gBmMapUnit = NULL;
    CheckAvoid(1, 4, 4, NULL, 0);
}

static void test_fog_requires_a_matching_hidden_ally_and_unit_marker(void)
{
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 20, 20, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 16, 16, US_BIT9);
    gPlaySt.chapterVisionRange = 1;
    sMapRows[4][6] = 0;
    sHiddenRows[4][6] = HIDDEN_BIT_TRAP;
    CheckAvoid(0x82, 5, 4, NULL, 0);
    sHiddenRows[4][6] |= HIDDEN_BIT_UNIT;
    CheckAvoid(0x82, 5, 4, NULL, 10);
    sUnits[0x83].state = 0;
    CheckAvoid(0x82, 5, 4, NULL, 0);
    sUnits[0x83].state = US_BIT9;
    sUnits[0x83].xPos = 7;
    CheckAvoid(0x82, 5, 4, NULL, 0);
}

static void test_duplicate_grants_and_neighbors_apply_once_per_skill(void)
{
    const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, 3, 42 }, { SKILL_GRANT_CLASS, 7, 42 } };
    const struct SkillDef def = { 42, SKILL_EFFECT_ADJACENCY_AVOID, 0 };
    const struct SkillAdjacencyEffect effect = { 42, 13, 9 };
    const struct SkillAdjacencyContext ctx = { 1, 3, 7, 0, 0, FACTION_BLUE, 1 };
    const struct SkillAdjacencyNeighbor neighbors[] =
    {
        { 2, 9, 5, 0, 1, FACTION_BLUE, 0, 1 },
        { 3, 9, 5, 1, 0, FACTION_BLUE, 0, 1 },
    };
    struct SkillAdjacencyBonuses bonuses;

    SkillEvalAdjacencyBonuses(grants, 2, &def, 1, &effect, 1, &ctx, neighbors, 2, &bonuses);
    TEST_ASSERT_EQUAL_INT(13, bonuses.avoid);
    TEST_ASSERT_EQUAL_INT(0, bonuses.crit);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalAdjacencyRawCritBonus(grants, 2, &def, 1, &effect, 1, &ctx, neighbors, 2));
    SkillEvalAdjacencyBonuses(grants, 2, &def, 1, &effect, 1, &ctx, NULL, 2, &bonuses);
    TEST_ASSERT_EQUAL_INT(0, bonuses.avoid);
}

static void test_invalid_catalog_entries_are_rejected(void)
{
    struct SkillAdjacencyEffect effects[] = { { SKILL_CRIMSON_CHEER, 10, CHARACTER_EIRIKA },
        { SKILL_CRIMSON_CHEER, 3, CHARACTER_EIRIKA } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        NULL, 0, sSkillDefs, 1, NULL, 0, NULL, 0, effects, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        sSkillGrants, 1, sSkillDefs, 1, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidateCatalogWithAdjacency(
        sSkillGrants, 1, sSkillDefs, 1, NULL, 0, NULL, 0, effects, 2));
    effects[0].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacency(
        sSkillGrants, 1, sSkillDefs, 1, NULL, 0, NULL, 0, effects, 1));
    effects[0].bonus = 10;
    effects[0].partnerCharId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacency(
        sSkillGrants, 1, sSkillDefs, 1, NULL, 0, NULL, 0, effects, 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_catalog_only_grants_seth_and_names_eirika_as_partner);
    RUN_TEST(test_both_roles_gain_only_avoid_in_battle_and_map_views);
    RUN_TEST(test_forecast_uses_projected_tile_and_preserves_state);
    RUN_TEST(test_projected_partner_replaces_the_hidden_active_unit);
    RUN_TEST(test_dead_rescued_absent_or_wrong_partner_does_not_qualify);
    RUN_TEST(test_fog_requires_a_matching_hidden_ally_and_unit_marker);
    RUN_TEST(test_duplicate_grants_and_neighbors_apply_once_per_skill);
    RUN_TEST(test_invalid_catalog_entries_are_rejected);
    return UNITY_END();
}
