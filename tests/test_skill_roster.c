// Host tests for skill ownership (SkillUnitHasSkill) and the pure roster
// builder (SkillBuildRoster), plus an end-to-end pass into
// SkillResolvePhaseHealing and SkillEvalRawCritBonus. The ally heal
// exists only in synthetic fixtures: registry-only, no crit definition.
#include "unity.h"
#include <string.h>

#include "prelude.h"
#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_roster.h"
#include "engine_mechanics/skill_phase.h"
#include "engine_mechanics/skill_target.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "fixtures/skill_grants_catalog_ally_heal.h"
#include "fixtures/skill_grants_catalog_mixed.h"
#include "skill_grants_catalog_seth.h"

void setUp(void) {}
void tearDown(void) {}

#define SENTINEL 0xBEEF
#define FACTION_BLUE_TEST 0x00
#define FACTION_RED_TEST 0x80

static struct SkillRosterUnit unit(int depId, int charId, int classId,
                                   int faction, int x, int y, int cur, int max,
                                   int state)
{
    struct SkillRosterUnit u;
    u.depId = (u16)depId;
    u.charId = (u16)charId;
    u.classId = (u16)classId;
    u.x = (s16)x;
    u.y = (s16)y;
    u.currentHp = (s16)cur;
    u.effectiveMaxHp = (s16)max;
    u.faction = (u8)faction;
    u.state = (u8)state;
    u.isValid = 1;
    return u;
}

static void seed_buffers(struct SkillTargetCandidate * roster, s32 rosterCap,
                         u16 * owners, s32 ownerCap, s32 * rosterCount, s32 * ownerCount)
{
    s32 i;
    for (i = 0; i < rosterCap; i++)
    {
        roster[i].depId = SENTINEL;
        roster[i].x = SENTINEL;
        roster[i].y = SENTINEL;
        roster[i].currentHp = SENTINEL;
        roster[i].effectiveMaxHp = SENTINEL;
        roster[i].excluded = 0xAA;
    }
    for (i = 0; i < ownerCap; i++)
        owners[i] = SENTINEL;
    *rosterCount = 99;
    *ownerCount = 99;
}

static void check_roster_untouched(const struct SkillTargetCandidate * roster, s32 rosterCap)
{
    s32 i;
    for (i = 0; i < rosterCap; i++)
    {
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, roster[i].depId, "roster depId");
        TEST_ASSERT_EQUAL_INT_MESSAGE((s16)SENTINEL, roster[i].x, "roster x");
        TEST_ASSERT_EQUAL_INT_MESSAGE((s16)SENTINEL, roster[i].currentHp, "roster currentHp");
        TEST_ASSERT_EQUAL_INT_MESSAGE(0xAA, roster[i].excluded, "roster excluded");
    }
}

static void check_owners_untouched(const u16 * owners, s32 ownerCap)
{
    s32 i;
    for (i = 0; i < ownerCap; i++)
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, owners[i], "owner");
}

static void check_buffers_untouched(const struct SkillTargetCandidate * roster, s32 rosterCap,
                                    const u16 * owners, s32 ownerCap,
                                    s32 rosterCount, s32 ownerCount)
{
    TEST_ASSERT_EQUAL_INT(0, rosterCount);
    TEST_ASSERT_EQUAL_INT(0, ownerCount);
    check_roster_untouched(roster, rosterCap);
    check_owners_untouched(owners, ownerCap);
}

// Field-by-field comparison: struct padding bytes are unspecified and
// must never be compared (they can differ between two valid outputs).
static void assert_candidates_equal(const struct SkillTargetCandidate * a,
                                    const struct SkillTargetCandidate * b, s32 count)
{
    s32 i;
    for (i = 0; i < count; i++)
    {
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(a[i].depId, b[i].depId, "depId");
        TEST_ASSERT_EQUAL_INT_MESSAGE(a[i].x, b[i].x, "x");
        TEST_ASSERT_EQUAL_INT_MESSAGE(a[i].y, b[i].y, "y");
        TEST_ASSERT_EQUAL_INT_MESSAGE(a[i].currentHp, b[i].currentHp, "currentHp");
        TEST_ASSERT_EQUAL_INT_MESSAGE(a[i].effectiveMaxHp, b[i].effectiveMaxHp, "effectiveMaxHp");
        TEST_ASSERT_EQUAL_INT_MESSAGE(a[i].excluded, b[i].excluded, "excluded");
    }
}

static void assert_owners_equal(const u16 * a, const u16 * b, s32 count)
{
    s32 i;
    for (i = 0; i < count; i++)
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(a[i], b[i], "owner");
}

// ---------------------------------------------------------------------------
// Ownership
// ---------------------------------------------------------------------------

static void test_character_only_ownership(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, SKILL_ALLY_HEAL));
}

static void test_class_only_ownership(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_FRANZ, CLASS_CLERIC, SKILL_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_FRANZ, CLASS_PALADIN, SKILL_ALLY_HEAL));
}

