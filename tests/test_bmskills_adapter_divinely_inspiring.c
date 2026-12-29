#include "unity.h"
#include <string.h>

#include "../src/bmskills.c"
#include "fixtures/skill_adapter.h"

static struct BattleUnit MakeUnit(int id, short attack, short defense)
{
    struct BattleUnit bu = {0};

    bu.unit = sUnits[id];
    bu.battleAttack = attack;
    bu.battleDefense = defense;
    bu.battleHitRate = 80;
    bu.battleAvoidRate = 25;
    bu.battleCritRate = 6;
    bu.hpInitial = bu.unit.curHP;
    bu.canCounter = 1;
    return bu;
}

static void CheckCombatant(const struct BattleUnit * bu, short attack, short defense)
{
    TEST_ASSERT_EQUAL_INT(attack, bu->battleAttack);
    TEST_ASSERT_EQUAL_INT(defense, bu->battleDefense);
    TEST_ASSERT_EQUAL_INT(80, bu->battleHitRate);
    TEST_ASSERT_EQUAL_INT(25, bu->battleAvoidRate);
    TEST_ASSERT_EQUAL_INT(6, bu->battleCritRate);
}

static void ApplyAndCheck(int firstId, int secondId, short firstAttack, short firstDefense, short secondAttack, short secondDefense)
{
    struct BattleUnit first = MakeUnit(firstId, 20, 10);
    struct BattleUnit second = MakeUnit(secondId, 20, 10);

    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, firstAttack, firstDefense);
    CheckCombatant(&second, secondAttack, secondDefense);
}

static void SetupBasic(void)
{
    ResetWorld();
    SetupUnit(1, CHARACTER_SETH, CLASS_PALADIN, 4, 4, 30, 30, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 16, 16, 0);
    SetupUnit(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, 20, 20, 0);
}

void setUp(void)
{
    SetupBasic();
}

void tearDown(void) {}

