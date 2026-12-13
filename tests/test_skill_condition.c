// Host tests for the pure skill-condition engine module and the FE8 catalog
// headers. Compiles with make test against src/engine_mechanics/skill_condition.c.
#include "unity.h"

#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "skill_grants_catalog_seth.h"
#include "fixtures/skill_grants_catalog_duplicate.h"
#include "fixtures/skill_grants_catalog_invalid.h"

void setUp(void) {}
void tearDown(void) {}

static struct SkillCritContext ctx(int charId, int classId, int hp, int maxHp)
{
    struct SkillCritContext c;
    c.charId = charId;
    c.classId = classId;
    c.currentHp = hp;
    c.effectiveMaxHp = maxHp;
    return c;
}

// ---------------------------------------------------------------------------
// Condition and scoring (Seth catalog: Blood Fury, wounded, +10)
// ---------------------------------------------------------------------------

static void test_injured_gets_bonus(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL));
}

static void test_full_hp_gets_nothing(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL));
}

static void test_ko_hp_gets_nothing(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 0, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL));
}

static void test_one_below_max_triggers(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 29, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL));
}

static void test_non_assignee_gets_nothing(void)
{
    struct SkillCritContext c = ctx(CHARACTER_EIRIKA, CLASS_PALADIN, 5, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL));
}

static void test_personal_and_class_grant_applies_once(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sFixtureDupGrants, SKILL_FIXTURE_DUP_GRANTS_COUNT, sFixtureDupDefs, SKILL_FIXTURE_DUP_DEFS_COUNT, &c, NULL));
}

static void test_class_grant_alone_applies(void)
{
    // Same fixture, but the unit is a different Paladin: only the class grant matches.
    struct SkillCritContext c = ctx(CHARACTER_EIRIKA, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sFixtureDupGrants, SKILL_FIXTURE_DUP_GRANTS_COUNT, sFixtureDupDefs, SKILL_FIXTURE_DUP_DEFS_COUNT, &c, NULL));
}

static void test_distinct_skills_sum(void)
{
    static const struct SkillDef defs[] = {
        { 1, 10, SKILL_COND_WOUNDED },
        { 2, 5, SKILL_COND_ALWAYS },
    };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 2 },
    };
    struct SkillCritContext hurt = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext full = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    TEST_ASSERT_EQUAL_INT(15, SkillEvalRawCritBonus(grants, 2, defs, 2, &hurt, NULL));
    TEST_ASSERT_EQUAL_INT(5, SkillEvalRawCritBonus(grants, 2, defs, 2, &full, NULL));
}

static void test_null_and_empty_tables_safe(void)
{
    static const struct SkillDef defs[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(NULL, 0, defs, 1, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(sSkillGrants, 0, defs, 1, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, defs, 0, &c, NULL));
}

static void test_hp_semantics_use_effective_max_not_base(void)
{
    // Selected-item HP bonus case: effectiveMaxHp is the value the combat
    // snapshot reports, so a unit whose effective max rose stays "wounded"
    // at its old base max, and full health is judged against the effective
    // max only.
    static const struct SkillDef defs[] = { { 1, 10, SKILL_COND_WOUNDED } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
    };
    struct SkillCritContext effMaxInjured = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 33);
    struct SkillCritContext effMaxFull = ctx(CHARACTER_SETH, CLASS_PALADIN, 33, 33);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(grants, 1, defs, 1, &effMaxInjured, NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(grants, 1, defs, 1, &effMaxFull, NULL));
}