static void test_duplicate_character_and_class_ownership_counts_once(void)
{
    // Eirika the Cleric matches both grants; the query is a boolean.
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_EIRIKA, CLASS_CLERIC, SKILL_ALLY_HEAL));
}

static void test_missing_ownership_and_empty_catalogs(void)
{
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, SKILL_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 99)); // wrong skill
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, 0)); // absence sentinel
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(NULL, 0,
        CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sFixtureAllyHealGrants, 0, CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(NULL, 2,
        CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_ALLY_HEAL));
}

static void test_ownership_independent_of_activation_condition(void)
{
    // Blood Fury is wounded-gated for crit, but ownership needs no HP at
    // all: Seth owns it at full HP even though the evaluator gives 0.
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    static const struct SkillDef defs[] = {
        { SKILL_BLOOD_FURY, SKILL_EFFECT_RAW_CRIT },
    };
    static const struct SkillCritEffect crit[] = {
        { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED },
    };
    struct SkillCritContext full;
    full.charId = CHARACTER_SETH;
    full.classId = CLASS_PALADIN;
    full.currentHp = 30;
    full.effectiveMaxHp = 30;

    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(grants, 1, CHARACTER_SETH, CLASS_PALADIN, SKILL_BLOOD_FURY));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(grants, 1, defs, 1, crit, 1, &full, NULL));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, SKILL_BLOOD_FURY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_BLOOD_FURY));
}

static void test_ally_heal_fixture_catalog_is_valid(void)
{
    // Registry-only ally heal: no crit definition, yet the catalog
    // validates and grants resolve by ownership alone.
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        sFixtureAllyHealDefs, SKILL_FIXTURE_ALLY_HEAL_DEFS_COUNT,
        sFixtureAllyHealCritEffects, SKILL_FIXTURE_ALLY_HEAL_CRIT_COUNT));
    TEST_ASSERT_EQUAL_INT(1, SKILL_FIXTURE_ALLY_HEAL_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_FIXTURE_ALLY_HEAL_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_PHASE_HEAL, sFixtureAllyHealDefs[0].effectKind);
}

static void test_unknown_grant_source_ignored_for_ownership(void)
{
    static const struct SkillGrant grants[] = {
        { 99, CHARACTER_SETH, SKILL_ALLY_HEAL },
    };
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        grants, 1, CHARACTER_SETH, CLASS_PALADIN, SKILL_ALLY_HEAL));
}

// ---------------------------------------------------------------------------
// Roster: eligibility
// ---------------------------------------------------------------------------

static void test_healthy_and_wounded_medics_are_owners(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 11, 28, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[3];
    u16 owners[3];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 3, owners, 3, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 3, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 3, &rosterCount, owners, 3, &ownerCount));
    TEST_ASSERT_EQUAL_INT(3, rosterCount);
    TEST_ASSERT_EQUAL_INT(2, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(1, owners[0]);
    TEST_ASSERT_EQUAL_UINT16(2, owners[1]);
    // Wounded medic stays in the roster as a possible recipient.
    TEST_ASSERT_EQUAL_UINT16(2, roster[1].depId);
    TEST_ASSERT_EQUAL_INT(11, roster[1].currentHp);
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_EXCL_NONE, roster[1].excluded);
}

static void test_dead_rescued_undeployed_and_unavailable_excluded(void)
{
    static const int states[] = {
        SKILL_ROSTER_STATE_DEAD,
        SKILL_ROSTER_STATE_RESCUED,
        SKILL_ROSTER_STATE_NOT_DEPLOYED,
        SKILL_ROSTER_STATE_UNAVAILABLE,
        SKILL_ROSTER_STATE_DEAD | SKILL_ROSTER_STATE_RESCUED,
    };
    int i;

    for (i = 0; i < 5; i++)
    {
        struct SkillRosterUnit units[] = {
            unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, states[i]),
        };
        struct SkillTargetCandidate roster[1];
        u16 owners[1];
        s32 rosterCount, ownerCount;
        seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
        TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
            units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
            SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, rosterCount, "state");
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, ownerCount, "state");
    }
}

static void test_invalid_units_excluded(void)
{
    struct SkillRosterUnit units[5];
    struct SkillTargetCandidate roster[5];
    u16 owners[5];
    s32 rosterCount, ownerCount;

    units[0] = unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE);
    units[0].isValid = 0; // no character data
    units[1] = unit(0, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE);
    units[2] = unit(3, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 0, 30, SKILL_ROSTER_STATE_NONE);
    units[3] = unit(4, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 10, 0, SKILL_ROSTER_STATE_NONE);
    units[4] = unit(5, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, -1, 30, SKILL_ROSTER_STATE_NONE);

    seed_buffers(roster, 5, owners, 5, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 5, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 5, &rosterCount, owners, 5, &ownerCount));
    TEST_ASSERT_EQUAL_INT(0, rosterCount);
    TEST_ASSERT_EQUAL_INT(0, ownerCount);
}