static void test_catalog_grants_only_eirika_by_character(void)
{
    TEST_ASSERT_EQUAL_INT(12, SKILL_DIVINELY_INSPIRING);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_AURA_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_DIVINELY_INSPIRING, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ADJACENT_AURA, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(0, sSkillDefs[0].bonus);
    TEST_ASSERT_EQUAL_INT(SKILL_DIVINELY_INSPIRING, sSkillAuraEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(3, sSkillAuraEffects[0].attackBonus);
    TEST_ASSERT_EQUAL_INT(1, sSkillAuraEffects[0].defenseBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuardsAndAura(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, NULL, 0,
        sSkillAuraEffects, SKILL_CATALOG_AURA_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalogWithPairGuards(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT, NULL, 0));
}

static void test_both_roles_gain_aura_from_adjacent_holder(void)
{
    ApplyAndCheck(1, 0x82, 23, 11, 20, 10);
    ApplyAndCheck(0x82, 1, 20, 10, 23, 11);
}

static void test_non_seth_recipient_and_class_alone(void)
{
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 4, 20, 20, 0);
    ApplyAndCheck(3, 0x82, 23, 11, 20, 10);
    SetupUnit(3, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 4, 5, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_self_and_opposing_holder_do_not_grant(void)
{
    ApplyAndCheck(2, 0x82, 20, 10, 20, 10);
    SetupUnit(0x82, CHARACTER_EIRIKA, CLASS_MAGE, 5, 5, 20, 20, 0);
    ApplyAndCheck(2, 0x82, 20, 10, 20, 10);
}

static void test_second_holder_grants_to_first_holder_in_either_role(void)
{
    SetupUnit(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 4, 16, 16, 0);
    ApplyAndCheck(2, 0x82, 23, 11, 20, 10);
    ApplyAndCheck(0x82, 2, 20, 10, 23, 11);
    ApplyAndCheck(3, 0x82, 23, 11, 20, 10);
}

static void test_adjacency_boundaries(void)
{
    struct BattleUnit first;
    struct BattleUnit second;

    first = MakeUnit(1, 20, 10);
    first.unit.xPos = 4;
    first.unit.yPos = 5;
    second = MakeUnit(0x82, 20, 10);
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 20, 10);
    CheckCombatant(&second, 20, 10);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 6, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
    first = MakeUnit(1, 20, 10);
    first.unit.xPos = -1;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 20, 10);
}

static void test_zero_hp_and_excluded_holders_do_not_grant(void)
{
    static const u32 excluded[] = { US_RESCUED, US_DEAD, US_NOT_DEPLOYED, US_BIT16 };
    unsigned i;

    for (i = 0; i < ARRAY_COUNT(excluded); i++)
    {
        sUnits[2].state = excluded[i];
        ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
    }
    sUnits[2].state = 0;
    sUnits[2].curHP = 0;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
    sUnits[2].curHP = 16;
    sUnits[1].curHP = 0;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
    sUnits[1].curHP = 30;
    sUnits[0x82].curHP = 0;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_acted_units_remain_eligible(void)
{
    sUnits[2].state = US_UNSELECTABLE | US_HAS_MOVED;
    sUnits[1].state = US_UNSELECTABLE | US_HAS_MOVED;
    ApplyAndCheck(1, 0x82, 23, 11, 20, 10);
}

static void test_unit_unable_to_counter_still_gets_defense(void)
{
    struct BattleUnit first = MakeUnit(1, 20, 10);
    struct BattleUnit second = MakeUnit(0x82, 20, 10);

    first.canCounter = 0;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 23, 11);
    CheckCombatant(&second, 20, 10);
}

static void test_forecast_uses_projected_position_and_preserves_state(void)
{
    struct Unit before[3];
    u8 map[MAP_H][MAP_W];
    struct BattleUnit first;
    struct BattleUnit second;

    sUnits[1].xPos = 1;
    sUnits[1].state = US_HIDDEN;
    sMapRows[4][4] = 0;
    gActiveUnit = &sUnits[1];
    gActiveUnitId = 1;
    memcpy(before, sUnits, sizeof(before));
    memcpy(map, sMapRows, sizeof(map));
    first = MakeUnit(1, 20, 10);
    first.unit.xPos = 4;
    first.unit.yPos = 4;
    second = MakeUnit(0x82, 20, 10);
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 23, 11);
    first = MakeUnit(1, 20, 10);
    first.unit.xPos = 3;
    first.unit.yPos = 4;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 20, 10);
    TEST_ASSERT_EQUAL_MEMORY(before, sUnits, sizeof(before));
    TEST_ASSERT_EQUAL_MEMORY(map, sMapRows, sizeof(map));
}

static void test_stale_map_occupancy_does_not_grant(void)
{
    sMapRows[5][4] = 0x82;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
    sMapRows[5][4] = 2;
    sUnits[2].xPos = 6;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_red_ids_can_receive_and_source(void)
{
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, 16, 16, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1, 16, 16, 0);
    ApplyAndCheck(0x82, 1, 23, 11, 20, 10);
}

static void test_fog_requires_matching_hidden_ally_and_marker(void)
{
    SetupUnit(0x82, CHARACTER_SETH, CLASS_PALADIN, 5, 4, 20, 20, 0);
    SetupUnit(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1, 16, 16, 0);
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 4, 16, 16, US_BIT9);
    gPlaySt.chapterVisionRange = 1;
    sMapRows[4][6] = 0;
    sHiddenRows[4][6] = HIDDEN_BIT_TRAP;
    ApplyAndCheck(0x82, 1, 20, 10, 20, 10);
    sHiddenRows[4][6] |= HIDDEN_BIT_UNIT;
    ApplyAndCheck(0x82, 1, 23, 11, 20, 10);
    sUnits[0x83].state = 0;
    ApplyAndCheck(0x82, 1, 20, 10, 20, 10);
    sUnits[0x83].state = US_BIT9;
    sUnits[0x83].xPos = 7;
    ApplyAndCheck(0x82, 1, 20, 10, 20, 10);
}