static void test_selected_item_hp_bonus_snapshot(void)
{
    // Review case: a unit at 30/30 considers an item granting +2 HP while a
    // 0-bonus weapon is equipped. FE8 equips the selected item only when the
    // action executes, so the AI simulation must judge woundedness against
    // the selected item's effective max (32), matching real combat.
    TEST_ASSERT_EQUAL_INT(32, SkillEffectiveMaxHp(30, 0, 2));
    // The equipped weapon's own bonus cancels when it is also the combat
    // weapon (real combat, forecast after WeaponSelectMenu equips).
    TEST_ASSERT_EQUAL_INT(30, SkillEffectiveMaxHp(30, 0, 0));
    TEST_ASSERT_EQUAL_INT(32, SkillEffectiveMaxHp(32, 2, 2));
    // Switching to a weapon with a smaller bonus lowers the effective max.
    TEST_ASSERT_EQUAL_INT(30, SkillEffectiveMaxHp(32, 2, 0));

    static const struct SkillDef defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    struct SkillCritContext preview = ctx(
        CHARACTER_SETH, CLASS_PALADIN, 30,
        SkillEffectiveMaxHp(30, 0, 2)); // AI simulation snapshot
    struct SkillCritContext real = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 32); // post-equip combat
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(grants, 1, defs, 1, &preview, NULL));
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(grants, 1, defs, 1, &real, NULL));
}

static void test_stateless_resnapshot_detects_mid_combat_injury(void)
{
    // The evaluator holds no state: the same context is re-snapshotted per
    // combat. A unit hurt after a full-HP fight earns nothing that fight and
    // everything in the next combat's snapshot.
    static const struct SkillDef defs[] = { { 1, 10, SKILL_COND_WOUNDED } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
    };
    struct SkillCritContext firstFight = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    struct SkillCritContext nextFight = ctx(CHARACTER_SETH, CLASS_PALADIN, 18, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(grants, 1, defs, 1, &firstFight, NULL));
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(grants, 1, defs, 1, &nextFight, NULL));
}

static void test_both_combat_roles_use_same_evaluation(void)
{
    // Forecast (AI simulation) and real combat build the context from their
    // own battle copies; identical snapshots must give identical deltas.
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    static const struct SkillDef defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext forecastSnapshot = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext realSnapshot = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(
        SkillEvalRawCritBonus(grants, 1, defs, 1, &forecastSnapshot, NULL),
        SkillEvalRawCritBonus(grants, 1, defs, 1, &realSnapshot, NULL));
}

static void test_simultaneous_holders_both_bonus(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    static const struct SkillDef defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext attacker = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext defender = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    // Same owner on both sides: one delta per fresh battle copy, not shared.
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(grants, 1, defs, 1, &attacker, NULL));
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(grants, 1, defs, 1, &defender, NULL));
}

static void test_repeated_previews_identical(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    s32 first = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL);
    s32 again = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL);
    TEST_ASSERT_EQUAL_INT(first, again);
    TEST_ASSERT_EQUAL_INT(10, first);
}

static void test_invalid_reference_ignored_while_valid_applies(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sFixtureInvalidGrants, SKILL_FIXTURE_INVALID_GRANTS_COUNT,
        sFixtureInvalidDefs, SKILL_FIXTURE_INVALID_DEFS_COUNT, &c, NULL));
}

static void test_129_definitions_final_definition_resolves(void)
{
    // Regression: the catalog iteration indices were signed 8-bit, so any
    // catalog with more than 127 definitions wrapped before reaching its
    // tail. The grant references the final (129th) definition.
    static struct SkillDef defs[129];
    static struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 129 },
    };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    int i;

    for (i = 0; i < 129; i++)
    {
        defs[i].skillId = (u16)(i + 1);
        defs[i].rawCritBonus = 1;
        defs[i].conditionKind = SKILL_COND_ALWAYS;
    }

    TEST_ASSERT_EQUAL_INT(1, SkillEvalRawCritBonus(grants, 1, defs, 129, &c, NULL));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 1, defs, 129));
}

static void test_unknown_grant_source_ignored(void)
{
    static const struct SkillGrant grants[] = {
        { 99, CHARACTER_SETH, 1 },
    };
    static const struct SkillDef defs[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(grants, 1, defs, 1, &c, NULL));
}

// ---------------------------------------------------------------------------
// Catalog validation (dev-time check of hack-supplied catalogs)
// ---------------------------------------------------------------------------

static void test_shipped_seth_catalog_is_valid_and_assigns_seth(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalog(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT));
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_BLOOD_FURY, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(10, sSkillDefs[0].rawCritBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_COND_WOUNDED, sSkillDefs[0].conditionKind);
}