static void test_active_faction_filtering(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(0x81, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_RED_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(1, rosterCount);
    TEST_ASSERT_EQUAL_INT(1, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(1, roster[0].depId);

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_RED_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(1, rosterCount);
    TEST_ASSERT_EQUAL_INT(1, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(0x81, roster[0].depId);
}

static void test_multiple_deployments_sharing_character_or_class(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 5, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 4, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(4, CHARACTER_GILLIAM, CLASS_CLERIC, FACTION_BLUE_TEST, 4, 3, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[4];
    u16 owners[4];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 4, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 4, &rosterCount, owners, 4, &ownerCount));
    TEST_ASSERT_EQUAL_INT(4, rosterCount);
    TEST_ASSERT_EQUAL_INT(4, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(1, owners[0]);
    TEST_ASSERT_EQUAL_UINT16(2, owners[1]);
    TEST_ASSERT_EQUAL_UINT16(3, owners[2]);
    TEST_ASSERT_EQUAL_UINT16(4, owners[3]);
}

static void test_high_bit_dep_ids_preserved_and_sorted_unsigned(void)
{
    struct SkillRosterUnit units[] = {
        unit(0x81, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_RED_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(0x02, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_RED_TEST, 5, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(0x82, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_RED_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[3];
    u16 owners[3];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 3, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_RED_TEST, roster, 3, &rosterCount, owners, 3, &ownerCount));
    TEST_ASSERT_EQUAL_INT(3, rosterCount);
    TEST_ASSERT_EQUAL_INT(3, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(0x02, roster[0].depId);
    TEST_ASSERT_EQUAL_UINT16(0x81, roster[1].depId);
    TEST_ASSERT_EQUAL_UINT16(0x82, roster[2].depId);
    TEST_ASSERT_EQUAL_UINT16(0x02, owners[0]);
    TEST_ASSERT_EQUAL_UINT16(0x81, owners[1]);
    TEST_ASSERT_EQUAL_UINT16(0x82, owners[2]);
}

static void test_empty_roster_and_no_eligible_owners(void)
{
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 2, owners, 2, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        NULL, 0, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(0, rosterCount);
    TEST_ASSERT_EQUAL_INT(0, ownerCount);

    {
        struct SkillRosterUnit units[] = {
            unit(1, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
        };
        TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
            units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
            SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
        TEST_ASSERT_EQUAL_INT(1, rosterCount);
        TEST_ASSERT_EQUAL_INT(0, ownerCount);
    }
}

static void test_current_hp_above_effective_max_is_clamped(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 33, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[1];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
    TEST_ASSERT_EQUAL_INT(1, rosterCount);
    TEST_ASSERT_EQUAL_INT(30, roster[0].currentHp);
    TEST_ASSERT_EQUAL_INT(30, roster[0].effectiveMaxHp);
}

static void test_identical_duplicate_dep_id_collapses(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(1, rosterCount);
    TEST_ASSERT_EQUAL_INT(1, ownerCount);
}

static void test_conflicting_duplicate_dep_id_is_atomic_failure(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 2, owners, 2, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_ROSTER_CONFLICT, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    check_buffers_untouched(roster, 2, owners, 2, rosterCount, ownerCount);
}

// ---------------------------------------------------------------------------
// Capacities, ordering, purity
// ---------------------------------------------------------------------------

static void test_exact_capacities_and_insufficient_capacity(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[2];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    // Exact: roster 2, owners 1.
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 1, &ownerCount));
    TEST_ASSERT_EQUAL_INT(2, rosterCount);
    TEST_ASSERT_EQUAL_INT(1, ownerCount);

    // One roster slot short: nothing published.
    seed_buffers(roster, 2, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_NO_CAPACITY, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 2, owners, 1, rosterCount, ownerCount);

    // One owner slot short (capacity 0 with a NULL buffer is a valid
    // spelling of insufficient capacity, not an invalid argument).
    seed_buffers(roster, 2, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_NO_CAPACITY, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, NULL, 0, &ownerCount));
    check_buffers_untouched(roster, 2, owners, 1, rosterCount, ownerCount);
}

static void test_input_order_independence(void)
{
    struct SkillRosterUnit forward[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 11, 28, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
        unit(0x81, CHARACTER_SETH, CLASS_PALADIN, FACTION_RED_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillRosterUnit reversed[] = {
        forward[3], forward[2], forward[1], forward[0],
    };
    struct SkillTargetCandidate rosterA[4], rosterB[4];
    u16 ownersA[4], ownersB[4];
    s32 rcA, ocA, rcB, ocB;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        forward, 4, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, rosterA, 4, &rcA, ownersA, 4, &ocA));
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        reversed, 4, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, rosterB, 4, &rcB, ownersB, 4, &ocB));
    TEST_ASSERT_EQUAL_INT(rcA, rcB);
    TEST_ASSERT_EQUAL_INT(ocA, ocB);
    assert_candidates_equal(rosterA, rosterB, rcA);
    assert_owners_equal(ownersA, ownersB, ocA);
}

static void test_inputs_unchanged_on_success_and_failure(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillRosterUnit before[2];
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    s32 rosterCount, ownerCount;

    memcpy(before, units, sizeof(units));
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(0, memcmp(before, units, sizeof(units)));

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_NO_CAPACITY, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(0, memcmp(before, units, sizeof(units)));
}

static void test_invalid_arguments_rejected(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[1];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    // Each case is seeded and asserted immediately, so a stale count or
    // a published buffer cannot be masked by a later call.
    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        NULL, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, -1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, NULL, 1, SKILL_ALLY_HEAL, FACTION_BLUE_TEST,
        roster, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        0, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, NULL, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, -1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, -1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);
}

static void test_null_roster_count_clears_owner_count(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[1];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, NULL, owners, 1, &ownerCount));
    TEST_ASSERT_EQUAL_INT(0, ownerCount);
    check_roster_untouched(roster, 1);
    check_owners_untouched(owners, 1);
}

