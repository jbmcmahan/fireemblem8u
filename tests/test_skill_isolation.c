#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_isolation.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "skill_grants_catalog_aspiring_hero.h"

void setUp(void) {}
void tearDown(void) {}

static struct SkillIsolationContext MakeCombatant(u16 depId, u16 charId, u16 classId, s16 x, s16 y, u8 state)
{
    struct SkillIsolationContext combatant;
    combatant.depId = depId;
    combatant.charId = charId;
    combatant.classId = classId;
    combatant.x = x;
    combatant.y = y;
    combatant.state = state;
    combatant.isValid = 1;
    return combatant;
}

static struct SkillIsolationNeighbor MakeNeighbor(u16 depId, u16 charId, u16 classId, s16 x, s16 y, u8 faction, u8 state)
{
    struct SkillIsolationNeighbor neighbor;
    neighbor.depId = depId;
    neighbor.charId = charId;
    neighbor.classId = classId;
    neighbor.x = x;
    neighbor.y = y;
    neighbor.faction = faction;
    neighbor.state = state;
    neighbor.isValid = 1;
    return neighbor;
}

static void EvalProduction(const struct SkillIsolationContext * combatant, const struct SkillIsolationContext * other, const struct SkillIsolationNeighbor * neighbors, s32 neighborCount, struct SkillIsolationDelta * out)
{
    SkillEvalIsolationDelta(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        combatant, other, neighbors, neighborCount, out);
}

static void test_isolated_holder_gets_hit_and_avoid_modifiers(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 99, 99 };

    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
}

static void test_isolated_non_holder_unchanged(void)
{
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 99, 99 };

    EvalProduction(&foe, &holder, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(0, delta.avoidDelta);
}

static void test_both_holders_evaluated_independently(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_ASPIRING_HERO },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, SKILL_ASPIRING_HERO },
    };
    struct SkillIsolationContext first = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext second = MakeCombatant(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 0, 0 };

    SkillEvalIsolationDelta(grants, 2, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT, &first, &second, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);

    SkillEvalIsolationDelta(grants, 2, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT, &second, &first, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
}

static void test_duplicate_character_and_class_grants_apply_once(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_ASPIRING_HERO },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, SKILL_ASPIRING_HERO },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_ASPIRING_HERO },
    };
    static const struct SkillIsolationEffect effects[] =
    {
        { SKILL_ASPIRING_HERO, 20, -10 },
        { SKILL_ASPIRING_HERO, 20, -10 },
    };
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 0, 0 };

    SkillEvalIsolationDelta(grants, 3, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, effects, 2, &holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
}

static void test_blocker_beside_holder_in_each_direction(void)
{
    static const s16 offsets[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationNeighbor blocker = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, (s16)(5 + offsets[i][0]), (s16)(5 + offsets[i][1]), 0, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationDelta delta = { 0, 0 };
        EvalProduction(&holder, &foe, &blocker, 1, &delta);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.hitDelta, "holder direction");
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.avoidDelta, "holder direction");
    }
}

static void test_blocker_beside_only_opponent(void)
{
    static const s16 offsets[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 6, 5, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationNeighbor blocker;
        struct SkillIsolationDelta delta = { 0, 0 };
        if (offsets[i][0] == -1 && offsets[i][1] == 0)
            continue;
        blocker = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, (s16)(6 + offsets[i][0]), (s16)(5 + offsets[i][1]), 0x80, SKILL_ROSTER_STATE_NONE);
        EvalProduction(&holder, &foe, &blocker, 1, &delta);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.hitDelta, "opponent direction");
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.avoidDelta, "opponent direction");
    }
}

static void test_diagonal_and_distance_two_do_not_block(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationNeighbor diagonal = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, 6, 6, 0, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationNeighbor distant = MakeNeighbor(3, CHARACTER_FRANZ, CLASS_PALADIN, 7, 5, 0, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 0, 0 };

    EvalProduction(&holder, &foe, &diagonal, 1, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
    EvalProduction(&holder, &foe, &distant, 1, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
}

static void test_combatants_in_neighbor_list_do_not_block(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationNeighbor neighbors[2];
    struct SkillIsolationDelta delta = { 0, 0 };

    neighbors[0] = MakeNeighbor(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 6, 0x80, SKILL_ROSTER_STATE_NONE);
    neighbors[1] = MakeNeighbor(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, 0, SKILL_ROSTER_STATE_NONE);
    EvalProduction(&holder, &foe, neighbors, 2, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
}

static void test_every_faction_blocks(void)
{
    static const u8 factions[] = { 0x00, 0x40, 0x80, 0xC0 };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationNeighbor blocker = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, factions[i], SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationDelta delta = { 0, 0 };
        EvalProduction(&holder, &foe, &blocker, 1, &delta);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.hitDelta, "faction");
    }
}

static void test_excluded_neighbors_do_not_block(void)
{
    static const u8 states[] =
    {
        SKILL_ROSTER_STATE_DEAD,
        SKILL_ROSTER_STATE_NOT_DEPLOYED,
        SKILL_ROSTER_STATE_RESCUED,
        SKILL_ROSTER_STATE_UNAVAILABLE,
    };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationNeighbor blocker = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 0, states[i]);
        struct SkillIsolationDelta delta = { 0, 0 };
        EvalProduction(&holder, &foe, &blocker, 1, &delta);
        TEST_ASSERT_EQUAL_INT_MESSAGE(20, delta.hitDelta, "excluded state");
        TEST_ASSERT_EQUAL_INT_MESSAGE(-10, delta.avoidDelta, "excluded state");
    }
}