static void test_invalid_catalog_bad_ref(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_REF,
        SkillValidateCatalog(
            sFixtureInvalidGrants, SKILL_FIXTURE_INVALID_GRANTS_COUNT,
            sFixtureInvalidDefs, SKILL_FIXTURE_INVALID_DEFS_COUNT));
}

static void test_duplicate_definition_catalog(void)
{
    static const struct SkillDef defs[] = { { 1, 10, SKILL_COND_ALWAYS }, { 1, 5, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(grants, 1, defs, 2));
}

static void test_empty_catalog_valid(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(NULL, 0, NULL, 0));
    // Zeroed sentinel tables with zero counts stay valid too.
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalog(sSkillGrants, 0, sSkillDefs, 0));
}

static void test_definitions_validated_without_grants(void)
{
    // Duplicate definitions are a catalog error even when nothing is granted.
    static const struct SkillDef defs[] = { { 1, 10, SKILL_COND_ALWAYS }, { 1, 5, SKILL_COND_ALWAYS } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(NULL, 0, defs, 2));
    // And clean definitions with zero grants stay valid.
    static const struct SkillDef clean[] = { { 1, 10, SKILL_COND_ALWAYS }, { 2, 5, SKILL_COND_ALWAYS } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(NULL, 0, clean, 2));
}

static void test_grants_without_definitions_rejected(void)
{
    // A nonempty grant table with zero definitions could never resolve.
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, NULL, 0));
}

// ---------------------------------------------------------------------------
// Optional trace buffer
// ---------------------------------------------------------------------------

static void test_trace_records_match_condition_delta(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_FIXTURE_BLOOD_FURY },
    };
    static const struct SkillDef defs[] = { { SKILL_FIXTURE_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext injured = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext full = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);

    s32 deltaHurt = SkillEvalRawCritBonus(grants, 1, defs, 1, &injured, &trace);
    TEST_ASSERT_EQUAL_INT(10, deltaHurt);
    TEST_ASSERT_EQUAL_INT(3, trace.count);
    TEST_ASSERT_EQUAL_INT(0, trace.overflow);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_GRANT_MATCH, trace.events[0].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_FIXTURE_BLOOD_FURY, trace.events[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_CONDITION, trace.events[1].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_RAW_DELTA, trace.events[2].kind);
    TEST_ASSERT_EQUAL_INT(10, trace.events[2].value);

    trace.count = 0;
    s32 deltaFull = SkillEvalRawCritBonus(grants, 1, defs, 1, &full, &trace);
    TEST_ASSERT_EQUAL_INT(0, deltaFull);
    TEST_ASSERT_EQUAL_INT(2, trace.count);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_GRANT_MATCH, trace.events[0].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_CONDITION, trace.events[1].kind);
}

static void test_trace_records_duplicate(void)
{
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    s32 delta = SkillEvalRawCritBonus(
        sFixtureDupGrants, SKILL_FIXTURE_DUP_GRANTS_COUNT,
        sFixtureDupDefs, SKILL_FIXTURE_DUP_DEFS_COUNT, &c, &trace);
    TEST_ASSERT_EQUAL_INT(10, delta);
    TEST_ASSERT_EQUAL_INT(0, trace.overflow);

    // Expected sequence: match, condition, delta, match, duplicate.
    TEST_ASSERT_EQUAL_INT(5, trace.count);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_RAW_DELTA, trace.events[2].kind);
    TEST_ASSERT_EQUAL_INT(10, trace.events[2].value);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_GRANT_MATCH, trace.events[3].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_DUPLICATE, trace.events[4].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_FIXTURE_BLOOD_FURY, trace.events[4].skillId);
}

static void test_null_trace_result_identical(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    static const struct SkillDef defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(
        SkillEvalRawCritBonus(grants, 1, defs, 1, &c, NULL),
        SkillEvalRawCritBonus(grants, 1, defs, 1, &c, &(struct SkillTraceBuffer) { 0 }));
}