static void test_null_owner_count_clears_roster_count(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[1];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, NULL));
    TEST_ASSERT_EQUAL_INT(0, rosterCount);
    check_roster_untouched(roster, 1);
    check_owners_untouched(owners, 1);
}

static void test_both_count_pointers_null(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[1];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRoster(
        units, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, NULL, owners, 1, NULL));
    check_roster_untouched(roster, 1);
    check_owners_untouched(owners, 1);
}

static void test_insufficient_capacity_is_atomic(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 2, owners, 2, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_NO_CAPACITY, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 2, &ownerCount));
    check_buffers_untouched(roster, 2, owners, 2, rosterCount, ownerCount);

    seed_buffers(roster, 2, owners, 2, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_NO_CAPACITY, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 2, owners, 2, rosterCount, ownerCount);
}

static void fill_from_array(s32 index, struct SkillRosterUnit * out, void * context)
{
    *out = ((const struct SkillRosterUnit *)context)[index];
}

static void test_build_from_source_matches_array_builder(void)
{
    struct SkillRosterUnit units[] = {
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 11, 28, SKILL_ROSTER_STATE_NONE),
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate rosterA[3], rosterB[3];
    u16 ownersA[3], ownersB[3];
    s32 rcA, ocA, rcB, ocB;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 3, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, rosterA, 3, &rcA, ownersA, 3, &ocA));
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRosterFromSource(
        fill_from_array, units, 3, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, rosterB, 3, &rcB, ownersB, 3, &ocB));
    TEST_ASSERT_EQUAL_INT(rcA, rcB);
    TEST_ASSERT_EQUAL_INT(ocA, ocB);
    assert_candidates_equal(rosterA, rosterB, rcA);
    assert_owners_equal(ownersA, ownersB, ocA);
}

static void test_build_from_source_null_fill_rejected(void)
{
    struct SkillTargetCandidate roster[1];
    u16 owners[1];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 1, owners, 1, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_INVALID_ARG, SkillBuildRosterFromSource(
        NULL, NULL, 1, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 1, &rosterCount, owners, 1, &ownerCount));
    check_buffers_untouched(roster, 1, owners, 1, rosterCount, ownerCount);
}

// ---------------------------------------------------------------------------
// Snapshot-read budget: instrumented fill counts callback invocations of
// the production SkillBuildRosterFromSource. FE8 deployment slots are
// unique and ascending, so the builder's highest-seen-depId fast path
// must keep ascending-unique input at two reads per row; arbitrary-order
// input keeps correctness without a read-count guarantee.
// ---------------------------------------------------------------------------

struct InstrumentedSource
{
    const struct SkillRosterUnit * units;
    s32 fillCalls;
};

static void instrumented_fill(s32 index, struct SkillRosterUnit * out, void * context)
{
    struct InstrumentedSource * src = (struct InstrumentedSource *)context;
    src->fillCalls++;
    *out = src->units[index];
}

static s32 run_instrumented(const struct SkillRosterUnit * units, s32 unitCount,
                            struct SkillTargetCandidate * roster, s32 rosterCap,
                            u16 * owners, s32 ownerCap,
                            s32 * rosterCount, s32 * ownerCount,
                            s32 * fillCalls)
{
    struct InstrumentedSource src;
    enum SkillRosterResult r;

    src.units = units;
    src.fillCalls = 0;
    r = SkillBuildRosterFromSource(
        instrumented_fill, &src, unitCount,
        sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST,
        roster, rosterCap, rosterCount, owners, ownerCap, ownerCount);
    *fillCalls = src.fillCalls;
    return r;
}

// Fills count[n] valid ascending units starting at firstDepId. medic != 0
// makes every unit an ally-heal owner (class grant), medic == 0 makes
// every unit a plain paladin (no owner).
static void fill_ascending(struct SkillRosterUnit * units, s32 count,
                           u16 firstDepId, int medic)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        units[i] = unit((int)firstDepId + i,
                        medic ? CHARACTER_EIRIKA : CHARACTER_SETH,
                        medic ? CLASS_CLERIC : CLASS_PALADIN,
                        FACTION_BLUE_TEST, 2 + i % 10, 3, 30, 30,
                        SKILL_ROSTER_STATE_NONE);
    }
}