static void test_link_arena_and_invalid_combatants_are_excluded(void)
{
    struct BattleUnit first = MakeUnit(1, 20, 10);
    struct BattleUnit second = MakeUnit(0x82, 20, 10);

    gBmSt.gameStateBits = BM_FLAG_LINKARENA;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 20, 10);
    gBmSt.gameStateBits = 0;
    ApplySkillDivinelyInspiring(NULL, &second);
    ApplySkillDivinelyInspiring(&first, NULL);
    ApplySkillDivinelyInspiring(&first, &first);
    CheckCombatant(&first, 20, 10);
    second.unit.pClassData = NULL;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 20, 10);
}

static void test_repeat_previews_are_identical(void)
{
    int i;

    for (i = 0; i < 3; i++)
        ApplyAndCheck(1, 0x82, 23, 11, 20, 10);
    TEST_ASSERT_EQUAL_INT(30, sUnits[1].curHP);
    TEST_ASSERT_EQUAL_INT(20, sUnits[0x82].curHP);
}

static void test_pure_evaluator_duplicates_class_grants_and_boundaries(void)
{
    static const struct SkillDef defs[] = { { 42, SKILL_EFFECT_ADJACENT_AURA, 0 } };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 2, 42 },
        { SKILL_GRANT_CLASS, 7, 42 },
    };
    static const struct SkillAuraEffect effects[] = { { 42, 4, 2 } };
    static const struct SkillAdjacencyNeighbor neighbors[] =
    {
        { 2, 2, 7, 4, 5, FACTION_BLUE, 0, 1 },
        { 3, 2, 7, 5, 4, FACTION_BLUE, 0, 1 },
    };
    struct SkillAdjacencyContext ctx = { 1, 1, 5, 4, 4, FACTION_BLUE, 1 };
    struct SkillAuraDelta delta;

    SkillEvalAuraDelta(grants, 2, defs, 1, effects, 1, &ctx, neighbors, 2, 0x82, &delta);
    TEST_ASSERT_EQUAL_INT(4, delta.attack);
    TEST_ASSERT_EQUAL_INT(2, delta.defense);
    SkillEvalAuraDelta(grants, 2, defs, 1, effects, 1, &ctx, neighbors, 1, 0x82, &delta);
    TEST_ASSERT_EQUAL_INT(4, delta.attack);
    SkillEvalAuraDelta(grants, 2, defs, 1, effects, 1, &ctx, neighbors, 2, 2, &delta);
    TEST_ASSERT_EQUAL_INT(4, delta.attack);
    SkillEvalAuraDelta(grants, 2, defs, 1, effects, 1, &ctx, neighbors, 2, 0x82, NULL);
    SkillEvalAuraDelta(NULL, 0, defs, 1, effects, 1, &ctx, neighbors, 2, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);
    TEST_ASSERT_EQUAL_INT(0, delta.defense);
}

static void test_pure_evaluator_rejects_excluded_opponent_and_far_neighbors(void)
{
    static const struct SkillDef defs[] = { { 42, SKILL_EFFECT_ADJACENT_AURA, 0 } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, 2, 42 } };
    static const struct SkillAuraEffect effects[] = { { 42, 4, 2 } };
    struct SkillAdjacencyContext ctx = { 1, 1, 5, 4, 4, FACTION_BLUE, 1 };
    struct SkillAuraDelta delta;

    const struct SkillAdjacencyNeighbor excluded[] =
    {
        { 2, 2, 7, 4, 5, FACTION_BLUE, SKILL_ROSTER_STATE_RESCUED, 1 },
    };
    SkillEvalAuraDelta(grants, 1, defs, 1, effects, 1, &ctx, excluded, 1, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);

    const struct SkillAdjacencyNeighbor opponent[] =
    {
        { 0x82, 2, 7, 4, 5, FACTION_BLUE, 0, 1 },
    };
    SkillEvalAuraDelta(grants, 1, defs, 1, effects, 1, &ctx, opponent, 1, 0x82, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);

    const struct SkillAdjacencyNeighbor enemy[] =
    {
        { 0x82, 2, 7, 4, 5, FACTION_RED, 0, 1 },
    };
    SkillEvalAuraDelta(grants, 1, defs, 1, effects, 1, &ctx, enemy, 1, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);

    const struct SkillAdjacencyNeighbor diagonal[] =
    {
        { 2, 2, 7, 5, 5, FACTION_BLUE, 0, 1 },
    };
    SkillEvalAuraDelta(grants, 1, defs, 1, effects, 1, &ctx, diagonal, 1, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);
}