static void test_full_trace_overflows_without_changing_result(void)
{
    // 40 grants, all matching, all distinct: gameplay dedup caps at
    // SKILL_MAX_UNIQUE_IDS (the rest are flagged, not applied), and the trace
    // flags overflow while writes stay bounded.
    static struct SkillGrant grants[40];
    static struct SkillDef defs[40];
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    int i;

    for (i = 0; i < 40; i++)
    {
        grants[i].source = SKILL_GRANT_CHARACTER;
        grants[i].ownerId = CHARACTER_SETH;
        grants[i].skillId = i + 1;
        defs[i].skillId = i + 1;
        defs[i].rawCritBonus = 1;
        defs[i].conditionKind = SKILL_COND_ALWAYS;
    }

    s32 withTrace = SkillEvalRawCritBonus(grants, 40, defs, 40, &c, &trace);
    s32 withoutTrace = SkillEvalRawCritBonus(grants, 40, defs, 40, &c, NULL);

    TEST_ASSERT_EQUAL_INT(withoutTrace, withTrace);
    TEST_ASSERT_EQUAL_INT(SKILL_MAX_UNIQUE_IDS, withTrace); // scoring cap
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_CAPACITY, trace.count); // bounded writes
    TEST_ASSERT_EQUAL_INT(1, trace.overflow);
}

static void test_trace_disabled_enabled_full_equivalence(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillTraceBuffer trace = { 0 };
    s32 off = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, NULL);
    s32 on = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, &trace);
    TEST_ASSERT_EQUAL_INT(off, on);
    TEST_ASSERT_EQUAL_INT(10, off);
}

static void test_evaluator_is_pure(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext before = c;
    struct SkillTraceBuffer trace = { 0 };
    SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, &c, &trace);
    TEST_ASSERT_EQUAL_INT(before.charId, c.charId);
    TEST_ASSERT_EQUAL_INT(before.classId, c.classId);
    TEST_ASSERT_EQUAL_INT(before.currentHp, c.currentHp);
    TEST_ASSERT_EQUAL_INT(before.effectiveMaxHp, c.effectiveMaxHp);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_injured_gets_bonus);
    RUN_TEST(test_full_hp_gets_nothing);
    RUN_TEST(test_ko_hp_gets_nothing);
    RUN_TEST(test_one_below_max_triggers);
    RUN_TEST(test_non_assignee_gets_nothing);
    RUN_TEST(test_personal_and_class_grant_applies_once);
    RUN_TEST(test_class_grant_alone_applies);
    RUN_TEST(test_distinct_skills_sum);
    RUN_TEST(test_null_and_empty_tables_safe);
    RUN_TEST(test_hp_semantics_use_effective_max_not_base);
    RUN_TEST(test_selected_item_hp_bonus_snapshot);
    RUN_TEST(test_stateless_resnapshot_detects_mid_combat_injury);
    RUN_TEST(test_both_combat_roles_use_same_evaluation);
    RUN_TEST(test_simultaneous_holders_both_bonus);
    RUN_TEST(test_repeated_previews_identical);
    RUN_TEST(test_invalid_reference_ignored_while_valid_applies);
    RUN_TEST(test_129_definitions_final_definition_resolves);
    RUN_TEST(test_unknown_grant_source_ignored);
    RUN_TEST(test_shipped_seth_catalog_is_valid_and_assigns_seth);
    RUN_TEST(test_invalid_catalog_bad_ref);
    RUN_TEST(test_duplicate_definition_catalog);
    RUN_TEST(test_empty_catalog_valid);
    RUN_TEST(test_definitions_validated_without_grants);
    RUN_TEST(test_grants_without_definitions_rejected);
    RUN_TEST(test_trace_records_match_condition_delta);
    RUN_TEST(test_trace_records_duplicate);
    RUN_TEST(test_null_trace_result_identical);
    RUN_TEST(test_full_trace_overflows_without_changing_result);
    RUN_TEST(test_trace_disabled_enabled_full_equivalence);
    RUN_TEST(test_evaluator_is_pure);
    return UNITY_END();
}