static void test_snapshot_reads_linear_for_62_ascending_units(void)
{
    // Case 1: 62 unique ascending depIds, exactly the FE8 blue shape.
    // Two reads per input row (one per pass) and no backward scans.
    static struct SkillRosterUnit units[62];
    struct SkillTargetCandidate roster[62];
    u16 owners[62];
    s32 rosterCount, ownerCount, fillCalls;

    fill_ascending(units, 62, 1, 0);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 62, roster, 62, owners, 62, &rosterCount, &ownerCount, &fillCalls));
    TEST_ASSERT_EQUAL_INT(62, rosterCount);
    TEST_ASSERT_EQUAL_INT(0, ownerCount);
    TEST_ASSERT_EQUAL_INT_MESSAGE(124, fillCalls, "two reads per row");
}

static void test_snapshot_reads_linear_with_excluded_slots(void)
{
    // Case 2: ascending depIds with invalid, dead, rescued and off-faction
    // slots interleaved. Excluded rows never trigger a scan either.
    static struct SkillRosterUnit units[62];
    struct SkillTargetCandidate roster[62];
    u16 owners[62];
    s32 rosterCount, ownerCount, fillCalls;
    s32 i;

    fill_ascending(units, 62, 1, 1);
    for (i = 0; i < 62; i += 7)
        units[i].isValid = 0;
    for (i = 1; i < 62; i += 11)
        units[i].state = SKILL_ROSTER_STATE_DEAD;
    for (i = 3; i < 62; i += 13)
        units[i].state = SKILL_ROSTER_STATE_RESCUED;
    for (i = 5; i < 62; i += 17)
        units[i].faction = FACTION_RED_TEST;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 62, roster, 62, owners, 62, &rosterCount, &ownerCount, &fillCalls));
    TEST_ASSERT_TRUE_MESSAGE(rosterCount > 0 && rosterCount < 62, "some excluded");
    TEST_ASSERT_EQUAL_INT(rosterCount, ownerCount);
    TEST_ASSERT_EQUAL_INT_MESSAGE(124, fillCalls, "two reads per row");
    // Output stays sorted by unsigned depId; depIds 1 (invalid), 2 (dead)
    // are excluded, so 3 is the first row.
    TEST_ASSERT_EQUAL_UINT16(3, roster[0].depId);
}

static void test_snapshot_reads_linear_without_owners(void)
{
    // Case 3: ascending roster where nobody owns the skill.
    static struct SkillRosterUnit units[62];
    struct SkillTargetCandidate roster[62];
    u16 owners[62];
    s32 rosterCount, ownerCount, fillCalls;

    fill_ascending(units, 62, 1, 0);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 62, roster, 62, owners, 62, &rosterCount, &ownerCount, &fillCalls));
    TEST_ASSERT_EQUAL_INT(62, rosterCount);
    TEST_ASSERT_EQUAL_INT(0, ownerCount);
    TEST_ASSERT_EQUAL_INT_MESSAGE(124, fillCalls, "two reads per row");
}

static void test_snapshot_reads_linear_when_all_own(void)
{
    // Case 4: ascending roster where every unit owns the skill.
    static struct SkillRosterUnit units[62];
    struct SkillTargetCandidate roster[62];
    u16 owners[62];
    s32 rosterCount, ownerCount, fillCalls;

    fill_ascending(units, 62, 1, 1);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 62, roster, 62, owners, 62, &rosterCount, &ownerCount, &fillCalls));
    TEST_ASSERT_EQUAL_INT(62, rosterCount);
    TEST_ASSERT_EQUAL_INT(62, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(62, owners[61]);
    TEST_ASSERT_EQUAL_INT_MESSAGE(124, fillCalls, "two reads per row");
}

static void test_snapshot_descending_order_correct_and_deterministic(void)
{
    // Case 5: descending depIds take the generic duplicate-scan path (no
    // read-count guarantee), but the output must still be correct,
    // ascending, and deterministic across runs.
    static struct SkillRosterUnit units[62];
    struct SkillTargetCandidate rosterA[62], rosterB[62];
    u16 ownersA[62], ownersB[62];
    s32 rcA, ocA, rcB, ocB, fillCallsA, fillCallsB;
    s32 i;

    for (i = 0; i < 62; i++)
        units[i] = unit(62 - i, CHARACTER_EIRIKA, CLASS_CLERIC,
                        FACTION_BLUE_TEST, 2, 3, 30, 30, SKILL_ROSTER_STATE_NONE);

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 62, rosterA, 62, ownersA, 62, &rcA, &ocA, &fillCallsA));
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 62, rosterB, 62, ownersB, 62, &rcB, &ocB, &fillCallsB));
    TEST_ASSERT_EQUAL_INT(62, rcA);
    TEST_ASSERT_EQUAL_INT(62, ocA);
    TEST_ASSERT_EQUAL_INT(rcA, rcB);
    TEST_ASSERT_EQUAL_INT(ocA, ocB);
    assert_candidates_equal(rosterA, rosterB, rcA);
    assert_owners_equal(ownersA, ownersB, ocA);
    TEST_ASSERT_EQUAL_UINT16(1, rosterA[0].depId);
    TEST_ASSERT_EQUAL_UINT16(62, rosterA[61].depId);
}