static void test_pure_evaluator_two_effects_are_table_driven(void)
{
    static const struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_ADJACENT_AURA, 0 },
        { 43, SKILL_EFFECT_ADJACENT_AURA, 0 },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 2, 42 },
        { SKILL_GRANT_CHARACTER, 9, 43 },
    };
    static const struct SkillAuraEffect effects[] =
    {
        { 42, 4, 2 },
        { 43, 1, 3 },
    };
    static const struct SkillAdjacencyNeighbor neighbors[] =
    {
        { 2, 2, 7, 4, 5, FACTION_BLUE, 0, 1 },
        { 3, 9, 7, 5, 4, FACTION_BLUE, 0, 1 },
    };
    struct SkillAdjacencyContext ctx = { 1, 1, 5, 4, 4, FACTION_BLUE, 1 };
    struct SkillAuraDelta delta;

    SkillEvalAuraDelta(grants, 2, defs, 2, effects, 2, &ctx, neighbors, 2, 0, &delta);
    TEST_ASSERT_EQUAL_INT(5, delta.attack);
    TEST_ASSERT_EQUAL_INT(5, delta.defense);
    SkillEvalAuraDelta(grants, 2, defs, 2, effects, 1, &ctx, neighbors, 2, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.attack);
    TEST_ASSERT_EQUAL_INT(0, delta.defense);
}