static void test_invalid_neighbor_entries_do_not_block(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationNeighbor invalid = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 0, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 0, 0 };

    invalid.isValid = 0;
    EvalProduction(&holder, &foe, &invalid, 1, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    invalid.isValid = 1;
    invalid.depId = 0;
    EvalProduction(&holder, &foe, &invalid, 1, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    invalid.depId = 2;
    invalid.x = -1;
    EvalProduction(&holder, &foe, &invalid, 1, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
}

static void test_invalid_contexts_never_grant(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta;

    holder.isValid = 0;
    delta.hitDelta = 99; delta.avoidDelta = 99;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(0, delta.avoidDelta);

    holder.isValid = 1; holder.depId = 0;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    holder.depId = 1; holder.charId = 0;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    holder.charId = CHARACTER_EIRIKA; holder.x = -1;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    holder.x = 5; holder.state = SKILL_ROSTER_STATE_DEAD;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    holder.state = SKILL_ROSTER_STATE_NONE;
    EvalProduction(&holder, NULL, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    foe.depId = 1;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    foe.depId = 0x82; foe.y = -1;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    SkillEvalIsolationDelta(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT, &holder, &foe, NULL, 1, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);

    SkillEvalIsolationDelta(NULL, 0, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT, &holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    SkillEvalIsolationDelta(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, NULL, 0, sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT, &holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    SkillEvalIsolationDelta(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, NULL, 0, &holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
}

static void test_excluded_opponent_never_grants(void)
{
    static const u8 states[] =
    {
        SKILL_ROSTER_STATE_DEAD,
        SKILL_ROSTER_STATE_NOT_DEPLOYED,
        SKILL_ROSTER_STATE_RESCUED,
        SKILL_ROSTER_STATE_UNAVAILABLE,
    };
    s32 i;
    for (i = 0; i < 4; i++)
    {
        struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 4, 5, SKILL_ROSTER_STATE_NONE);
        struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 4, 7, states[i]);
        struct SkillIsolationDelta delta = { 99, 99 };
        EvalProduction(&holder, &foe, NULL, 0, &delta);
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.hitDelta, "excluded opponent");
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, delta.avoidDelta, "excluded opponent");
    }
}

static void test_same_tile_and_unresolved_ids_never_grant(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationDelta delta = { 99, 99 };
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(0, delta.avoidDelta);
    foe.y = 9;
    foe.depId = 0xFF;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    foe.depId = 0x82;
    holder.depId = 0xFF;
    EvalProduction(&holder, &foe, NULL, 0, &delta);
    TEST_ASSERT_EQUAL_INT(0, delta.hitDelta);
    holder.depId = 1;
    {
        struct SkillIsolationNeighbor unresolved = MakeNeighbor(0xFF, CHARACTER_SETH, CLASS_PALADIN, 6, 5, 0, SKILL_ROSTER_STATE_NONE);
        EvalProduction(&holder, &foe, &unresolved, 1, &delta);
        TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
        TEST_ASSERT_EQUAL_INT(-10, delta.avoidDelta);
    }
}

static void test_inputs_unchanged(void)
{
    struct SkillIsolationContext holder = MakeCombatant(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext foe = MakeCombatant(0x82, CHARACTER_LYON, CLASS_MAGE, 5, 9, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationContext holderBefore = holder;
    struct SkillIsolationContext foeBefore = foe;
    struct SkillIsolationNeighbor neighbor = MakeNeighbor(2, CHARACTER_SETH, CLASS_PALADIN, 6, 6, 0, SKILL_ROSTER_STATE_NONE);
    struct SkillIsolationNeighbor neighborBefore = neighbor;
    struct SkillIsolationDelta delta = { 0, 0 };

    EvalProduction(&holder, &foe, &neighbor, 1, &delta);
    TEST_ASSERT_EQUAL_INT(20, delta.hitDelta);
    TEST_ASSERT_EQUAL_INT(0, memcmp(&holder, &holderBefore, sizeof(holder)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(&foe, &foeBefore, sizeof(foe)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(&neighbor, &neighborBefore, sizeof(neighbor)));
}

static void test_production_catalog_validates_with_all_effect_tables(void)
{
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_ISOLATION_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_isolated_holder_gets_hit_and_avoid_modifiers);
    RUN_TEST(test_isolated_non_holder_unchanged);
    RUN_TEST(test_both_holders_evaluated_independently);
    RUN_TEST(test_duplicate_character_and_class_grants_apply_once);
    RUN_TEST(test_blocker_beside_holder_in_each_direction);
    RUN_TEST(test_blocker_beside_only_opponent);
    RUN_TEST(test_diagonal_and_distance_two_do_not_block);
    RUN_TEST(test_combatants_in_neighbor_list_do_not_block);
    RUN_TEST(test_every_faction_blocks);
    RUN_TEST(test_excluded_neighbors_do_not_block);
    RUN_TEST(test_invalid_neighbor_entries_do_not_block);
    RUN_TEST(test_invalid_contexts_never_grant);
    RUN_TEST(test_excluded_opponent_never_grants);
    RUN_TEST(test_same_tile_and_unresolved_ids_never_grant);
    RUN_TEST(test_inputs_unchanged);
    RUN_TEST(test_production_catalog_validates_with_all_effect_tables);
    return UNITY_END();
}