static void test_snapshot_partially_unsorted_correct(void)
{
    // Case 6: partially unsorted input, including the review sequence
    // [1, 5, 3, 5]: after the max has passed 5, the second 5 and the
    // repeated 3 must still be detected as duplicates of earlier rows.
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 1, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(5, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 3, 1, 13, 30, SKILL_ROSTER_STATE_NONE),
        unit(5, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 2, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 3, 1, 13, 30, SKILL_ROSTER_STATE_NONE),
        unit(4, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[7];
    u16 owners[7];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 7, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 7, &rosterCount, owners, 7, &ownerCount));
    TEST_ASSERT_EQUAL_INT(5, rosterCount); // 5 and 3 each collapse to one row
    TEST_ASSERT_EQUAL_INT(4, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(1, roster[0].depId);
    TEST_ASSERT_EQUAL_UINT16(2, roster[1].depId);
    TEST_ASSERT_EQUAL_UINT16(3, roster[2].depId);
    TEST_ASSERT_EQUAL_UINT16(4, roster[3].depId);
    TEST_ASSERT_EQUAL_UINT16(5, roster[4].depId);
    TEST_ASSERT_EQUAL_UINT16(1, owners[0]);
    TEST_ASSERT_EQUAL_UINT16(2, owners[1]);
    TEST_ASSERT_EQUAL_UINT16(3, owners[2]);
    TEST_ASSERT_EQUAL_UINT16(5, owners[3]);
}