static void test_aura_catalog_validation_rejects_bad_configurations(void)
{
    static const struct SkillDef good[] = { { 42, SKILL_EFFECT_ADJACENT_AURA, 0 } };
    static const struct SkillDef bonusDef[] = { { 42, SKILL_EFFECT_ADJACENT_AURA, 1 } };
    static const struct SkillDef wrongKind[] = { { 42, SKILL_EFFECT_ADJACENCY_AVOID, 0 } };
    static const struct SkillDef dupDefs[] =
    {
        { 42, SKILL_EFFECT_ADJACENT_AURA, 0 },
        { 42, SKILL_EFFECT_ADJACENT_AURA, 0 },
    };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, 2, 42 } };
    static const struct SkillAuraEffect goodEffect[] = { { 42, 3, 1 } };
    static const struct SkillAuraEffect zeroAttack[] = { { 42, 0, 1 } };
    static const struct SkillAuraEffect zeroDefense[] = { { 42, 3, 0 } };
    static const struct SkillAuraEffect dupEffects[] =
    {
        { 42, 3, 1 },
        { 42, 2, 1 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateAuraEffects(grants, 1, good, 1, goodEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateAuraEffects(grants, 1, good, 1, zeroAttack, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateAuraEffects(grants, 1, good, 1, zeroDefense, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateAuraEffects(grants, 1, bonusDef, 1, goodEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateAuraEffects(grants, 1, wrongKind, 1, goodEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidateAuraEffects(grants, 1, good, 1, dupEffects, 2));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateAuraEffects(grants, 1, dupDefs, 2, goodEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateAuraEffects(NULL, 0, good, 1, goodEffect, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateAuraEffects(grants, 1, good, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateAuraEffects(grants, 1, good, 1, goodEffect, -1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateAuraEffects(NULL, 0, NULL, 0, NULL, 0));
}

static void test_stone_cannot_receive_attack_but_still_receives_defense(void)
{
    struct BattleUnit first = MakeUnit(1, 0, 10);
    struct BattleUnit second = MakeUnit(0x82, 20, 0);

    first.weapon = ITEM_MONSTER_STONE | 0x0500;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 0, 11);
    CheckCombatant(&second, 20, 0);
}

static void test_ordinary_zero_attack_gets_aura(void)
{
    struct BattleUnit first = MakeUnit(1, 0, 10);
    struct BattleUnit second = MakeUnit(0x82, 20, 0);

    first.weapon = ITEM_SWORD_IRON | 0x0500;
    ApplySkillDivinelyInspiring(&first, &second);
    CheckCombatant(&first, 3, 11);
}

static void test_holder_without_class_does_not_grant(void)
{
    sUnits[2].pClassData = NULL;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_holder_with_class_none_does_not_grant(void)
{
    sClassData[2].number = CLASS_NONE;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_inactive_hidden_holder_with_stale_occupancy_does_not_grant(void)
{
    sUnits[2].state = US_HIDDEN;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_active_hidden_holder_with_conflicting_occupancy_does_not_grant(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sUnits[2].state = US_HIDDEN;
    SetupUnit(3, CHARACTER_FRANZ, CLASS_CAVALIER, 4, 5, 20, 20, 0);
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_active_hidden_holder_without_map_occupancy_cannot_grant(void)
{
    gActiveUnit = &sUnits[2];
    gActiveUnitId = 2;
    sUnits[2].state = US_HIDDEN;
    sMapRows[5][4] = 0;
    ApplyAndCheck(1, 0x82, 20, 10, 20, 10);
}

static void test_simultaneous_aura_both_sides(void)
{
    SetupUnit(0x83, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, 16, 16, 0);
    ApplyAndCheck(1, 0x82, 23, 11, 23, 11);
    ApplyAndCheck(0x82, 1, 23, 11, 23, 11);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_stone_cannot_receive_attack_but_still_receives_defense);
    RUN_TEST(test_ordinary_zero_attack_gets_aura);
    RUN_TEST(test_holder_without_class_does_not_grant);
    RUN_TEST(test_holder_with_class_none_does_not_grant);
    RUN_TEST(test_inactive_hidden_holder_with_stale_occupancy_does_not_grant);
    RUN_TEST(test_active_hidden_holder_with_conflicting_occupancy_does_not_grant);
    RUN_TEST(test_active_hidden_holder_without_map_occupancy_cannot_grant);
    RUN_TEST(test_simultaneous_aura_both_sides);

    RUN_TEST(test_catalog_grants_only_eirika_by_character);
    RUN_TEST(test_both_roles_gain_aura_from_adjacent_holder);
    RUN_TEST(test_non_seth_recipient_and_class_alone);
    RUN_TEST(test_self_and_opposing_holder_do_not_grant);
    RUN_TEST(test_second_holder_grants_to_first_holder_in_either_role);
    RUN_TEST(test_adjacency_boundaries);
    RUN_TEST(test_zero_hp_and_excluded_holders_do_not_grant);
    RUN_TEST(test_acted_units_remain_eligible);
    RUN_TEST(test_unit_unable_to_counter_still_gets_defense);
    RUN_TEST(test_forecast_uses_projected_position_and_preserves_state);
    RUN_TEST(test_stale_map_occupancy_does_not_grant);
    RUN_TEST(test_red_ids_can_receive_and_source);
    RUN_TEST(test_fog_requires_matching_hidden_ally_and_marker);
    RUN_TEST(test_link_arena_and_invalid_combatants_are_excluded);
    RUN_TEST(test_repeat_previews_are_identical);
    RUN_TEST(test_pure_evaluator_duplicates_class_grants_and_boundaries);
    RUN_TEST(test_pure_evaluator_rejects_excluded_opponent_and_far_neighbors);
    RUN_TEST(test_pure_evaluator_two_effects_are_table_driven);
    RUN_TEST(test_aura_catalog_validation_rejects_bad_configurations);
    return UNITY_END();
}