static void test_snapshot_identical_duplicates_separated_collapse(void)
{
    // Case 7: identical duplicate rows separated by unrelated entries.
    struct SkillRosterUnit units[] = {
        unit(9, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 1, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 2, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(9, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 1, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(7, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 3, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 2, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[5];
    u16 owners[5];
    s32 rosterCount, ownerCount;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 5, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 5, &rosterCount, owners, 5, &ownerCount));
    TEST_ASSERT_EQUAL_INT(3, rosterCount);
    TEST_ASSERT_EQUAL_INT(3, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(2, roster[0].depId);
    TEST_ASSERT_EQUAL_UINT16(7, roster[1].depId);
    TEST_ASSERT_EQUAL_UINT16(9, roster[2].depId);
}

static void test_snapshot_conflicting_duplicates_separated_atomic(void)
{
    // Case 8: conflicting duplicate rows separated by unrelated entries
    // are still rejected, publishing nothing.
    struct SkillRosterUnit units[] = {
        unit(9, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 1, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 2, 1, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(9, CHARACTER_EIRIKA, CLASS_CLERIC, FACTION_BLUE_TEST, 1, 1, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[3];
    u16 owners[3];
    s32 rosterCount, ownerCount;

    seed_buffers(roster, 3, owners, 3, &rosterCount, &ownerCount);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_ROSTER_CONFLICT, SkillBuildRoster(
        units, 3, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 3, &rosterCount, owners, 3, &ownerCount));
    check_buffers_untouched(roster, 3, owners, 3, rosterCount, ownerCount);
}

static void test_snapshot_high_bit_ids_ascending_linear(void)
{
    // Case 9: high-bit depIds in ascending unsigned order (red-faction
    // range 0x8101..): unsigned comparison must not read these as
    // negative and rescan.
    static struct SkillRosterUnit units[40];
    struct SkillTargetCandidate roster[40];
    u16 owners[40];
    s32 rosterCount, ownerCount, fillCalls;
    s32 i;

    for (i = 0; i < 40; i++)
        units[i] = unit(0x8101 + i, CHARACTER_EIRIKA, CLASS_CLERIC,
                        FACTION_RED_TEST, 2, 3, 30, 30, SKILL_ROSTER_STATE_NONE);

    {
        struct InstrumentedSource src;
        src.units = units;
        src.fillCalls = 0;
        TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRosterFromSource(
            instrumented_fill, &src, 40,
            sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
            SKILL_ALLY_HEAL, FACTION_RED_TEST,
            roster, 40, &rosterCount, owners, 40, &ownerCount));
        fillCalls = src.fillCalls;
    }
    TEST_ASSERT_EQUAL_INT(40, rosterCount);
    TEST_ASSERT_EQUAL_INT(40, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(0x8101, roster[0].depId);
    TEST_ASSERT_EQUAL_UINT16(0x8128, roster[39].depId);
    TEST_ASSERT_EQUAL_INT_MESSAGE(80, fillCalls, "two reads per row");
}

static void test_snapshot_larger_than_native_factions(void)
{
    // Case 10: 100 unique ascending units, larger than any native FE8
    // faction (blue caps at 62). The pure builder has no slot limit.
    static struct SkillRosterUnit units[100];
    struct SkillTargetCandidate roster[100];
    u16 owners[100];
    s32 rosterCount, ownerCount, fillCalls;

    fill_ascending(units, 100, 1, 1);
    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, run_instrumented(
        units, 100, roster, 100, owners, 100, &rosterCount, &ownerCount, &fillCalls));
    TEST_ASSERT_EQUAL_INT(100, rosterCount);
    TEST_ASSERT_EQUAL_INT(100, ownerCount);
    TEST_ASSERT_EQUAL_UINT16(100, owners[99]);
    TEST_ASSERT_EQUAL_INT_MESSAGE(200, fillCalls, "two reads per row");
}

// ---------------------------------------------------------------------------
// End to end: ownership -> roster -> phase healing -> Blood Fury
// ---------------------------------------------------------------------------

static void test_end_to_end_full_heal_removes_blood_fury(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 28, 28, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[3];
    u16 owners[3];
    struct SkillPhaseOffer scratch[3];
    struct SkillPhaseChange rows[3];
    struct SkillPhaseConfig config;
    s32 rosterCount, ownerCount, count;
    enum SkillPhaseResult r;

    // Ownership first, from the single mixed catalog that the roster
    // builder and the crit evaluator both consume: both medics hold
    // The ally heal (registry entry, no crit definition), Seth does not.
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_MIXED_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        CHARACTER_FRANZ, CLASS_CLERIC, SKILL_MIXED_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        CHARACTER_SETH, CLASS_PALADIN, SKILL_MIXED_ALLY_HEAL));

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 3, sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        SKILL_MIXED_ALLY_HEAL, FACTION_BLUE_TEST, roster, 3, &rosterCount, owners, 3, &ownerCount));
    TEST_ASSERT_EQUAL_INT(3, rosterCount);
    TEST_ASSERT_EQUAL_INT(2, ownerCount);

    config.rangeMin = 1;
    config.rangeMax = 5;
    config.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    config.combinePolicy = SKILL_PHASE_COMBINE_SUM;
    config.healAmount = 10;
    config.targetMode = SKILL_PHASE_TARGET_SINGLE;
    config.healMode = SKILL_PHASE_HEAL_FLAT;
    config.healPercent = 0;

    r = SkillResolvePhaseHealing(&config, owners, ownerCount, roster, rosterCount,
                                 scratch, 3, rows, 3, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    TEST_ASSERT_EQUAL_UINT16(3, rows[0].depId);
    TEST_ASSERT_EQUAL_INT(17, rows[0].delta); // 10+10 capped at missing 17

    {
        // Seth at full HP after the heal: Blood Fury is off. Evaluated
        // from the same mixed catalog as the roster above.
        struct SkillCritContext ctx;
        ctx.charId = CHARACTER_SETH;
        ctx.classId = CLASS_PALADIN;
        ctx.currentHp = (s8)(13 + rows[0].delta);
        ctx.effectiveMaxHp = 30;
        TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
            sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
            sMixedDefs, SKILL_MIXED_DEFS_COUNT,
            sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &ctx, NULL));
    }
}

static void test_end_to_end_partial_heal_preserves_blood_fury(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 3, 2, 30, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 28, 28, SKILL_ROSTER_STATE_NONE),
        unit(3, CHARACTER_SETH, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 13, 30, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[3];
    u16 owners[3];
    struct SkillPhaseOffer scratch[3];
    struct SkillPhaseChange rows[3];
    struct SkillPhaseConfig config;
    s32 rosterCount, ownerCount, count;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 3, sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        SKILL_MIXED_ALLY_HEAL, FACTION_BLUE_TEST, roster, 3, &rosterCount, owners, 3, &ownerCount));

    config.rangeMin = 1;
    config.rangeMax = 5;
    config.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    config.combinePolicy = SKILL_PHASE_COMBINE_HIGHEST; // one offer of 10 wins
    config.healAmount = 10;
    config.targetMode = SKILL_PHASE_TARGET_SINGLE;
    config.healMode = SKILL_PHASE_HEAL_FLAT;
    config.healPercent = 0;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, SkillResolvePhaseHealing(
        &config, owners, ownerCount, roster, rosterCount, scratch, 3, rows, 3, &count));
    TEST_ASSERT_EQUAL_INT(1, count);
    TEST_ASSERT_EQUAL_UINT16(3, rows[0].depId);
    TEST_ASSERT_EQUAL_INT(10, rows[0].delta);

    {
        // Same mixed catalog as the roster: Seth is still wounded at
        // 23/30, so Blood Fury still applies.
        struct SkillCritContext ctx;
        ctx.charId = CHARACTER_SETH;
        ctx.classId = CLASS_PALADIN;
        ctx.currentHp = (s8)(13 + rows[0].delta); // 23/30, still wounded
        ctx.effectiveMaxHp = 30;
        TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
            sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
            sMixedDefs, SKILL_MIXED_DEFS_COUNT,
            sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &ctx, NULL));
    }
}

static void test_end_to_end_wounded_medics_heal_one_another(void)
{
    struct SkillRosterUnit units[] = {
        unit(1, CHARACTER_EIRIKA, CLASS_PALADIN, FACTION_BLUE_TEST, 4, 2, 12, 30, SKILL_ROSTER_STATE_NONE),
        unit(2, CHARACTER_FRANZ, CLASS_CLERIC, FACTION_BLUE_TEST, 5, 2, 11, 25, SKILL_ROSTER_STATE_NONE),
    };
    struct SkillTargetCandidate roster[2];
    u16 owners[2];
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    struct SkillPhaseConfig config;
    s32 rosterCount, ownerCount, count;

    TEST_ASSERT_EQUAL_INT(SKILL_ROSTER_OK, SkillBuildRoster(
        units, 2, sFixtureAllyHealGrants, SKILL_FIXTURE_ALLY_HEAL_GRANTS_COUNT,
        SKILL_ALLY_HEAL, FACTION_BLUE_TEST, roster, 2, &rosterCount, owners, 2, &ownerCount));
    TEST_ASSERT_EQUAL_INT(2, rosterCount);
    TEST_ASSERT_EQUAL_INT(2, ownerCount);

    config.rangeMin = 1;
    config.rangeMax = 5;
    config.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    config.combinePolicy = SKILL_PHASE_COMBINE_SUM;
    config.healAmount = 20;
    config.targetMode = SKILL_PHASE_TARGET_SINGLE;
    config.healMode = SKILL_PHASE_HEAL_FLAT;
    config.healPercent = 0;

    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, SkillResolvePhaseHealing(
        &config, owners, ownerCount, roster, rosterCount, scratch, 2, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(2, count);
    TEST_ASSERT_EQUAL_UINT16(1, rows[0].depId);
    TEST_ASSERT_EQUAL_INT(18, rows[0].delta);
    TEST_ASSERT_EQUAL_UINT16(2, rows[1].depId);
    TEST_ASSERT_EQUAL_INT(14, rows[1].delta);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_character_only_ownership);
    RUN_TEST(test_class_only_ownership);
    RUN_TEST(test_duplicate_character_and_class_ownership_counts_once);
    RUN_TEST(test_missing_ownership_and_empty_catalogs);
    RUN_TEST(test_ownership_independent_of_activation_condition);
    RUN_TEST(test_ally_heal_fixture_catalog_is_valid);
    RUN_TEST(test_unknown_grant_source_ignored_for_ownership);
    RUN_TEST(test_healthy_and_wounded_medics_are_owners);
    RUN_TEST(test_dead_rescued_undeployed_and_unavailable_excluded);
    RUN_TEST(test_invalid_units_excluded);
    RUN_TEST(test_active_faction_filtering);
    RUN_TEST(test_multiple_deployments_sharing_character_or_class);
    RUN_TEST(test_high_bit_dep_ids_preserved_and_sorted_unsigned);
    RUN_TEST(test_empty_roster_and_no_eligible_owners);
    RUN_TEST(test_current_hp_above_effective_max_is_clamped);
    RUN_TEST(test_identical_duplicate_dep_id_collapses);
    RUN_TEST(test_conflicting_duplicate_dep_id_is_atomic_failure);
    RUN_TEST(test_exact_capacities_and_insufficient_capacity);
    RUN_TEST(test_input_order_independence);
    RUN_TEST(test_inputs_unchanged_on_success_and_failure);
    RUN_TEST(test_invalid_arguments_rejected);
    RUN_TEST(test_null_roster_count_clears_owner_count);
    RUN_TEST(test_null_owner_count_clears_roster_count);
    RUN_TEST(test_both_count_pointers_null);
    RUN_TEST(test_insufficient_capacity_is_atomic);
    RUN_TEST(test_build_from_source_matches_array_builder);
    RUN_TEST(test_build_from_source_null_fill_rejected);
    RUN_TEST(test_snapshot_reads_linear_for_62_ascending_units);
    RUN_TEST(test_snapshot_reads_linear_with_excluded_slots);
    RUN_TEST(test_snapshot_reads_linear_without_owners);
    RUN_TEST(test_snapshot_reads_linear_when_all_own);
    RUN_TEST(test_snapshot_descending_order_correct_and_deterministic);
    RUN_TEST(test_snapshot_partially_unsorted_correct);
    RUN_TEST(test_snapshot_identical_duplicates_separated_collapse);
    RUN_TEST(test_snapshot_conflicting_duplicates_separated_atomic);
    RUN_TEST(test_snapshot_high_bit_ids_ascending_linear);
    RUN_TEST(test_snapshot_larger_than_native_factions);
    RUN_TEST(test_end_to_end_full_heal_removes_blood_fury);
    RUN_TEST(test_end_to_end_partial_heal_preserves_blood_fury);
    RUN_TEST(test_end_to_end_wounded_medics_heal_one_another);
    return UNITY_END();
}
