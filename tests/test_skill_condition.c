// Host tests for the pure skill-condition engine module and the FE8 catalog
// headers. Compiles with make test against src/engine_mechanics/skill_condition.c.
#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_condition.h"
#include "constants/characters.h"
#include "constants/classes.h"
#include "constants/skill_ids.h"

#include "skill_grants_catalog_seth.h"
#include "fixtures/skill_grants_catalog_duplicate.h"
#include "fixtures/skill_grants_catalog_invalid.h"
#include "fixtures/skill_grants_catalog_mixed.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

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
// Eval helper for tests that only care about crit effects: derives a
// RAW_CRIT registry entry for each crit effect, then calls the real
// evaluator with both tables.
// grantCount is s32 to match the production API: helpers must never
// silently narrow counts.
static s32 eval_crit(const struct SkillGrant * grants, s32 grantCount,
                     const struct SkillCritEffect * crit, s32 critCount,
                     const struct SkillCritContext * c, struct SkillTraceBuffer * trace)
{
    static struct SkillDef registry[130];
    s32 i;

    for (i = 0; i < critCount; i++)
    {
        registry[i].skillId = crit[i].skillId;
        registry[i].effectKind = SKILL_EFFECT_RAW_CRIT;
    }
    return SkillEvalRawCritBonus(grants, grantCount, registry, critCount, crit, critCount, c, trace);
}


// ---------------------------------------------------------------------------
// Condition and scoring (Seth catalog: Blood Fury, wounded, +10)
// ---------------------------------------------------------------------------

static void test_injured_gets_bonus(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL));
}

static void test_full_hp_gets_nothing(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL));
}

static void test_ko_hp_gets_nothing(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 0, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL));
}

static void test_one_below_max_triggers(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 29, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL));
}

static void test_non_assignee_gets_nothing(void)
{
    struct SkillCritContext c = ctx(CHARACTER_EIRIKA, CLASS_PALADIN, 5, 30);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL));
}

static void test_personal_and_class_grant_applies_once(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sFixtureDupGrants, SKILL_FIXTURE_DUP_GRANTS_COUNT, sFixtureDupDefs, SKILL_FIXTURE_DUP_DEFS_COUNT, sFixtureDupCritEffects, SKILL_FIXTURE_DUP_CRIT_COUNT, &c, NULL));
}

static void test_class_grant_alone_applies(void)
{
    // Same fixture, but the unit is a different Paladin: only the class grant matches.
    struct SkillCritContext c = ctx(CHARACTER_EIRIKA, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sFixtureDupGrants, SKILL_FIXTURE_DUP_GRANTS_COUNT, sFixtureDupDefs, SKILL_FIXTURE_DUP_DEFS_COUNT, sFixtureDupCritEffects, SKILL_FIXTURE_DUP_CRIT_COUNT, &c, NULL));
}

static void test_distinct_skills_sum(void)
{
    static const struct SkillCritEffect defs[] = {
        { 1, 10, SKILL_COND_WOUNDED },
        { 2, 5, SKILL_COND_ALWAYS },
    };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 2 },
    };
    struct SkillCritContext hurt = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext full = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    TEST_ASSERT_EQUAL_INT(15, eval_crit(grants, 2, defs, 2, &hurt, NULL));
    TEST_ASSERT_EQUAL_INT(5, eval_crit(grants, 2, defs, 2, &full, NULL));
}

static void test_null_and_empty_tables_safe(void)
{
    static const struct SkillCritEffect defs[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(0, eval_crit(NULL, 0, defs, 1, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, eval_crit(sSkillGrants, 0, defs, 1, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, eval_crit(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, defs, 0, &c, NULL));
}

static void test_hp_semantics_use_effective_max_not_base(void)
{
    // Selected-item HP bonus case: effectiveMaxHp is the value the combat
    // snapshot reports, so a unit whose effective max rose stays "wounded"
    // at its old base max, and full health is judged against the effective
    // max only.
    static const struct SkillCritEffect defs[] = { { 1, 10, SKILL_COND_WOUNDED } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
    };
    struct SkillCritContext effMaxInjured = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 33);
    struct SkillCritContext effMaxFull = ctx(CHARACTER_SETH, CLASS_PALADIN, 33, 33);
    TEST_ASSERT_EQUAL_INT(10, eval_crit(grants, 1, defs, 1, &effMaxInjured, NULL));
    TEST_ASSERT_EQUAL_INT(0, eval_crit(grants, 1, defs, 1, &effMaxFull, NULL));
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

    static const struct SkillCritEffect defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    struct SkillCritContext preview = ctx(
        CHARACTER_SETH, CLASS_PALADIN, 30,
        SkillEffectiveMaxHp(30, 0, 2)); // AI simulation snapshot
    struct SkillCritContext real = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 32); // post-equip combat
    TEST_ASSERT_EQUAL_INT(10, eval_crit(grants, 1, defs, 1, &preview, NULL));
    TEST_ASSERT_EQUAL_INT(10, eval_crit(grants, 1, defs, 1, &real, NULL));
}

static void test_stateless_resnapshot_detects_mid_combat_injury(void)
{
    // The evaluator holds no state: the same context is re-snapshotted per
    // combat. A unit hurt after a full-HP fight earns nothing that fight and
    // everything in the next combat's snapshot.
    static const struct SkillCritEffect defs[] = { { 1, 10, SKILL_COND_WOUNDED } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
    };
    struct SkillCritContext firstFight = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    struct SkillCritContext nextFight = ctx(CHARACTER_SETH, CLASS_PALADIN, 18, 30);
    TEST_ASSERT_EQUAL_INT(0, eval_crit(grants, 1, defs, 1, &firstFight, NULL));
    TEST_ASSERT_EQUAL_INT(10, eval_crit(grants, 1, defs, 1, &nextFight, NULL));
}

static void test_both_combat_roles_use_same_evaluation(void)
{
    // Forecast (AI simulation) and real combat build the context from their
    // own battle copies; identical snapshots must give identical deltas.
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    static const struct SkillCritEffect defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext forecastSnapshot = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext realSnapshot = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(
        eval_crit(grants, 1, defs, 1, &forecastSnapshot, NULL),
        eval_crit(grants, 1, defs, 1, &realSnapshot, NULL));
}

static void test_simultaneous_holders_both_bonus(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_BLOOD_FURY },
    };
    static const struct SkillCritEffect defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext attacker = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext defender = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    // Same owner on both sides: one delta per fresh battle copy, not shared.
    TEST_ASSERT_EQUAL_INT(10, eval_crit(grants, 1, defs, 1, &attacker, NULL));
    TEST_ASSERT_EQUAL_INT(10, eval_crit(grants, 1, defs, 1, &defender, NULL));
}

static void test_repeated_previews_identical(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    s32 first = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL);
    s32 again = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL);
    TEST_ASSERT_EQUAL_INT(first, again);
    TEST_ASSERT_EQUAL_INT(10, first);
}

static void test_invalid_reference_ignored_while_valid_applies(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sFixtureInvalidGrants, SKILL_FIXTURE_INVALID_GRANTS_COUNT,
        sFixtureInvalidDefs, SKILL_FIXTURE_INVALID_DEFS_COUNT, sFixtureInvalidCritEffects, SKILL_FIXTURE_INVALID_CRIT_COUNT, &c, NULL));
}

static void test_129_definitions_final_definition_resolves(void)
{
    // Regression: the catalog iteration indices were signed 8-bit, so any
    // catalog with more than 127 definitions wrapped before reaching its
    // tail. The grant references the final (129th) definition.
    static struct SkillCritEffect defs[129];
    static struct SkillDef registry[129];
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
        registry[i].skillId = (u16)(i + 1);
        registry[i].effectKind = SKILL_EFFECT_RAW_CRIT;
    }

    TEST_ASSERT_EQUAL_INT(1, eval_crit(grants, 1, defs, 129, &c, NULL));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 1, registry, 129, defs, 129));
}

static void test_unknown_grant_source_ignored(void)
{
    static const struct SkillGrant grants[] = {
        { 99, CHARACTER_SETH, 1 },
    };
    static const struct SkillCritEffect defs[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(0, eval_crit(grants, 1, defs, 1, &c, NULL));
}

// ---------------------------------------------------------------------------
// Catalog validation (dev-time check of hack-supplied catalogs)
// ---------------------------------------------------------------------------

static void test_shipped_seth_catalog_is_valid_and_assigns_seth(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalog(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT));
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT,
        sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithPhase(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_BLOOD_FURY, sSkillGrants[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_RAW_CRIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(10, sSkillCritEffects[0].rawCritBonus);
    TEST_ASSERT_EQUAL_INT(SKILL_COND_WOUNDED, sSkillCritEffects[0].conditionKind);
}

static void test_invalid_catalog_bad_ref(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_REF,
        SkillValidateCatalog(
            sFixtureInvalidGrants, SKILL_FIXTURE_INVALID_GRANTS_COUNT,
            sFixtureInvalidDefs, SKILL_FIXTURE_INVALID_DEFS_COUNT,
            sFixtureInvalidCritEffects, SKILL_FIXTURE_INVALID_CRIT_COUNT));
}

static void test_duplicate_definition_catalog(void)
{
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT }, { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(grants, 1, defs, 2, crit, 1));
}

static void test_duplicate_crit_effect_catalog(void)
{
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS }, { 1, 5, SKILL_COND_ALWAYS } };
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_DUP_EFFECT, SkillValidateCatalog(NULL, 0, defs, 1, crit, 2));
}

static void test_crit_skill_without_effect_rejected(void)
{
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
}

static void test_crit_effect_for_non_crit_skill_rejected(void)
{
    static const struct SkillDef defs[] = { { 2, SKILL_EFFECT_PHASE_HEAL } };
    static const struct SkillCritEffect crit[] = { { 2, 0, SKILL_COND_ALWAYS } };
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, defs, 1, crit, 1));
}

static struct SkillPhaseConfig phase_config_valid(void)
{
    struct SkillPhaseConfig config;

    config.rangeMin = 1;
    config.rangeMax = 2;
    config.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    config.combinePolicy = SKILL_PHASE_COMBINE_HIGHEST;
    config.healAmount = 5;
    config.targetMode = SKILL_PHASE_TARGET_SINGLE;
    config.healMode = SKILL_PHASE_HEAL_FLAT;
    config.healPercent = 0;

    return config;
}

static enum SkillCatalogError validate_with_phase_config(struct SkillPhaseConfig config)
{
    static const struct SkillDef defs[] = { { 7, SKILL_EFFECT_PHASE_HEAL } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 7 } };
    struct SkillPhaseEffect effect;

    effect.skillId = 7;
    effect.config = config;

    return SkillValidateCatalogWithPhase(
        grants, 1, defs, 1, NULL, 0, &effect, 1);
}

static void test_phase_heal_flat_single_config_is_valid(void)
{
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK, validate_with_phase_config(phase_config_valid()));
}

static void test_phase_heal_percent_boundary_configs_are_valid(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.healMode = SKILL_PHASE_HEAL_PERCENT_MAX;
    config.healPercent = 1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, validate_with_phase_config(config));

    config.healPercent = 100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, validate_with_phase_config(config));
}

static void test_phase_heal_all_target_flat_config_is_valid(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.targetMode = SKILL_PHASE_TARGET_ALL_IN_RANGE;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, validate_with_phase_config(config));
}

static void test_phase_heal_invalid_target_mode_rejected(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.targetMode = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, validate_with_phase_config(config));
}

static void test_phase_heal_invalid_heal_mode_rejected(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.healMode = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, validate_with_phase_config(config));
}

static void test_phase_heal_zero_percent_rejected(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.healMode = SKILL_PHASE_HEAL_PERCENT_MAX;
    config.healPercent = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, validate_with_phase_config(config));
}

static void test_phase_heal_over_100_percent_rejected(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.healMode = SKILL_PHASE_HEAL_PERCENT_MAX;
    config.healPercent = 101;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, validate_with_phase_config(config));
}

static void test_phase_heal_zero_or_negative_flat_rejected(void)
{
    struct SkillPhaseConfig config = phase_config_valid();

    config.healAmount = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, validate_with_phase_config(config));

    config.healAmount = -5;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, validate_with_phase_config(config));
}

static void test_empty_catalog_valid(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(NULL, 0, NULL, 0, NULL, 0));
    // Zeroed sentinel tables with zero counts stay valid too.
    TEST_ASSERT_EQUAL_INT(
        SKILL_CATALOG_OK,
        SkillValidateCatalog(sSkillGrants, 0, sSkillDefs, 0, sSkillCritEffects, 0));
}

static void test_definitions_validated_without_grants(void)
{
    // Duplicate definitions are a catalog error even when nothing is granted.
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT }, { 1, SKILL_EFFECT_RAW_CRIT } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(NULL, 0, defs, 2, NULL, 0));
    // And clean definitions with zero grants stay valid.
    static const struct SkillDef clean[] = { { 1, SKILL_EFFECT_RAW_CRIT }, { 2, SKILL_EFFECT_PHASE_HEAL } };
    static const struct SkillCritEffect cleanCrit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(NULL, 0, clean, 2, cleanCrit, 1));
}

static void test_grants_without_definitions_rejected(void)
{
    // A nonempty grant table with zero definitions could never resolve.
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, NULL, 0, NULL, 0));
}

// ---------------------------------------------------------------------------
// Optional trace buffer
// ---------------------------------------------------------------------------

static void test_trace_records_match_condition_delta(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_FIXTURE_BLOOD_FURY },
    };
    static const struct SkillCritEffect defs[] = { { SKILL_FIXTURE_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext injured = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext full = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);

    s32 deltaHurt = eval_crit(grants, 1, defs, 1, &injured, &trace);
    TEST_ASSERT_EQUAL_INT(10, deltaHurt);
    TEST_ASSERT_EQUAL_INT(3, trace.count);
    TEST_ASSERT_EQUAL_INT(0, trace.overflow);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_GRANT_MATCH, trace.events[0].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_FIXTURE_BLOOD_FURY, trace.events[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_CONDITION, trace.events[1].kind);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_RAW_DELTA, trace.events[2].kind);
    TEST_ASSERT_EQUAL_INT(10, trace.events[2].value);

    trace.count = 0;
    s32 deltaFull = eval_crit(grants, 1, defs, 1, &full, &trace);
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
        sFixtureDupDefs, SKILL_FIXTURE_DUP_DEFS_COUNT, sFixtureDupCritEffects, SKILL_FIXTURE_DUP_CRIT_COUNT, &c, &trace);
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
    static const struct SkillCritEffect defs[] = { { SKILL_BLOOD_FURY, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    TEST_ASSERT_EQUAL_INT(
        eval_crit(grants, 1, defs, 1, &c, NULL),
        eval_crit(grants, 1, defs, 1, &c, &(struct SkillTraceBuffer) { 0 }));
}

static void test_full_trace_overflows_without_changing_result(void)
{
    // 40 grants, all matching, all distinct: gameplay dedup caps at
    // SKILL_MAX_UNIQUE_IDS (the rest are flagged, not applied), and the trace
    // flags overflow while writes stay bounded.
    static struct SkillGrant grants[40];
    static struct SkillCritEffect defs[40];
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

    s32 withTrace = eval_crit(grants, 40, defs, 40, &c, &trace);
    s32 withoutTrace = eval_crit(grants, 40, defs, 40, &c, NULL);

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
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, NULL);
    s32 on = SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, &trace);
    TEST_ASSERT_EQUAL_INT(off, on);
    TEST_ASSERT_EQUAL_INT(10, off);
}

static void test_evaluator_is_pure(void)
{
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext before = c;
    struct SkillTraceBuffer trace = { 0 };
    SkillEvalRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, &c, &trace);
    TEST_ASSERT_EQUAL_INT(before.charId, c.charId);
    TEST_ASSERT_EQUAL_INT(before.classId, c.classId);
    TEST_ASSERT_EQUAL_INT(before.currentHp, c.currentHp);
    TEST_ASSERT_EQUAL_INT(before.effectiveMaxHp, c.effectiveMaxHp);
}

// ---------------------------------------------------------------------------
// Mixed combat + non-combat catalog (Blood Fury + ally heal)
// ---------------------------------------------------------------------------

static void test_mixed_catalog_validates(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT,
        sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT));
}

static void test_mixed_catalog_ownership(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, SKILL_MIXED_BLOOD_FURY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_MIXED_BLOOD_FURY));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_PALADIN, SKILL_MIXED_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_FRANZ, CLASS_CLERIC, SKILL_MIXED_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, SKILL_MIXED_ALLY_HEAL));
}

static void test_mixed_catalog_crit_evaluation(void)
{
    struct SkillCritContext wounded = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext full = ctx(CHARACTER_SETH, CLASS_PALADIN, 30, 30);
    struct SkillCritContext medic = ctx(CHARACTER_EIRIKA, CLASS_CLERIC, 13, 30);

    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &wounded, NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &full, NULL));
    // The ally-healing skill alone contributes nothing.
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &medic, NULL));
}

static void test_mixed_catalog_ally_heal_trace_is_silent(void)
{
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext medic = ctx(CHARACTER_EIRIKA, CLASS_CLERIC, 13, 30);

    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &medic, &trace));
    TEST_ASSERT_EQUAL_INT(0, trace.count);
    TEST_ASSERT_EQUAL_INT(0, trace.overflow);
}

static void test_mixed_catalog_unit_owning_both_skills(void)
{
    // Seth as a Cleric: Blood Fury by character, ally heal by class.
    struct SkillCritContext wounded = ctx(CHARACTER_SETH, CLASS_CLERIC, 13, 30);
    struct SkillTraceBuffer trace = { 0 };

    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_SETH, CLASS_CLERIC, SKILL_MIXED_BLOOD_FURY));
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, CHARACTER_SETH, CLASS_CLERIC, SKILL_MIXED_ALLY_HEAL));
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &wounded, &trace));
    // Exactly one crit event sequence: no ally-heal events at all.
    TEST_ASSERT_EQUAL_INT(3, trace.count);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_RAW_DELTA, trace.events[2].kind);
}

static void test_mixed_catalog_duplicate_grants_do_not_double_count(void)
{
    // Eirika the Cleric matches both ally-heal grants; crit stays 0
    // and the non-combat grants consume no deduplication capacity, so
    // a crit skill on the same unit still applies exactly once.
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext medic = ctx(CHARACTER_EIRIKA, CLASS_CLERIC, 13, 30);
    struct SkillCritContext both = ctx(CHARACTER_SETH, CLASS_CLERIC, 13, 30);

    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &medic, &trace));
    TEST_ASSERT_EQUAL_INT(0, trace.count);
    TEST_ASSERT_EQUAL_INT(10, SkillEvalRawCritBonus(
        sMixedGrants, SKILL_MIXED_GRANTS_COUNT, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT, &both, &trace));
}

static void test_mixed_catalog_undefined_reference_still_rejected(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_MIXED_BLOOD_FURY },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 0x7F },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        grants, 2, sMixedDefs, SKILL_MIXED_DEFS_COUNT,
        sMixedCritEffects, SKILL_MIXED_CRIT_COUNT));
}

// ---------------------------------------------------------------------------
// Grant-count boundaries: 255 / 256 / 257 grants (u8 wrap regression)
// ---------------------------------------------------------------------------

#define BOUNDARY_MAX_GRANTS 257

// n grants; the first n-1 belong to Eirika (no match for the queried
// context), and the final grant gives skill 1 to Seth. With finalValid=0
// the final grant instead references the undefined skill 0x7F.
static void build_boundary_grants(struct SkillGrant * grants, s32 n, int finalValid)
{
    s32 i;

    for (i = 0; i < n - 1; i++)
    {
        grants[i].source = SKILL_GRANT_CHARACTER;
        grants[i].ownerId = CHARACTER_EIRIKA;
        grants[i].skillId = 1;
    }
    grants[n - 1].source = SKILL_GRANT_CHARACTER;
    grants[n - 1].ownerId = CHARACTER_SETH;
    grants[n - 1].skillId = finalValid ? 1 : 0x7F;
}

static void test_boundary_255_256_257_grants_agree(void)
{
    // Regression: grant counts used to be u8 in evaluation and validation
    // while ownership took s32, so a 256-entry catalog wrapped the count
    // to zero in two of the three APIs. All three must agree at and past
    // the old boundary; there is no 255-grant catalog limit.
    static struct SkillGrant grants[BOUNDARY_MAX_GRANTS];
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    const s32 counts[] = { 255, 256, 257 };
    struct SkillCritContext seth = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);
    struct SkillCritContext eirika = ctx(CHARACTER_EIRIKA, CLASS_PALADIN, 13, 30);
    int k;

    for (k = 0; k < 3; k++)
    {
        s32 n = counts[k];
        build_boundary_grants(grants, n, 1);

        // Valid skill appears only in the final grant: ownership, crit
        // evaluation and validation must all see the full table.
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, SkillUnitHasSkill(
            grants, n, CHARACTER_SETH, CLASS_PALADIN, 1), "ownership");
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, SkillEvalRawCritBonus(
            grants, n, defs, 1, crit, 1, &seth, NULL), "crit");
        TEST_ASSERT_EQUAL_INT_MESSAGE(10, SkillEvalRawCritBonus(
            grants, n, defs, 1, crit, 1, &eirika, NULL), "crit other owner");
        TEST_ASSERT_EQUAL_INT_MESSAGE(SKILL_CATALOG_OK, SkillValidateCatalog(
            grants, n, defs, 1, crit, 1), "validate");

        // Undefined skill appears only in the final grant: validation
        // rejects the full table, evaluation awards nothing from it,
        // and ownership (catalog-independent) still sees the grant.
        build_boundary_grants(grants, n, 0);
        TEST_ASSERT_EQUAL_INT_MESSAGE(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
            grants, n, defs, 1, crit, 1), "validate undefined final");
        TEST_ASSERT_EQUAL_INT_MESSAGE(0, SkillEvalRawCritBonus(
            grants, n, defs, 1, crit, 1, &seth, NULL), "crit undefined final");
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, SkillUnitHasSkill(
            grants, n, CHARACTER_SETH, CLASS_PALADIN, 0x7F), "ownership final grant");
    }
}

static void test_boundary_invalid_final_grant_traced(void)
{
    // The undefined final grant is flagged INVALID_REF and awards nothing,
    // while every earlier valid grant still applies once.
    static struct SkillGrant grants[257];
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillTraceBuffer trace = { 0 };
    struct SkillCritContext seth = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);

    build_boundary_grants(grants, 257, 0);
    // Seth holds nothing this catalog grants him (the earlier grants
    // belong to Eirika and the final one is undefined), so the delta
    // stays 0 while the invalid grant is still flagged.
    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(
        grants, 257, defs, 1, crit, 1, &seth, &trace));
    // Earlier grants target Eirika and emit nothing; the only event is the
    // INVALID_REF for the undefined final grant.
    TEST_ASSERT_EQUAL_INT(1, trace.count);
    TEST_ASSERT_EQUAL_INT(0, trace.overflow);
    TEST_ASSERT_EQUAL_INT(SKILL_TRACE_INVALID_REF, trace.events[0].kind);
    TEST_ASSERT_EQUAL_UINT16(0x7F, trace.events[0].skillId);
}

static void test_negative_grant_counts_safe(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
    };
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);

    // Negative counts must be treated as empty, never as pointer bases or
    // wrapped loop bounds.
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        grants, -1, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(
        NULL, -5, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, eval_crit(grants, -1, crit, 1, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, eval_crit(grants, -2147483647 - 1, crit, 1, &c, NULL));
    // A negative crit count empties the crit table: the grant then has no
    // effect, so nothing applies.
    TEST_ASSERT_EQUAL_INT(0, eval_crit(grants, 1, crit, -1, &c, NULL));

    // Validation rejects negative counts outright.
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalog(grants, -1, defs, 1, crit, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalog(NULL, 0, defs, -1, crit, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalog(NULL, 0, defs, 1, crit, -1));
}

static void test_empty_grant_tables_with_valid_registry(void)
{
    static const struct SkillGrant sentinelGrants[] = { { 0 } };
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);

    // NULL with zero count and sentinel table with zero count are both
    // valid empty grant tables, at every width boundary.
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(NULL, 0, defs, 1, crit, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(sentinelGrants, 0, defs, 1, crit, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(NULL, 0, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, eval_crit(NULL, 0, crit, 1, &c, NULL));
}

// ---------------------------------------------------------------------------
// Catalog validation: skill identity, effect kinds, counts and pointers
// ---------------------------------------------------------------------------

static void test_zero_id_registry_entry_rejected(void)
{
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT }, { 0, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };

    // Malformed zero-ID entry mixed in with a valid one.
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 2, crit, 1));
    // A lone zero-ID registry entry is rejected too.
    static const struct SkillDef onlyZero[] = { { 0, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect zeroCrit[] = { { 0, 10, SKILL_COND_ALWAYS } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        NULL, 0, onlyZero, 1, zeroCrit, 1));
}

static void test_zero_id_cannot_award_crit_bonus(void)
{
    // The critical review case: a catalog shaped so the old validator
    // passed could award +10 while ownership said "not owned", because
    // skillId 0 is the absence sentinel. Evaluation must never award it.
    static const struct SkillDef defs[] = { { 0, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 0, 10, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 0 } };
    struct SkillCritContext c = ctx(CHARACTER_SETH, CLASS_PALADIN, 13, 30);

    TEST_ASSERT_EQUAL_INT(0, SkillEvalRawCritBonus(grants, 1, defs, 1, crit, 1, &c, NULL));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(grants, 1, CHARACTER_SETH, CLASS_PALADIN, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, crit, 1));
}

static void test_zero_id_grant_rejected(void)
{
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 0 },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 2, defs, 1, crit, 1));
}

static void test_zero_id_crit_effect_rejected(void)
{
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS }, { 0, 5, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, crit, 2));
}

static void test_unknown_effect_kind_rejected(void)
{
    // An unrecognized effectKind is a catalog error, not an implicitly
    // valid non-combat skill, even when nothing grants it.
    static const struct SkillDef unknown[] = { { 1, 99 } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(NULL, 0, unknown, 1, NULL, 0));

    // Mixed with a valid RAW_CRIT entry and its crit effect.
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT }, { 2, 99 } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(
        grants, 1, defs, 2, crit, 1));

    // And an unknown-kind entry on a non-combat catalog shape.
    static const struct SkillDef mixed[] = { { 1, SKILL_EFFECT_PHASE_HEAL }, { 2, 0xFF } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(NULL, 0, mixed, 2, NULL, 0));
}

static void test_known_effect_kinds_still_valid(void)
{
    // Both supported kinds validate, including high-bit skill IDs: the
    // strengthened checks must not reject legitimate nonzero IDs.
    static const struct SkillDef defs[] = {
        { 1, SKILL_EFFECT_RAW_CRIT },
        { 2, SKILL_EFFECT_PHASE_HEAL },
        { 0x8000, SKILL_EFFECT_RAW_CRIT },
        { 0xFFFF, SKILL_EFFECT_PHASE_HEAL },
    };
    static const struct SkillCritEffect crit[] = {
        { 1, 10, SKILL_COND_ALWAYS },
        { 0x8000, 5, SKILL_COND_WOUNDED },
    };
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
        { SKILL_GRANT_CLASS, CLASS_CLERIC, 2 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 0x8000 },
        { SKILL_GRANT_CLASS, CLASS_CLERIC, 0xFFFF },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 4, defs, 4, crit, 2));
}

static void test_null_table_with_positive_count_rejected(void)
{
    static const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 1 },
    };
    static const struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_ALWAYS } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalog(
        NULL, 1, defs, 1, crit, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalog(
        grants, 1, NULL, 1, crit, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 1));
    // NULL with a zero count is still a valid empty table (non-combat
    // registry, so no crit effect is required).
    static const struct SkillDef healDef[] = { { 1, SKILL_EFFECT_PHASE_HEAL } };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        NULL, 0, healDef, 1, NULL, 0));
}

static void test_male_foe_hit_uses_holder_grant_and_female_flag(void)
{
    static const struct SkillDef defs[] = { { SKILL_DISARMING_SIGH, SKILL_EFFECT_MALE_FOE_HIT, -20 } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_DISARMING_SIGH } };

    TEST_ASSERT_EQUAL_INT(60, SkillMaleFoeHit(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 80));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(grants, 1, defs, 1, CHARACTER_SETH, CLASS_PALADIN, 0, 80));
    TEST_ASSERT_EQUAL_INT(0, SkillMaleFoeHit(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 12));
    TEST_ASSERT_EQUAL_INT(10, SkillMaleFoeHit(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 30));
    TEST_ASSERT_EQUAL_INT(110, SkillMaleFoeHit(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 130));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(NULL, 0, NULL, 0, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
}

static void test_male_foe_hit_class_grant_and_duplicate_grants(void)
{
    static const struct SkillDef defs[] = { { 42, SKILL_EFFECT_MALE_FOE_HIT, -7 } };
    static const struct SkillGrant classOnly[] = { { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 } };
    static const struct SkillGrant both[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
    };
    static const struct SkillGrant wrongClass[] = { { SKILL_GRANT_CLASS, CLASS_PALADIN, 42 } };

    TEST_ASSERT_EQUAL_INT(73, SkillMaleFoeHit(classOnly, 1, defs, 1, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(73, SkillMaleFoeHit(both, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(wrongClass, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
}

static void test_male_foe_hit_rejects_nonnegative_and_duplicate_defs(void)
{
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 } };
    static const struct SkillDef zeroDef[] = { { 42, SKILL_EFFECT_MALE_FOE_HIT, 0 } };
    static const struct SkillDef positiveDef[] = { { 42, SKILL_EFFECT_MALE_FOE_HIT, 5 } };
    static const struct SkillDef dupDefs[] =
    {
        { 42, SKILL_EFFECT_MALE_FOE_HIT, -20 },
        { 42, SKILL_EFFECT_MALE_FOE_HIT, -20 },
    };

    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(grants, 1, zeroDef, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(grants, 1, positiveDef, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
    TEST_ASSERT_EQUAL_INT(80, SkillMaleFoeHit(grants, 1, dupDefs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80));
}

static void test_male_foe_hit_ignores_conflicting_definitions_in_either_order(void)
{
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 } };
    static const struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_MALE_FOE_HIT, -20 },
        { 42, SKILL_EFFECT_MALE_FOE_HIT, -7 },
        { 42, SKILL_EFFECT_MALE_FOE_HIT, -20 },
    };
    s32 first = SkillMaleFoeHit(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80);
    s32 second = SkillMaleFoeHit(grants, 1, defs + 1, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 80);

    TEST_ASSERT_EQUAL_INT(first, second);
    TEST_ASSERT_EQUAL_INT(80, first);
}

static void test_male_foe_hit_catalog_validation(void)
{
    static const struct SkillDef good[] = { { SKILL_DISARMING_SIGH, SKILL_EFFECT_MALE_FOE_HIT, -20 } };
    static const struct SkillDef zeroBonus[] = { { SKILL_DISARMING_SIGH, SKILL_EFFECT_MALE_FOE_HIT, 0 } };
    static const struct SkillDef positiveBonus[] = { { SKILL_DISARMING_SIGH, SKILL_EFFECT_MALE_FOE_HIT, 20 } };
    static const struct SkillDef dupDefs[] =
    {
        { SKILL_DISARMING_SIGH, SKILL_EFFECT_MALE_FOE_HIT, -20 },
        { SKILL_DISARMING_SIGH, SKILL_EFFECT_MALE_FOE_HIT, -20 },
    };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_DISARMING_SIGH } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuards(
        grants, 1, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalogWithPairGuards(
        grants, 1, zeroBonus, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalogWithPairGuards(
        grants, 1, positiveBonus, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateFullCatalogWithPairGuards(
        grants, 1, dupDefs, 2, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalogWithPairGuards(
        NULL, 0, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
}

static void test_initiator_counter_hit_requires_counter_and_weapon(void)
{
    static const struct SkillDef defs[] = { { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 } };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_FAIR_FIGHT } };

    TEST_ASSERT_EQUAL_INT(15, SKILL_FAIR_FIGHT);
    TEST_ASSERT_EQUAL_INT(15, SkillInitiatorCounterHitBonus(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, defs, 1, CHARACTER_SETH, CLASS_PALADIN, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(NULL, 0, NULL, 0, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
}

static void test_initiator_counter_hit_class_grant_and_duplicate_grants(void)
{
    static const struct SkillDef defs[] = { { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 9 } };
    static const struct SkillGrant classOnly[] = { { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 } };
    static const struct SkillGrant both[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
    };
    static const struct SkillGrant wrongClass[] = { { SKILL_GRANT_CLASS, CLASS_PALADIN, 42 } };

    TEST_ASSERT_EQUAL_INT(9, SkillInitiatorCounterHitBonus(classOnly, 1, defs, 1, CHARACTER_FRANZ, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(9, SkillInitiatorCounterHitBonus(both, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(wrongClass, 1, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
}

static void test_initiator_counter_hit_rejects_nonpositive_and_duplicate_defs(void)
{
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 } };
    static const struct SkillDef zeroDef[] = { { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 0 } };
    static const struct SkillDef negativeDef[] = { { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, -15 } };
    static const struct SkillDef dupDefs[] =
    {
        { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 },
        { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 9 },
        { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, zeroDef, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, negativeDef, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, dupDefs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, dupDefs + 1, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
}

static void test_fair_fight_invalid_grant_cancels_the_bonus_in_either_order(void)
{
    static const struct SkillDef defs[] = { { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 } };
    static const struct SkillGrant valid = { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_FAIR_FIGHT };
    static const struct SkillGrant invalid[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 },
        { SKILL_GRANT_CLASS, 0, SKILL_FAIR_FIGHT },
        { SKILL_GRANT_CHARACTER, 0x100, SKILL_FAIR_FIGHT },
        { 254, CHARACTER_EIRIKA, SKILL_FAIR_FIGHT },
    };
    struct SkillGrant pair[2];
    unsigned i;
    int slot;

    for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
    {
        for (slot = 0; slot < 2; slot++)
        {
            pair[slot] = valid;
            pair[1 - slot] = invalid[i];
            TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(pair, 2, defs, 1, NULL, 0));
            TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(pair, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
        }
    }
}

static void test_fair_fight_rejects_ungranted_companion_definition(void)
{
    static const struct SkillDef defs[] =
    {
        { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 },
        { 42, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 9 },
    };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_FAIR_FIGHT } };

    TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillInitiatorCounterHitBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 1));
}

static void test_initiator_counter_hit_catalog_validation(void)
{
    static const struct SkillDef good[] = { { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 } };
    static const struct SkillDef zeroBonus[] = { { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 0 } };
    static const struct SkillDef negativeBonus[] = { { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, -15 } };
    static const struct SkillDef dupDefs[] =
    {
        { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 },
        { SKILL_FAIR_FIGHT, SKILL_EFFECT_INITIATOR_COUNTER_HIT, 15 },
    };
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_FAIR_FIGHT } };
    static const struct SkillGrant badSource[] = { { 254, CHARACTER_EIRIKA, SKILL_FAIR_FIGHT } };
    static const struct SkillGrant zeroOwner[] = { { SKILL_GRANT_CHARACTER, 0, SKILL_FAIR_FIGHT } };
    static const struct SkillGrant largeOwner[] = { { SKILL_GRANT_CLASS, 0x100, SKILL_FAIR_FIGHT } };
    static const struct SkillGrant missingDef[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairGuards(
        grants, 1, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalogWithPairGuards(
        grants, 1, zeroBonus, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalogWithPairGuards(
        grants, 1, negativeBonus, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateFullCatalogWithPairGuards(
        grants, 1, dupDefs, 2, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalogWithPairGuards(
        NULL, 0, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateFullCatalogWithPairGuards(
        badSource, 1, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateFullCatalogWithPairGuards(
        zeroOwner, 1, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateFullCatalogWithPairGuards(
        largeOwner, 1, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateFullCatalogWithPairGuards(
        missingDef, 1, good, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0));
}

static void test_class_growth_uses_strongest_grant_once(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 },
    };
    static const struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_CLASS_GROWTH, 2 },
        { 43, SKILL_EFFECT_CLASS_GROWTH, 3 },
        { 42, SKILL_EFFECT_CLASS_GROWTH, 2 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(grants, 3, defs, 2, CHARACTER_SETH, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(2, SkillClassGrowthMultiplier(grants, 3, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(2, SkillClassGrowthMultiplier(grants, 2, defs, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(3, SkillClassGrowthMultiplier(grants, 3, defs, 2, CHARACTER_SETH, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(3, SkillClassGrowthMultiplier(grants, 3, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(3, SkillClassGrowthMultiplier(grants, 3, defs + 1, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
}

static void test_class_growth_neutral_for_empty_or_invalid_inputs(void)
{
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    static const struct SkillDef def = { 42, SKILL_EFFECT_CLASS_GROWTH, 2 };

    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(NULL, 0, NULL, 0, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(NULL, 1, &def, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(&grant, 1, NULL, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(&grant, -1, &def, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(&grant, 1, &def, -1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(&grant, 1, &def, 1, CHARACTER_EIRIKA, CLASS_NONE));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(&grant, 1, &def, 1, CHARACTER_EIRIKA, 0x100));
}

static void test_class_growth_malformed_grants_disable_all_multipliers(void)
{
    static const struct SkillDef def = { 42, SKILL_EFFECT_CLASS_GROWTH, 2 };
    static const struct SkillGrant invalid[] =
    {
        { 255, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CHARACTER, 0, 42 },
        { SKILL_GRANT_CLASS, 0x100, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 0 },
    };
    struct SkillGrant grants[3] =
    {
        { 0 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { 0 },
    };
    unsigned i;

    for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
    {
        grants[0] = grants[2] = invalid[i];
        TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 2, &def, 1, NULL, 0));
        TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(grants, 2, &def, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
        TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(grants + 1, 2, &def, 1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    }
}

static void test_class_growth_requires_unique_granted_multipliers_above_one(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 43 },
    };
    struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_CLASS_GROWTH, 2 },
        { 43, SKILL_EFFECT_CLASS_GROWTH, 3 },
    };
    int bonus;

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    for (bonus = -1; bonus <= 1; bonus++)
    {
        defs[1].bonus = bonus;
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
        TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
    }

    defs[1] = defs[0];
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(1, SkillClassGrowthMultiplier(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD));
}

static void test_shared_item_heal_uses_highest_matching_percentage_once(void)
{
    static const struct SkillDef defs[] =
    {
        { 43, SKILL_EFFECT_SHARED_ITEM_HEAL, 50 },
        { 44, SKILL_EFFECT_SHARED_ITEM_HEAL, 75 },
        { 42, SKILL_EFFECT_SHARED_ITEM_HEAL, 25 },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 42 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 43 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 43 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 44 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 5, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillSharedItemHealAmount(
        grants, 5, defs, 3, CHARACTER_SETH, CLASS_PALADIN, 9));
    TEST_ASSERT_EQUAL_INT(6, SkillSharedItemHealAmount(
        grants, 5, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN, 9));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 5, defs, 3, CHARACTER_FRANZ, CLASS_CAVALIER, 9));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 5, defs, 3, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(6, SkillSharedItemHealAmount(
        grants, 5, defs, 3, CHARACTER_SETH, CLASS_PALADIN, 13));
}

static void test_shared_item_heal_boundaries_and_invalid_neutral_inputs(void)
{
    static const struct SkillDef def = { 42, SKILL_EFFECT_SHARED_ITEM_HEAL, 100 };
    static const struct SkillDef onePercentDef = { 45, SKILL_EFFECT_SHARED_ITEM_HEAL, 1 };
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 42 };
    static const struct SkillGrant onePercentGrant = { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 45 };
    static const struct SkillGrant other = { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    struct SkillDef invalidDef;

    TEST_ASSERT_EQUAL_INT(29, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, CHARACTER_SETH, CLASS_PALADIN, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, CHARACTER_SETH, CLASS_PALADIN, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, 0, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, 0x100, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, CHARACTER_SETH, 0, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, 1, CHARACTER_SETH, 0x100, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &other, 1, &def, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        NULL, 0, &def, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, -1, &def, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, NULL, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &def, -1, CHARACTER_SETH, CLASS_PALADIN, 29));
    TEST_ASSERT_EQUAL_INT(1, SkillSharedItemHealAmount(
        &onePercentGrant, 1, &onePercentDef, 1, CHARACTER_SETH, CLASS_PALADIN, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &onePercentGrant, 1, &onePercentDef, 1, CHARACTER_SETH, CLASS_PALADIN, 99));
    TEST_ASSERT_EQUAL_INT(1, SkillSharedItemHealAmount(
        &onePercentGrant, 1, &onePercentDef, 1, CHARACTER_SETH, CLASS_PALADIN, 101));
    invalidDef = def;
    invalidDef.bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &invalidDef, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    invalidDef.bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &invalidDef, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
    invalidDef.bonus = 101;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        &grant, 1, &invalidDef, 1, CHARACTER_SETH, CLASS_PALADIN, 29));
}

static void test_shared_item_heal_rejects_bad_catalogs_in_either_order(void)
{
    struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_SHARED_ITEM_HEAL, 50 },
        { 43, SKILL_EFFECT_SHARED_ITEM_HEAL, 75 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 42 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 43 },
    };
    struct SkillGrant invalid[] =
    {
        { 254, CHARACTER_SETH, 42 },
        { SKILL_GRANT_CHARACTER, 0, 42 },
        { SKILL_GRANT_CLASS, 0x100, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 99 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 0 },
    };
    unsigned i;
    unsigned slot;

    TEST_ASSERT_EQUAL_INT(6, SkillSharedItemHealAmount(
        grants, 2, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
    for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
    {
        for (slot = 0; slot < 2; slot++)
        {
            struct SkillGrant combined[3];

            combined[slot] = grants[0];
            combined[slot + 1] = grants[1];
            combined[slot ? 0 : 2] = invalid[i];
            TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(
                combined, 3, defs, 2, NULL, 0));
            TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
                combined, 3, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
        }
    }

    defs[0].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 2, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
    defs[0].bonus = 50;
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 2, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
    defs[1].bonus = 101;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 2, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
    defs[1].bonus = 75;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 1, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
    defs[1] = defs[0];
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 1, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
    defs[1].skillId = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillSharedItemHealAmount(
        grants, 1, defs, 2, CHARACTER_SETH, CLASS_PALADIN, 9));
}

static void test_shared_item_heal_catalog_validation(void)
{
    static const struct SkillDef good[] = { { 42, SKILL_EFFECT_SHARED_ITEM_HEAL, 100 } };
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 42 };
    struct SkillDef defs[2];
    struct SkillGrant grants[1];
    int bonus;

    defs[0] = good[0];
    grants[0] = grant;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    for (bonus = -1; bonus <= 101; bonus++)
    {
        if (bonus > 0 && bonus < 100)
            continue;
        defs[0].bonus = (s8)bonus;
        if (bonus == 100)
            continue;
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(
            grants, 1, defs, 1, NULL, 0));
    }
    defs[0] = good[0];
    defs[1] = good[0];
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(
        grants, 1, defs, 2, NULL, 0));
    defs[0].skillId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    defs[0] = good[0];
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        NULL, 0, defs, 1, NULL, 0));
    grants[0].skillId = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    grants[0] = grant;
    grants[0].source = 254;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    grants[0] = grant;
    grants[0].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    grants[0].ownerId = 0x100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
}

static void test_item_heal_aura_uses_strongest_grant_once(void)
{
    static const struct SkillDef defs[] =
    {
        { 42, SKILL_EFFECT_ITEM_HEAL_AURA, 25 },
        { 43, SKILL_EFFECT_ITEM_HEAL_AURA, 50 },
        { 44, SKILL_EFFECT_ITEM_HEAL_AURA, 75 },
    };
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 43 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 44 },
    };
    static const struct SkillItemHealAuraCandidate candidates[] =
    {
        { CHARACTER_EIRIKA, CLASS_PALADIN },
        { CHARACTER_FRANZ, CLASS_EIRIKA_LORD },
    };
    static const struct SkillItemHealAuraCandidate reversed[] =
    {
        { CHARACTER_FRANZ, CLASS_EIRIKA_LORD },
        { CHARACTER_EIRIKA, CLASS_PALADIN },
    };
    static const struct SkillDef duplicateDefs[] =
    {
        { 42, SKILL_EFFECT_ITEM_HEAL_AURA, 50 },
    };
    static const struct SkillGrant duplicateGrants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 42 },
    };
    static const struct SkillItemHealAuraCandidate lord =
    {
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(15, SkillItemHealAuraAmount(
        grants, 4, defs, 3, candidates, 2, 9));
    TEST_ASSERT_EQUAL_INT(15, SkillItemHealAuraAmount(
        grants, 4, defs, 3, reversed, 2, 9));
    TEST_ASSERT_EQUAL_INT(15, SkillItemHealAuraAmount(
        grants, 4, defs, 3, candidates, 1, 10));
    TEST_ASSERT_EQUAL_INT(15, SkillItemHealAuraAmount(
        duplicateGrants, 2, duplicateDefs, 1, &lord, 1, 10));
}

static void test_item_heal_aura_rounding_and_neutral_inputs(void)
{
    static const struct SkillDef def = { 42, SKILL_EFFECT_ITEM_HEAL_AURA, 50 };
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    static const struct SkillItemHealAuraCandidate candidate =
    {
        CHARACTER_EIRIKA, CLASS_PALADIN
    };
    static const struct SkillItemHealAuraCandidate other =
    {
        CHARACTER_SETH, CLASS_PALADIN
    };
    static const struct SkillItemHealAuraCandidate invalid =
    {
        0, CLASS_PALADIN
    };
    static const struct SkillItemHealAuraCandidate validThenInvalid[] =
    {
        { CHARACTER_EIRIKA, CLASS_PALADIN },
        { 0, CLASS_PALADIN },
    };

    TEST_ASSERT_EQUAL_INT(15, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 10));
    TEST_ASSERT_EQUAL_INT(13, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 9));
    TEST_ASSERT_EQUAL_INT(1, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 1));
    TEST_ASSERT_EQUAL_INT(148, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 99));
    TEST_ASSERT_EQUAL_INT(151, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 101));
    TEST_ASSERT_EQUAL_INT(0, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 0));
    TEST_ASSERT_EQUAL_INT(-5, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, -5));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        NULL, 0, NULL, 0, NULL, 0, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        NULL, 1, &def, 1, &candidate, 1, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        &grant, 1, NULL, 1, &candidate, 1, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, NULL, 1, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, -1, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &other, 1, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &invalid, 1, 9));
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, validThenInvalid, 2, 9));
}

static void test_item_heal_aura_rejects_bad_catalogs_in_either_order(void)
{
    struct SkillDef defs[3];
    struct SkillGrant grants[3];
    struct SkillItemHealAuraCandidate candidate =
    {
        CHARACTER_EIRIKA, CLASS_EIRIKA_LORD
    };
    const struct SkillDef good0 = { 42, SKILL_EFFECT_ITEM_HEAL_AURA, 25 };
    const struct SkillDef good1 = { 43, SKILL_EFFECT_ITEM_HEAL_AURA, 50 };
    const struct SkillDef bad = { 44, SKILL_EFFECT_ITEM_HEAL_AURA, 0 };

    defs[0] = good0;
    defs[1] = good1;
    defs[2] = bad;
    grants[0] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    grants[1] = (struct SkillGrant){ SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 };
    grants[2] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 44 };
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 3, defs, 3, &candidate, 1, 9));
    TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 3, defs, 3, NULL, 0));

    defs[0] = bad;
    defs[1] = good0;
    defs[2] = good1;
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 3, defs, 3, &candidate, 1, 9));
    TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 3, defs, 3, NULL, 0));

    defs[0] = good0;
    defs[1] = good1;
    defs[2] = (struct SkillDef){ 44, SKILL_EFFECT_ITEM_HEAL_AURA, 75 };
    grants[0] = (struct SkillGrant){ 254, CHARACTER_EIRIKA, 44 };
    grants[1] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    grants[2] = (struct SkillGrant){ SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 };
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 3, defs, 3, &candidate, 1, 9));
    TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 3, defs, 3, NULL, 0));

    grants[0] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    grants[1] = (struct SkillGrant){ SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 };
    grants[2] = (struct SkillGrant){ 254, CHARACTER_EIRIKA, 44 };
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 3, defs, 3, &candidate, 1, 9));
    TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 3, defs, 3, NULL, 0));

    grants[2] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 };
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 3, defs, 2, &candidate, 1, 9));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        grants, 3, defs, 2, NULL, 0));

    grants[2] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 44 };
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 2, defs, 3, &candidate, 1, 9));
    TEST_ASSERT_NOT_EQUAL(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 2, defs, 3, NULL, 0));

    defs[0] = good0;
    defs[1] = good0;
    defs[2] = good1;
    grants[0] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    grants[1] = (struct SkillGrant){ SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, 43 };
    grants[2] = grants[0];
    TEST_ASSERT_EQUAL_INT(9, SkillItemHealAuraAmount(
        grants, 3, defs, 3, &candidate, 1, 9));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(
        grants, 3, defs, 3, NULL, 0));
}

static void test_item_heal_aura_includes_percent_limits_and_saturates(void)
{
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    static const struct SkillItemHealAuraCandidate candidate = { CHARACTER_EIRIKA, CLASS_EIRIKA_LORD };
    struct SkillDef def = { 42, SKILL_EFFECT_ITEM_HEAL_AURA, 1 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(99, SkillItemHealAuraAmount(&grant, 1, &def, 1, &candidate, 1, 99));
    TEST_ASSERT_EQUAL_INT(101, SkillItemHealAuraAmount(&grant, 1, &def, 1, &candidate, 1, 100));

    def.bonus = 100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(20, SkillItemHealAuraAmount(&grant, 1, &def, 1, &candidate, 1, 10));
    TEST_ASSERT_EQUAL_INT(0x7FFFFFFF, SkillItemHealAuraAmount(
        &grant, 1, &def, 1, &candidate, 1, 0x7FFFFFFF));
}

static void test_item_heal_aura_catalog_validation(void)
{
    static const struct SkillDef good[] = { { 42, SKILL_EFFECT_ITEM_HEAL_AURA, 50 } };
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 };
    struct SkillDef defs[2];
    struct SkillGrant grants[1];
    int bonus;

    defs[0] = good[0];
    grants[0] = grant;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    for (bonus = -1; bonus <= 101; bonus++)
    {
        if (bonus > 0 && bonus <= 100)
            continue;
        defs[0].bonus = (s8)bonus;
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(
            grants, 1, defs, 1, NULL, 0));
    }
    defs[0] = good[0];
    defs[1] = good[0];
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(
        grants, 1, defs, 2, NULL, 0));
    defs[0].skillId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    defs[0] = good[0];
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        NULL, 0, defs, 1, NULL, 0));
    grants[0].skillId = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    grants[0] = grant;
    grants[0].source = 254;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    grants[0] = grant;
    grants[0].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
    grants[0] = grant;
    grants[0].ownerId = 0x100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(
        grants, 1, defs, 1, NULL, 0));
}

static void test_get_behind_me_strongest_grant_once_in_both_orders(void)
{
    const struct SkillDef defs[] =
    {
        { 20, SKILL_EFFECT_ALLY_ATTACKED_POWER, 3 },
        { 21, SKILL_EFFECT_ALLY_ATTACKED_POWER, 5 },
        { 22, SKILL_EFFECT_ALLY_ATTACKED_POWER, 4 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 20 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 21 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 20 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 22 },
    };
    struct SkillDef reversedDefs[3];
    struct SkillGrant reversedGrants[4];
    s32 i;

    for (i = 0; i < 3; i++)
        reversedDefs[i] = defs[2 - i];
    for (i = 0; i < 4; i++)
        reversedGrants[i] = grants[3 - i];

    TEST_ASSERT_EQUAL_INT(5, SkillGetBehindMeBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillGetBehindMeBonus(
        reversedGrants, 4, reversedDefs, 3, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(3, SkillGetBehindMeBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillGetBehindMeBonus(
        grants, 4, defs, 3, CHARACTER_SETH, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
        grants, 4, defs, 3, CHARACTER_FRANZ, CLASS_CAVALIER, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN, FALSE));
}

static void test_get_behind_me_neutral_bounds_and_malformed_definitions(void)
{
    struct SkillDef defs[] =
    {
        { 20, SKILL_EFFECT_ALLY_ATTACKED_POWER, 3 },
        { 21, SKILL_EFFECT_ALLY_ATTACKED_POWER, 5 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 20 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 21 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(NULL, 0, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 0, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, NULL, 0, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, -1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, -1, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, 2, 0, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, 2, 0x100, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, 0, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, 0x100, TRUE));

    defs[1].skillId = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].skillId = 20;
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].skillId = 21;
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
}

static void test_get_behind_me_rejects_bad_grants_atomically_in_both_orders(void)
{
    const struct SkillDef defs[] =
    {
        { 20, SKILL_EFFECT_ALLY_ATTACKED_POWER, 3 },
        { 21, SKILL_EFFECT_ALLY_ATTACKED_POWER, 5 },
    };
    const struct SkillGrant good[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 20 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 21 },
    };
    struct SkillGrant grants[3];
    struct SkillDef reversedDefs[2];
    s32 i;
    s32 order;

    for (order = 0; order < 2; order++)
    {
        for (i = 0; i < 2; i++)
        {
            grants[i] = good[order ? 1 - i : i];
            reversedDefs[i] = defs[order ? 1 - i : i];
        }

        for (i = 0; i < 2; i++)
        {
            struct SkillGrant saved = grants[i];

            grants[i].source = 254;
            TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
            grants[i] = saved;
            grants[i].ownerId = 0;
            TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
            grants[i] = saved;
            grants[i].ownerId = 0x100;
            TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
            grants[i] = saved;
        }

        grants[2] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 };
        if (order)
        {
            grants[2] = grants[0];
            grants[0].skillId = 99;
        }
        TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(
            grants, 3, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 3, reversedDefs, 2, NULL, 0));
    }

    TEST_ASSERT_EQUAL_INT(0, SkillGetBehindMeBonus(good, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN, TRUE));
}

static void test_get_behind_me_catalog_and_full_validation(void)
{
    struct SkillDef defs[] = { { 20, SKILL_EFFECT_ALLY_ATTACKED_POWER, 3 } };
    struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 20 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0, NULL, 0, NULL, 0));

    defs[0].effectKind = 255;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].effectKind = SKILL_EFFECT_ALLY_ATTACKED_POWER;
    defs[0].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].bonus = -1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].bonus = 3;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, defs, 1, NULL, 0));
    grants[0].skillId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].skillId = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].skillId = 20;
    grants[0].source = 254;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].source = SKILL_GRANT_CHARACTER;
    grants[0].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].ownerId = 0x100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
}

static void test_knightly_escort_strongest_grant_once_in_both_orders(void)
{
    const struct SkillDef defs[] =
    {
        { 21, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 5 },
        { 22, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 7 },
        { 23, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 4 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 21 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 22 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 21 },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 23 },
    };
    struct SkillDef reversedDefs[3];
    struct SkillGrant reversedGrants[4];
    s32 i;

    for (i = 0; i < 3; i++)
        reversedDefs[i] = defs[2 - i];
    for (i = 0; i < 4; i++)
        reversedGrants[i] = grants[3 - i];

    TEST_ASSERT_EQUAL_INT(5, SkillKnightlyEscortBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(7, SkillKnightlyEscortBonus(
        reversedGrants, 4, reversedDefs, 3, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(4, SkillKnightlyEscortBonus(
        grants, 4, defs, 3, CHARACTER_SETH, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
        grants, 4, defs, 3, CHARACTER_FRANZ, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
        grants, 4, defs, 3, CHARACTER_FRANZ, CLASS_EIRIKA_LORD));
}

static void test_knightly_escort_neutral_bounds_and_malformed_definitions(void)
{
    struct SkillDef defs[] =
    {
        { 21, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 5 },
        { 22, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 7 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 21 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 22 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(NULL, 0, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 0, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, NULL, 0, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, -1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, -1, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, 2, 0, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, 2, 0x100, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, 0x100));

    defs[1].skillId = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].skillId = 21;
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].skillId = 22;
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
}

static void test_knightly_escort_rejects_bad_grants_atomically_in_both_orders(void)
{
    const struct SkillDef defs[] =
    {
        { 21, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 5 },
        { 22, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 7 },
    };
    const struct SkillGrant good[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 21 },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 22 },
    };
    struct SkillGrant grants[3];
    struct SkillDef reversedDefs[2];
    s32 i;
    s32 order;

    for (order = 0; order < 2; order++)
    {
        for (i = 0; i < 2; i++)
        {
            grants[i] = good[order ? 1 - i : i];
            reversedDefs[i] = defs[order ? 1 - i : i];
        }

        for (i = 0; i < 2; i++)
        {
            struct SkillGrant saved = grants[i];

            grants[i].source = 254;
            TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
            grants[i] = saved;
            grants[i].ownerId = 0;
            TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
            grants[i] = saved;
            grants[i].ownerId = 0x100;
            TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
            grants[i] = saved;
        }

        grants[2] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 };
        if (order)
        {
            grants[2] = grants[0];
            grants[0].skillId = 99;
        }
        TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(
            grants, 3, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 3, reversedDefs, 2, NULL, 0));
    }

    TEST_ASSERT_EQUAL_INT(0, SkillKnightlyEscortBonus(good, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
}

static void test_knightly_escort_catalog_and_full_validation(void)
{
    struct SkillDef defs[] = { { 21, SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID, 5 } };
    struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 21 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0, NULL, 0, NULL, 0));

    defs[0].effectKind = 255;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].effectKind = SKILL_EFFECT_FEMALE_ALLY_HIT_AVOID;
    defs[0].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].bonus = -1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].bonus = 5;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, defs, 1, NULL, 0));
    grants[0].skillId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].skillId = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].skillId = 21;
    grants[0].source = 254;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].source = SKILL_GRANT_CHARACTER;
    grants[0].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].ownerId = 0x100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
}

static void test_make_a_killing_strongest_grant_once_in_both_orders(void)
{
    const struct SkillDef defs[] =
    {
        { SKILL_MAKE_A_KILLING, SKILL_EFFECT_DEFEAT_GOLD, 3 },
        { 23, SKILL_EFFECT_DEFEAT_GOLD, 5 },
        { 24, SKILL_EFFECT_DEFEAT_GOLD, 4 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MAKE_A_KILLING },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 23 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MAKE_A_KILLING },
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, 24 },
    };
    struct SkillDef reversedDefs[3];
    struct SkillGrant reversedGrants[4];
    s32 i;

    for (i = 0; i < 3; i++)
        reversedDefs[i] = defs[2 - i];
    for (i = 0; i < 4; i++)
        reversedGrants[i] = grants[3 - i];

    TEST_ASSERT_EQUAL_INT(5, SkillMakeAKillingBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(5, SkillMakeAKillingBonus(
        reversedGrants, 4, reversedDefs, 3, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(3, SkillMakeAKillingBonus(
        grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(4, SkillMakeAKillingBonus(
        grants, 4, defs, 3, CHARACTER_SETH, CLASS_CAVALIER));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
        grants, 4, defs, 3, CHARACTER_FRANZ, CLASS_CAVALIER));
}

static void test_make_a_killing_neutral_bounds_and_malformed_definitions(void)
{
    struct SkillDef defs[] =
    {
        { SKILL_MAKE_A_KILLING, SKILL_EFFECT_DEFEAT_GOLD, 3 },
        { 23, SKILL_EFFECT_DEFEAT_GOLD, 5 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MAKE_A_KILLING },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 23 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(NULL, 0, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 0, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, NULL, 0, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, -1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, -1, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, 2, 0, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, 2, 0x100, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, 0x100));

    defs[1].skillId = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].skillId = SKILL_MAKE_A_KILLING;
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_DEF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].skillId = 23;
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(grants, 2, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
}

static void test_make_a_killing_rejects_bad_grants_atomically_in_both_orders(void)
{
    const struct SkillDef defs[] =
    {
        { SKILL_MAKE_A_KILLING, SKILL_EFFECT_DEFEAT_GOLD, 3 },
        { 23, SKILL_EFFECT_DEFEAT_GOLD, 5 },
    };
    const struct SkillGrant good[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MAKE_A_KILLING },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, 23 },
    };
    struct SkillGrant grants[3];
    struct SkillDef reversedDefs[2];
    s32 i;
    s32 order;

    for (order = 0; order < 2; order++)
    {
        for (i = 0; i < 2; i++)
        {
            grants[i] = good[order ? 1 - i : i];
            reversedDefs[i] = defs[order ? 1 - i : i];
        }

        for (i = 0; i < 2; i++)
        {
            struct SkillGrant saved = grants[i];

            grants[i].source = 254;
            TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
            grants[i] = saved;
            grants[i].ownerId = 0;
            TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
            grants[i] = saved;
            grants[i].ownerId = 0x100;
            TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
                grants, 2, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
            grants[i] = saved;
        }

        grants[2] = (struct SkillGrant){ SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 };
        if (order)
        {
            grants[2] = grants[0];
            grants[0].skillId = 99;
        }
        TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(
            grants, 3, reversedDefs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 3, reversedDefs, 2, NULL, 0));
    }

    TEST_ASSERT_EQUAL_INT(0, SkillMakeAKillingBonus(good, 1, defs, 2, CHARACTER_EIRIKA, CLASS_PALADIN));
}

static void test_make_a_killing_catalog_and_full_validation(void)
{
    struct SkillDef defs[] = { { SKILL_MAKE_A_KILLING, SKILL_EFFECT_DEFEAT_GOLD, 5 } };
    struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_MAKE_A_KILLING } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0,
        NULL, 0, NULL, 0, NULL, 0));

    defs[0].effectKind = 255;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_KIND, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].effectKind = SKILL_EFFECT_DEFEAT_GOLD;
    defs[0].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].bonus = -1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    defs[0].bonus = 5;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, defs, 1, NULL, 0));
    grants[0].skillId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].skillId = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].skillId = SKILL_MAKE_A_KILLING;
    grants[0].source = 254;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].source = SKILL_GRANT_CHARACTER;
    grants[0].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
    grants[0].ownerId = 0x100;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 1, defs, 1, NULL, 0));
}

static void test_wait_resistance_stacks_distinct_ids_once(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CLASS, CLASS_CLERIC, 41 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 41 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 43 },
    };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_RESISTANCE, 4 },
        { 42, SKILL_EFFECT_WAIT_RESISTANCE, 1 },
        { 43, SKILL_EFFECT_WAIT_DEFENSE, 2 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(grants, 4, defs, 3, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CLERIC, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitResistanceBonus(grants, 4, defs, 3, CHARACTER_SETH, CLASS_CLERIC, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillWaitResistanceBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CLERIC, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillWaitResistanceBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(2, SkillWaitDefenseBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CLERIC, 1));
}

static void test_wait_resistance_amount_and_id_boundaries(void)
{
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, 10, 41 };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_RESISTANCE, 1 },
        { 41, SKILL_EFFECT_WAIT_RESISTANCE, 127 },
        { 41, SKILL_EFFECT_WAIT_RESISTANCE, 0 },
        { 41, SKILL_EFFECT_WAIT_RESISTANCE, -1 },
    };
    int i;

    for (i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(&grant, 1, &defs[i], 1, NULL, 0));
        TEST_ASSERT_EQUAL_INT(i == 0 ? 1 : 127, SkillWaitResistanceBonus(&grant, 1, &defs[i], 1, 10, 12, 1));
    }
    for (i = 2; i < 4; i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &defs[i], 1, NULL, 0));
        TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, &defs[i], 1, 10, 12, 1));
    }
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, &defs[0], 1, 0, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, &defs[0], 1, 10, 0, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, &defs[0], 1, 256, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, &defs[0], 1, 10, 256, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(NULL, 1, &defs[0], 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 0, &defs[0], 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, NULL, 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(&grant, 1, &defs[0], -1, 10, 12, 1));
}

static void test_wait_resistance_malformed_definitions_and_grants_are_inert(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 41 },
        { SKILL_GRANT_CLASS, 7, 42 },
    };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_RESISTANCE, 3 },
        { 42, SKILL_EFFECT_WAIT_RESISTANCE, 6 },
    };
    struct SkillGrant badGrants[2];
    struct SkillGrant reversed[2];
    struct SkillDef badDefs[2];
    int i;

    TEST_ASSERT_EQUAL_INT(9, SkillWaitResistanceBonus(grants, 2, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(grants, 1, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    for (i = 0; i < 8; i++)
    {
        badGrants[0] = grants[0];
        badGrants[1] = grants[1];
        badDefs[0] = defs[0];
        badDefs[1] = defs[1];
        switch (i)
        {
        case 0: badDefs[1].bonus = 0; break;
        case 1: badDefs[1].bonus = -1; break;
        case 2: badDefs[1].skillId = badGrants[1].skillId = 41; break;
        case 3: badGrants[1].ownerId = 0; break;
        case 4: badGrants[1].ownerId = 256; break;
        case 5: badGrants[1].source = 77; break;
        case 6: badGrants[1].skillId = 99; break;
        case 7: badDefs[1].skillId = badGrants[1].skillId = 0; break;
        }
        reversed[0] = badGrants[1];
        reversed[1] = badGrants[0];
        TEST_ASSERT_TRUE(SkillValidateCatalog(badGrants, 2, badDefs, 2, NULL, 0) != SKILL_CATALOG_OK);
        TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(badGrants, 2, badDefs, 2, 8, 7, 1));
        TEST_ASSERT_EQUAL_INT(0, SkillWaitResistanceBonus(reversed, 2, badDefs, 2, 8, 7, 1));
    }
}

static void test_wait_strength_stacks_distinct_ids_once(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CLASS, CLASS_CLERIC, 41 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 41 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 42 },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 43 },
    };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_STRENGTH, 4 },
        { 42, SKILL_EFFECT_WAIT_STRENGTH, 1 },
        { 43, SKILL_EFFECT_WAIT_RESISTANCE, 2 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(grants, 4, defs, 3, CHARACTER_SETH, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CLERIC, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitStrengthBonus(grants, 4, defs, 3, CHARACTER_SETH, CLASS_CLERIC, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillWaitStrengthBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CLERIC, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillWaitStrengthBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_PALADIN, 1));
    TEST_ASSERT_EQUAL_INT(2, SkillWaitResistanceBonus(grants, 4, defs, 3, CHARACTER_EIRIKA, CLASS_CLERIC, 1));
}

static void test_wait_strength_amount_and_id_boundaries(void)
{
    static const struct SkillGrant grant = { SKILL_GRANT_CHARACTER, 10, 41 };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_STRENGTH, 1 },
        { 41, SKILL_EFFECT_WAIT_STRENGTH, 127 },
        { 41, SKILL_EFFECT_WAIT_STRENGTH, 0 },
        { 41, SKILL_EFFECT_WAIT_STRENGTH, -1 },
    };
    int i;

    for (i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(&grant, 1, &defs[i], 1, NULL, 0));
        TEST_ASSERT_EQUAL_INT(i == 0 ? 1 : 127, SkillWaitStrengthBonus(&grant, 1, &defs[i], 1, 10, 12, 1));
    }
    for (i = 2; i < 4; i++)
    {
        TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &defs[i], 1, NULL, 0));
        TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, &defs[i], 1, 10, 12, 1));
    }
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, &defs[0], 1, 0, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, &defs[0], 1, 10, 0, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, &defs[0], 1, 256, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, &defs[0], 1, 10, 256, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(NULL, 1, &defs[0], 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 0, &defs[0], 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, NULL, 1, 10, 12, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(&grant, 1, &defs[0], -1, 10, 12, 1));
}

static void test_wait_strength_malformed_definitions_and_grants_are_inert(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 41 },
        { SKILL_GRANT_CLASS, 7, 42 },
    };
    static const struct SkillDef defs[] =
    {
        { 41, SKILL_EFFECT_WAIT_STRENGTH, 3 },
        { 42, SKILL_EFFECT_WAIT_STRENGTH, 6 },
    };
    struct SkillGrant badGrants[2];
    struct SkillGrant reversed[2];
    struct SkillDef badDefs[2];
    int i;

    TEST_ASSERT_EQUAL_INT(9, SkillWaitStrengthBonus(grants, 2, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(grants, 1, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    for (i = 0; i < 8; i++)
    {
        badGrants[0] = grants[0];
        badGrants[1] = grants[1];
        badDefs[0] = defs[0];
        badDefs[1] = defs[1];
        switch (i)
        {
        case 0: badDefs[1].bonus = 0; break;
        case 1: badDefs[1].bonus = -1; break;
        case 2: badDefs[1].skillId = badGrants[1].skillId = 41; break;
        case 3: badGrants[1].ownerId = 0; break;
        case 4: badGrants[1].ownerId = 256; break;
        case 5: badGrants[1].source = 77; break;
        case 6: badGrants[1].skillId = 99; break;
        case 7: badDefs[1].skillId = badGrants[1].skillId = 0; break;
        }
        reversed[0] = badGrants[1];
        reversed[1] = badGrants[0];
        TEST_ASSERT_TRUE(SkillValidateCatalog(badGrants, 2, badDefs, 2, NULL, 0) != SKILL_CATALOG_OK);
        TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(badGrants, 2, badDefs, 2, 8, 7, 1));
        TEST_ASSERT_EQUAL_INT(0, SkillWaitStrengthBonus(reversed, 2, badDefs, 2, 8, 7, 1));
    }
}

static void test_moved_to_tears_strongest_grant_once_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    static const struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_CHAIN_ATTACK_BONUS, 3 },
        { 52, SKILL_EFFECT_CHAIN_ATTACK_BONUS, 6 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 5 },
    };
    struct SkillGrant reversed[4];
    int i;

    for (i = 0; i < 4; i++)
        reversed[i] = grants[3 - i];
    for (i = 0; i <= 6; i++)
    {
        TEST_ASSERT_EQUAL_INT(i >= 1 && i <= 5 ? 6 : 0,
            SkillMovedToTearsBonus(grants, 4, defs, 3, 8, 7, i));
        TEST_ASSERT_EQUAL_INT(i >= 1 && i <= 5 ? 6 : 0,
            SkillMovedToTearsBonus(reversed, 4, defs, 3, 8, 7, i));
    }
    TEST_ASSERT_EQUAL_INT(3, SkillMovedToTearsBonus(grants, 4, defs, 3, 8, 1, 1));
    TEST_ASSERT_EQUAL_INT(6, SkillMovedToTearsBonus(grants, 4, defs, 3, 1, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(grants, 4, defs, 3, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(NULL, 4, defs, 3, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(grants, 4, NULL, 3, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(grants, -1, defs, 3, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(grants, 4, defs, -1, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(grants, 4, defs, 3, 8, 256, 1));
    for (i = 1; i <= 127; i++)
    {
        struct SkillDef changed[3];
        memcpy(changed, defs, sizeof(changed));
        changed[0].bonus = i;
        TEST_ASSERT_EQUAL_INT(i > 6 ? i : 6,
            SkillMovedToTearsBonus(grants, 4, changed, 3, 8, 7, 1));
    }
}

static void test_moved_to_tears_malformed_catalogs_are_atomic(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    static const struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_CHAIN_ATTACK_BONUS, 3 },
        { 52, SKILL_EFFECT_CHAIN_ATTACK_BONUS, 6 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 5 },
    };
    int i;

    for (i = 0; i < 9; i++)
    {
        struct SkillGrant badGrants[4];
        struct SkillDef badDefs[3];
        memcpy(badGrants, grants, sizeof(badGrants));
        memcpy(badDefs, defs, sizeof(badDefs));
        switch (i)
        {
        case 0: badDefs[1].bonus = 0; break;
        case 1: badDefs[1].bonus = -1; break;
        case 2: badDefs[1].skillId = badGrants[2].skillId = 51; break;
        case 3: badGrants[1].ownerId = 0; break;
        case 4: badGrants[1].ownerId = 256; break;
        case 5: badGrants[1].source = 77; break;
        case 6: badGrants[1].skillId = 99; break;
        case 7: badDefs[1].skillId = badGrants[2].skillId = 0; break;
        case 8: badDefs[2].effectKind = SKILL_EFFECT_COUNT; break;
        }
        TEST_ASSERT_TRUE(SkillValidateCatalog(badGrants, 4, badDefs, 3, NULL, 0) != SKILL_CATALOG_OK);
        TEST_ASSERT_EQUAL_INT(0, SkillMovedToTearsBonus(
            badGrants, 4, badDefs, 3, 8, 7, 1));
    }
}

static void test_moved_to_tears_catalog_coexists_with_meditation(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MEDITATION },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, SKILL_MEDITATION },
        { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_MOVED_TO_TEARS },
        { SKILL_GRANT_CLASS, CLASS_EIRIKA_LORD, SKILL_MOVED_TO_TEARS },
    };
    static const struct SkillDef defs[] =
    {
        { SKILL_MEDITATION, SKILL_EFFECT_WAIT_RESISTANCE, 4 },
        { SKILL_MOVED_TO_TEARS, SKILL_EFFECT_CHAIN_ATTACK_BONUS, 4 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK,
        SkillValidateFullCatalog(grants, 4, defs, 2, NULL, 0, NULL, 0,
            NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillWaitResistanceBonus(
        grants, 4, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, TRUE));
    TEST_ASSERT_EQUAL_INT(4, SkillMovedToTearsBonus(
        grants, 4, defs, 2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 2));
}

static void test_not_quite_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_INITIATOR_HIT_PENALTY, 10 },
        { 52, SKILL_EFFECT_INITIATOR_HIT_PENALTY, 12 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(10, SkillNotQuitePenalty(grants, 4, defs, 3, 8, 1, TRUE));
    TEST_ASSERT_EQUAL_INT(12, SkillNotQuitePenalty(grants, 4, defs, 3, 1, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(12, SkillNotQuitePenalty(grants, 4, defs, 3, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 4, defs, 3, 1, 1, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 4, defs, 3, 8, 7, FALSE));

    defs[0].bonus = 14;
    TEST_ASSERT_EQUAL_INT(14, SkillNotQuitePenalty(grants, 4, defs, 3, 8, 7, TRUE));
}

static void test_not_quite_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_INITIATOR_HIT_PENALTY, 10 },
        { 52, SKILL_EFFECT_INITIATOR_HIT_PENALTY, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(NULL, 2, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, NULL, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, -1, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 0, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 2, 0, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 2, 8, 256, TRUE));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 2, 8, 7, TRUE));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 2, 8, 7, TRUE));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 2, 8, 7, TRUE));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillNotQuitePenalty(grants, 2, defs, 2, 8, 7, TRUE));
}

static void test_party_animal_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_NEARBY_HIT_AVOID, 3 },
        { 52, SKILL_EFFECT_NEARBY_HIT_AVOID, 5 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 1, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillPartyAnimalBonus(grants, 4, defs, 3, 1, 7, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 4, defs, 3, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 7, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(36, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 1, 12));
    TEST_ASSERT_EQUAL_INT(60, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 7, 12));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 7, 13));

    defs[0].bonus = 7;
    TEST_ASSERT_EQUAL_INT(7, SkillPartyAnimalBonus(grants, 4, defs, 3, 8, 7, 1));
}

static void test_party_animal_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_NEARBY_HIT_AVOID, 3 },
        { 52, SKILL_EFFECT_NEARBY_HIT_AVOID, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(NULL, 2, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, NULL, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, -1, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 0, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 2, 0, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 2, 8, 256, 1));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 2, 8, 7, 1));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 2, 8, 7, 1));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 2, 8, 7, 1));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillPartyAnimalBonus(grants, 2, defs, 2, 8, 7, 1));
}

static void test_racket_of_solm_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_FOE_CRIT_AURA, 5 },
        { 52, SKILL_EFFECT_FOE_CRIT_AURA, 7 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(5, SkillRacketOfSolmPenalty(grants, 4, defs, 3, 8, 1));
    TEST_ASSERT_EQUAL_INT(7, SkillRacketOfSolmPenalty(grants, 4, defs, 3, 1, 7));
    TEST_ASSERT_EQUAL_INT(7, SkillRacketOfSolmPenalty(grants, 4, defs, 3, 8, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 4, defs, 3, 1, 1));

    defs[0].bonus = 9;
    TEST_ASSERT_EQUAL_INT(9, SkillRacketOfSolmPenalty(grants, 4, defs, 3, 8, 7));
}

static void test_racket_of_solm_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_FOE_CRIT_AURA, 5 },
        { 52, SKILL_EFFECT_FOE_CRIT_AURA, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(NULL, 2, defs, 2, 8, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, NULL, 2, 8, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, -1, defs, 2, 8, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 0, 8, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 2, 0, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 2, 8, 256));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 2, 8, 7));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 2, 8, 7));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 2, 8, 7));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillRacketOfSolmPenalty(grants, 2, defs, 2, 8, 7));
}

static void test_seconds_luck_grants_and_invalid_data(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
    };
    struct SkillDef defs[] = { { 51, SKILL_EFFECT_MEAL_REPLACEMENT, 1 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 2, defs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(23, SkillSecondsChance(grants, 2, defs, 1, 8, 7, 23));
    TEST_ASSERT_EQUAL_INT(1, SkillSecondsChance(grants, 2, defs, 1, 8, 1, 1));
    TEST_ASSERT_EQUAL_INT(100, SkillSecondsChance(grants, 2, defs, 1, 1, 7, 120));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(grants, 2, defs, 1, 8, 7, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(grants, 2, defs, 1, 1, 1, 50));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(NULL, 2, defs, 1, 8, 7, 50));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(grants, 2, NULL, 1, 8, 7, 50));
    defs[0].bonus = 2;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(grants, 2, defs, 1, 8, 7, 50));
    defs[0].bonus = 1;
    grants[1].skillId = 52;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 2, defs, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillSecondsChance(grants, 2, defs, 1, 8, 7, 50));
}

static void test_share_spoils_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF, 3 },
        { 52, SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF, 5 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 1, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillShareSpoilsBonus(grants, 4, defs, 3, 1, 7, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 4, defs, 3, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 7, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 1, 2));
    TEST_ASSERT_EQUAL_INT(5, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 7, 4));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 7, 5));

    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillShareSpoilsBonus(grants, 4, defs, 3, 8, 7, 3));
}

static void test_share_spoils_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF, 3 },
        { 52, SKILL_EFFECT_ADJACENT_ALLY_TRADEOFF, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(NULL, 2, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, NULL, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, -1, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 0, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 0, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 8, 256, 1));

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 1, defs, 2, 8, 7, 1));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 8, 7, 1));
    grants[1].ownerId = 7;
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 8, 7, 1));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 8, 7, 1));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 8, 7, 1));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillShareSpoilsBonus(grants, 2, defs, 2, 8, 7, 1));
}

static void test_single_minded_strongest_repeat_and_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_RECENT_OPPONENT_HIT, 20 },
        { 52, SKILL_EFFECT_RECENT_OPPONENT_HIT, 24 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 3, defs, 2, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(24, SkillSingleMindedBonus(grants, 3, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(20, SkillSingleMindedBonus(grants, 3, defs, 2, 8, 1, TRUE));
    TEST_ASSERT_EQUAL_INT(24, SkillSingleMindedBonus(grants, 3, defs, 2, 1, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 3, defs, 2, 1, 1, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(NULL, 3, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 3, NULL, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 2, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 3, defs, 2, 8, 256, TRUE));
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 3, defs, 2, 8, 7, TRUE));
    defs[1].bonus = 24;
    grants[2].source = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillSingleMindedBonus(grants, 3, defs, 2, 8, 7, TRUE));
}

static void test_stunning_smile_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_MALE_FOE_AVOID, 3 },
        { 52, SKILL_EFFECT_MALE_FOE_AVOID, 5 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillStunningSmilePenalty(grants, 4, defs, 3, 8, 1, FALSE));
    TEST_ASSERT_EQUAL_INT(5, SkillStunningSmilePenalty(grants, 4, defs, 3, 1, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(5, SkillStunningSmilePenalty(grants, 4, defs, 3, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 4, defs, 3, 1, 1, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 4, defs, 3, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 4, defs, 3, 8, 7, -1));

    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillStunningSmilePenalty(grants, 4, defs, 3, 8, 7, FALSE));
}

static void test_stunning_smile_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_MALE_FOE_AVOID, 3 },
        { 52, SKILL_EFFECT_MALE_FOE_AVOID, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(NULL, 2, defs, 2, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, NULL, 2, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, -1, defs, 2, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 0, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 0, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 8, 256, FALSE));

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 1, defs, 2, 8, 7, FALSE));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 8, 7, FALSE));
    grants[1].ownerId = 7;
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 8, 7, FALSE));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 8, 7, FALSE));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 8, 7, FALSE));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillStunningSmilePenalty(grants, 2, defs, 2, 8, 7, FALSE));
}

static void test_trained_to_kill_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_TERRAIN_AVOID_CRIT, 3 },
        { 52, SKILL_EFFECT_TERRAIN_AVOID_CRIT, 5 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 1, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillTrainedToKillBonus(grants, 4, defs, 3, 1, 7, 1));
    TEST_ASSERT_EQUAL_INT(5, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 4, defs, 3, 1, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 7, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 1, 2));
    TEST_ASSERT_EQUAL_INT(5, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 7, 4));
    TEST_ASSERT_EQUAL_INT(5, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 7, 127));

    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillTrainedToKillBonus(grants, 4, defs, 3, 8, 7, 3));
}

static void test_trained_to_kill_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_TERRAIN_AVOID_CRIT, 3 },
        { 52, SKILL_EFFECT_TERRAIN_AVOID_CRIT, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(NULL, 2, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, NULL, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, -1, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 0, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 0, 7, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 8, 256, 1));

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 1, defs, 2, 8, 7, 1));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 8, 7, 1));
    grants[1].ownerId = 7;
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 8, 7, 1));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 8, 7, 1));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 8, 7, 1));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillTrainedToKillBonus(grants, 2, defs, 2, 8, 7, 1));
}

static void test_verdant_faith_adjacency(void)
{
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 2, 34 },
        { SKILL_GRANT_CLASS, 8, 34 },
        { SKILL_GRANT_CLASS, 8, 35 },
        { SKILL_GRANT_CHARACTER, 2, 34 },
    };
    const struct SkillDef defs[] =
    {
        { 34, SKILL_EFFECT_ADJACENCY_HIT, 0 },
        { 35, SKILL_EFFECT_ADJACENCY_HIT, 0 },
    };
    struct SkillAdjacencyEffect effects[] = { { 34, 10, 1 }, { 35, 14, 1 } };
    struct SkillAdjacencyContext ctx = { 1, 2, 8, 3, 4, 0, TRUE };
    struct SkillAdjacencyNeighbor neighbors[] =
    {
        { 2, 1, 5, 3, 5, 0, 0, TRUE },
        { 3, 1, 5, 3, 3, 0, 0, TRUE },
    };
    struct SkillAdjacencyBonuses out;

    TEST_ASSERT_EQUAL_INT(34, SKILL_VERDANT_FAITH);
    SkillEvalAdjacencyBonuses(grants, 4, defs, 2, effects, 2, &ctx, neighbors, 2, &out);
    TEST_ASSERT_EQUAL_INT(14, out.hit);
    TEST_ASSERT_EQUAL_INT(0, out.crit);
    TEST_ASSERT_EQUAL_INT(0, out.avoid);

    effects[0].bonus = 127;
    SkillEvalAdjacencyBonuses(grants, 4, defs, 2, effects, 2, &ctx, neighbors, 2, &out);
    TEST_ASSERT_EQUAL_INT(127, out.hit);
    ctx.charId = 1;
    ctx.classId = 5;
    neighbors[0].charId = 2;
    neighbors[1].classId = 8;
    SkillEvalAdjacencyBonuses(grants, 4, defs, 2, effects, 2, &ctx, neighbors, 2, &out);
    TEST_ASSERT_EQUAL_INT(127, out.hit);

    neighbors[0].x++;
    neighbors[1].state = SKILL_ROSTER_STATE_RESCUED;
    SkillEvalAdjacencyBonuses(grants, 4, defs, 2, effects, 2, &ctx, neighbors, 2, &out);
    TEST_ASSERT_EQUAL_INT(0, out.hit);
    out.hit = 99;
    SkillEvalAdjacencyBonuses(grants, 4, defs, 2, effects, 2, NULL, NULL, 0, &out);
    TEST_ASSERT_EQUAL_INT(0, out.hit);
}

static void test_verdant_faith_catalog(void)
{
    struct SkillGrant grant = { SKILL_GRANT_CHARACTER, 1, 34 };
    struct SkillDef def = { 34, SKILL_EFFECT_ADJACENCY_HIT, 0 };
    struct SkillAdjacencyEffect effects[] = { { 34, 10, 2 }, { 34, 14, 2 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 2));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF,
        SkillValidateCatalogWithAdjacency(NULL, 0, &def, 1, NULL, 0, NULL, 0, effects, 1));
    def.bonus = 10;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 1));
    def.bonus = 0;
    effects[0].partnerCharId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 1));
    effects[0].partnerCharId = 2;
    effects[0].bonus = -1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 1));
    effects[0].bonus = 1;
    grant.ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 1));
    grant.ownerId = 1;
    grant.source = 254;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG,
        SkillValidateCatalogWithAdjacency(&grant, 1, &def, 1, NULL, 0, NULL, 0, effects, 1));
}

static void test_weapon_insight_compares_rank_tiers_and_takes_strongest(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT, 3 },
        { 52, SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT, 5 },
        { 53, SKILL_EFFECT_TERRAIN_AVOID_CRIT, 20 },
    };
    int a;
    int b;

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillWeaponInsightBonus(grants, 4, defs, 3, 8, 1, 1, 2));
    TEST_ASSERT_EQUAL_INT(5, SkillWeaponInsightBonus(grants, 4, defs, 3, 1, 7, 5, 6));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 4, defs, 3, 1, 1, 1, 2));
    for (a = -1; a <= 7; ++a)
        for (b = -1; b <= 7; ++b)
            TEST_ASSERT_EQUAL_INT(a >= 1 && b <= 6 && a < b ? 5 : 0,
                SkillWeaponInsightBonus(grants, 4, defs, 3, 8, 7, a, b));

    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillWeaponInsightBonus(grants, 4, defs, 3, 8, 7, 1, 6));
}

static void test_weapon_insight_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT, 3 },
        { 52, SKILL_EFFECT_LOWER_WEAPON_RANK_CRIT, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(NULL, 2, defs, 2, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, NULL, 2, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, -1, defs, 2, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 0, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 0, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 8, 256, 1, 2));

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 1, defs, 2, 8, 7, 1, 2));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    grants[1].ownerId = 7;
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillWeaponInsightBonus(grants, 2, defs, 2, 8, 7, 1, 2));
}

static void test_will_to_win_grants_and_bounds(void)
{
    static const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 53 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_LOW_HP_HIT_AVOID, 3 },
        { 52, SKILL_EFFECT_LOW_HP_HIT_AVOID, 5 },
        { 53, SKILL_EFFECT_WAIT_RESISTANCE, 20 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(3, SkillWillToWinBonus(grants, 4, defs, 3, 8, 1, 1, 2));
    TEST_ASSERT_EQUAL_INT(5, SkillWillToWinBonus(grants, 4, defs, 3, 1, 7, 8, 16));
    TEST_ASSERT_EQUAL_INT(5, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 8, 17));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 9, 17));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 9, 16));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 1, 1, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 0, 16));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, -1, 16));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 1, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 1, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 0x40000000, 0x7FFFFFFF));

    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillWillToWinBonus(grants, 4, defs, 3, 8, 7, 1, 16));
}

static void test_will_to_win_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_LOW_HP_HIT_AVOID, 3 },
        { 52, SKILL_EFFECT_LOW_HP_HIT_AVOID, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(NULL, 2, defs, 2, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, NULL, 2, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, -1, defs, 2, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 0, 8, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 0, 7, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 8, 256, 1, 2));

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 1, defs, 2, 8, 7, 1, 2));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    grants[1].ownerId = 7;
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 8, 7, 1, 2));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillWillToWinBonus(grants, 2, defs, 2, 8, 7, 1, 2));
}

static void test_air_raid_uses_strongest_passability_bonus(void)
{
    struct SkillDef defs[] = {
        { 51, SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED, 4 },
        { 52, SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED, 7 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CLASS, 7, 52 }, { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CHARACTER, 8, 51 }, { SKILL_GRANT_CLASS, 7, 51 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(7, SkillAirRaidBonus(grants, 4, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 4, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(7, SkillAirRaidBonus(grants, 4, defs, 2, 1, 7, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillAirRaidBonus(grants, 4, defs, 2, 8, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 4, defs, 2, 1, 1, 0));
    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillAirRaidBonus(grants, 4, defs, 2, 8, 7, 0));
}

static void test_air_raid_rejects_invalid_catalogs(void)
{
    struct SkillDef defs[] = {
        { 51, SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED, 5 },
        { 52, SKILL_EFFECT_IMPASSABLE_TERRAIN_SPEED, 3 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CLASS, 7, 51 }, { SKILL_GRANT_CHARACTER, 8, 52 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(NULL, 2, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 2, NULL, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 2, defs, 2, 0, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 2, defs, 2, 8, 256, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 1, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 2, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    defs[1].bonus = 1;
    grants[1].source = 254;
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 2, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    grants[1].source = SKILL_GRANT_CHARACTER;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillAirRaidBonus(grants, 2, defs, 2, 8, 7, 0));
}

static void test_allied_defense_requires_a_line_and_uses_the_strongest_grant(void)
{
    const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 51 },
    };
    struct SkillDef defs[] = {
        { 51, SKILL_EFFECT_ALLIED_LINE_DEFENSE, 3 },
        { 52, SKILL_EFFECT_ALLIED_LINE_DEFENSE, 5 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 4, defs, 2, 8, 7, FALSE));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 4, defs, 2, 1, 1, TRUE));
    TEST_ASSERT_EQUAL_INT(3, SkillAlliedDefenseBonus(grants, 4, defs, 2, 8, 1, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillAlliedDefenseBonus(grants, 4, defs, 2, 1, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(5, SkillAlliedDefenseBonus(grants, 4, defs, 2, 8, 7, TRUE));
    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillAlliedDefenseBonus(grants, 4, defs, 2, 8, 7, TRUE));
}

static void test_allied_defense_invalid_inputs(void)
{
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_ALLIED_LINE_DEFENSE, 3 },
        { 52, SKILL_EFFECT_ALLIED_LINE_DEFENSE, 2 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(NULL, 2, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, NULL, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, -1, defs, 2, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 0, 8, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 0, 7, TRUE));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 8, 256, TRUE));

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 1, defs, 2, 8, 7, TRUE));

    // A malformed second record must also invalidate the valid first grant.
    grants[1].ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 8, 7, TRUE));
    grants[1].ownerId = 7;
    grants[1].skillId = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 8, 7, TRUE));
    grants[1].skillId = 52;
    defs[1].bonus = 0;
    TEST_ASSERT_TRUE(SkillValidateCatalog(grants, 2, defs, 2, NULL, 0) != SKILL_CATALOG_OK);
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 8, 7, TRUE));
    defs[1].bonus = -1;
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 8, 7, TRUE));
    defs[1].bonus = 2;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillAlliedDefenseBonus(grants, 2, defs, 2, 8, 7, TRUE));
}

static void test_back_at_you_percentage_and_rounding(void)
{
    struct SkillDef defs[] = {
        { 39, SKILL_EFFECT_COUNTER_DAMAGE_PERCENT, 50 },
        { 61, SKILL_EFFECT_COUNTER_DAMAGE_PERCENT, 60 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, 7, 39 },
        { SKILL_GRANT_CLASS, 2, 39 },
        { SKILL_GRANT_CLASS, 2, 61 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillBackAtYouBonus(grants, 3, defs, 2, 7, 1, 9));
    TEST_ASSERT_EQUAL_INT(5, SkillBackAtYouBonus(grants, 3, defs, 2, 7, 2, 9));
    TEST_ASSERT_EQUAL_INT(6, SkillBackAtYouBonus(grants, 3, defs, 2, 9, 2, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(grants, 3, defs, 2, 9, 1, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(grants, 3, defs, 2, 7, 2, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(grants, 3, defs, 2, 7, 2, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(grants, 3, defs, 2, 7, 2, 128));
    defs[0].bonus = 100;
    TEST_ASSERT_EQUAL_INT(127, SkillBackAtYouBonus(grants, 3, defs, 2, 7, 2, 127));
}

static void test_back_at_you_rejects_invalid_catalogs(void)
{
    struct SkillDef def = { 39, SKILL_EFFECT_COUNTER_DAMAGE_PERCENT, 101 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 2, 39 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBackAtYouBonus(&grant, 1, &def, 1, 1, 2, 10));
    def.bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    def.bonus = 50;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, &def, 1, NULL, 0));
    grant.ownerId = 256;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ID, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    grant.ownerId = 2;
    grant.source = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
}

static void test_brave_assist_full_hp_boundary_and_grants(void)
{
    struct SkillDef defs[] = {
        { 40, SKILL_EFFECT_FULL_HP_CHAIN_STRIKE, 1 },
        { 66, SKILL_EFFECT_FULL_HP_CHAIN_STRIKE, 1 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CLASS, 6, 40 },
        { SKILL_GRANT_CHARACTER, 2, 66 },
        { SKILL_GRANT_CLASS, 6, 40 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(1, SkillBraveAssistBonus(grants, 3, defs, 2, 2, 6, 1, 1));
    TEST_ASSERT_EQUAL_INT(1, SkillBraveAssistBonus(grants, 3, defs, 2, 2, 3, 127, 127));
    TEST_ASSERT_EQUAL_INT(1, SkillBraveAssistBonus(grants, 3, defs, 2, 7, 6, 30, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 3, defs, 2, 7, 3, 30, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 3, defs, 2, 2, 6, 29, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 3, defs, 2, 2, 6, 31, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 3, defs, 2, 2, 6, 0, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 3, defs, 2, 2, 6, 128, 128));
}

static void test_brave_assist_invalid_catalog_fails_closed(void)
{
    struct SkillDef defs[] = {
        { 40, SKILL_EFFECT_FULL_HP_CHAIN_STRIKE, 1 },
        { 66, SKILL_EFFECT_FULL_HP_CHAIN_STRIKE, 2 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CLASS, 6, 40 },
        { SKILL_GRANT_CHARACTER, 2, 66 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 2, defs, 2, 2, 6, 30, 30));
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 2, defs, 2, 2, 6, 30, 30));
    defs[1].bonus = 1;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 1, defs, 2, 2, 6, 30, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 2, defs, 1, 2, 6, 30, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(NULL, 2, defs, 2, 2, 6, 30, 30));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 2, NULL, 2, 2, 6, 30, 30));
    grants[1].source = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 2, defs, 2, 2, 6, 30, 30));
    grants[1].source = SKILL_GRANT_CHARACTER;
    defs[1].skillId = 40;
    TEST_ASSERT_EQUAL_INT(0, SkillBraveAssistBonus(grants, 2, defs, 2, 2, 6, 30, 30));
}

static void test_careful_aim_uses_strongest_bonus_when_stationary(void)
{
    struct SkillDef defs[] = {
        { 51, SKILL_EFFECT_STATIONARY_HIT, 4 },
        { 52, SKILL_EFFECT_STATIONARY_HIT, 7 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CLASS, 7, 52 }, { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CHARACTER, 8, 51 }, { SKILL_GRANT_CLASS, 7, 51 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(7, SkillCarefulAimBonus(grants, 4, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 4, defs, 2, 8, 7, 1));
    TEST_ASSERT_EQUAL_INT(7, SkillCarefulAimBonus(grants, 4, defs, 2, 1, 7, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillCarefulAimBonus(grants, 4, defs, 2, 8, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 4, defs, 2, 1, 1, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 4, defs, 2, 8, 7, -1));
    defs[0].bonus = 127;
    TEST_ASSERT_EQUAL_INT(127, SkillCarefulAimBonus(grants, 4, defs, 2, 8, 7, 0));
}

static void test_careful_aim_rejects_invalid_catalogs(void)
{
    struct SkillDef defs[] = {
        { 51, SKILL_EFFECT_STATIONARY_HIT, 5 },
        { 52, SKILL_EFFECT_STATIONARY_HIT, 3 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CLASS, 7, 51 }, { SKILL_GRANT_CHARACTER, 8, 52 },
    };

    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(NULL, 2, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 2, NULL, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 2, defs, 2, 0, 7, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 2, defs, 2, 8, 256, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 1, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(grants, 1, defs, 2, NULL, 0));
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 2, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    defs[1].bonus = 1;
    grants[1].source = 254;
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 2, defs, 2, 8, 7, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    grants[1].source = SKILL_GRANT_CHARACTER;
    grants[1].skillId = defs[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillCarefulAimBonus(grants, 2, defs, 2, 8, 7, 0));
}

static void test_chaos_style_restricts_both_styles_and_uses_strongest_grant(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_OPPOSITE_STYLE_SPEED, 3 },
        { 52, SKILL_EFFECT_OPPOSITE_STYLE_SPEED, 5 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CLASS, 7, 52 },
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    int actor;
    int target;

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    for (actor = -1; actor <= 3; actor++)
    {
        for (target = -1; target <= 3; target++)
        {
            int active = (actor == SKILL_STYLE_MAGIC && target == SKILL_STYLE_PHYSICAL)
                || (actor == SKILL_STYLE_PHYSICAL && target == SKILL_STYLE_MAGIC);

            TEST_ASSERT_EQUAL_INT(active ? 5 : 0, SkillChaosStyleBonus(grants, 3, defs, 2, 8, 7, actor, target));
            TEST_ASSERT_EQUAL_INT(active ? 3 : 0, SkillChaosStyleBonus(grants, 3, defs, 2, 8, 1, actor, target));
            TEST_ASSERT_EQUAL_INT(active ? 5 : 0, SkillChaosStyleBonus(grants, 3, defs, 2, 1, 7, actor, target));
            TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 3, defs, 2, 1, 1, actor, target));
        }
    }
}

static void test_chaos_style_invalid_inputs(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_OPPOSITE_STYLE_SPEED, 3 },
        { 52, SKILL_EFFECT_OPPOSITE_STYLE_SPEED, 127 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 8, 51 },
        { SKILL_GRANT_CLASS, 7, 52 },
    };
    int a = SKILL_STYLE_PHYSICAL;
    int b = SKILL_STYLE_MAGIC;

    TEST_ASSERT_EQUAL_INT(127, SkillChaosStyleBonus(grants, 2, defs, 2, 8, 7, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(NULL, 2, defs, 2, 8, 7, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, NULL, 2, 8, 7, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, -1, defs, 2, 8, 7, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, defs, 0, 8, 7, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, defs, 2, 0, 7, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, defs, 2, 8, 256, a, b));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 1, defs, 2, 8, 7, a, b));
    grants[1].source = 99;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, defs, 2, 8, 7, a, b));
    grants[1].source = SKILL_GRANT_CLASS;
    defs[1].bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, defs, 2, 8, 7, a, b));
    defs[1].bonus = 5;
    defs[1].skillId = grants[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(0, SkillChaosStyleBonus(grants, 2, defs, 2, 8, 7, a, b));
}

static void test_clear_the_way_only_reduces_passable_costs_at_distance_zero_or_one(void)
{
    const struct SkillDef defs[] = {
        { 43, SKILL_EFFECT_ALLY_MOVEMENT_COST, 1 },
        { 77, SKILL_EFFECT_ALLY_MOVEMENT_COST, 1 },
    };
    const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, 8, 43 },
        { SKILL_GRANT_CLASS, 7, 43 },
        { SKILL_GRANT_CHARACTER, 8, 77 },
    };
    int distance, cost;

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    for (distance = -1; distance <= 2; distance++)
    {
        for (cost = -1; cost <= 128; cost++)
        {
            int expected = (distance == 0 || distance == 1) && cost > 0 && cost <= 127 ? 1 : cost;
            TEST_ASSERT_EQUAL_INT(expected, SkillClearTheWayCost(grants, 3, defs, 2, 8, 7, distance, cost));
            TEST_ASSERT_EQUAL_INT(expected, SkillClearTheWayCost(grants, 3, defs, 2, 2, 7, distance, cost));
            TEST_ASSERT_EQUAL_INT(expected, SkillClearTheWayCost(grants, 3, defs, 2, 8, 2, distance, cost));
            TEST_ASSERT_EQUAL_INT(cost, SkillClearTheWayCost(grants, 3, defs, 2, 1, 2, distance, cost));
        }
    }
}

static void test_clear_the_way_preserves_cost_for_invalid_grants_and_amounts(void)
{
    struct SkillDef def = { 43, SKILL_EFFECT_ALLY_MOVEMENT_COST, 1 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 7, 43 };
    int i;

    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(NULL, 1, &def, 1, 8, 7, 1, 5));
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(&grant, 1, NULL, 1, 8, 7, 1, 5));
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(&grant, -1, &def, 1, 8, 7, 1, 5));
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(&grant, 1, &def, 0, 8, 7, 1, 5));
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(&grant, 1, &def, 1, 0, 7, 1, 5));
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(&grant, 1, &def, 1, 8, 256, 1, 5));
    grant.skillId++;
    TEST_ASSERT_EQUAL_INT(5, SkillClearTheWayCost(&grant, 1, &def, 1, 8, 7, 1, 5));
    grant.skillId--;
    for (i = -1; i < 128; i++)
    {
        def.bonus = i;
        TEST_ASSERT_EQUAL_INT(i == 1, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0) == SKILL_CATALOG_OK);
        TEST_ASSERT_EQUAL_INT(i == 1 ? 1 : 5, SkillClearTheWayCost(&grant, 1, &def, 1, 8, 7, 1, 5));
    }
}

static void test_convoy_grants_access_once_to_its_holder(void)
{
    const struct SkillDef defs[] = {
        { 91, SKILL_EFFECT_CONVOY_ACCESS, 1 },
        { 92, SKILL_EFFECT_CONVOY_ACCESS, 1 },
        { 93, SKILL_EFFECT_FULL_HP_CHAIN_STRIKE, 1 },
    };
    const struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, 1, 91 },
        { SKILL_GRANT_CLASS, 2, 91 },
        { SKILL_GRANT_CHARACTER, 1, 92 },
        { SKILL_GRANT_CHARACTER, 3, 93 },
    };

    TEST_ASSERT_EQUAL_INT(44, SKILL_CONVOY);
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 4, defs, 3, NULL, 0));
    TEST_ASSERT_EQUAL_INT(1, SkillHasConvoy(grants, 4, defs, 3, 1, 2));
    TEST_ASSERT_EQUAL_INT(1, SkillHasConvoy(grants, 4, defs, 3, 1, 1));
    TEST_ASSERT_EQUAL_INT(1, SkillHasConvoy(grants, 4, defs, 3, 2, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 4, defs, 3, 3, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 4, defs, 3, 0, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 4, defs, 3, 1, 256));
}

static void test_convoy_rejects_invalid_definitions_and_references(void)
{
    struct SkillDef defs[] = {
        { 91, SKILL_EFFECT_CONVOY_ACCESS, 1 },
        { 92, SKILL_EFFECT_CONVOY_ACCESS, 1 },
    };
    struct SkillGrant grants[] = {
        { SKILL_GRANT_CHARACTER, 1, 91 },
        { SKILL_GRANT_CLASS, 2, 92 },
    };
    int i;

    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(NULL, 2, defs, 2, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 2, NULL, 2, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 1, defs, 2, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 2, defs, 1, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, -1, defs, 2, 1, 2));
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 2, defs, 0, 1, 2));
    for (i = -1; i <= 2; ++i)
    {
        defs[1].bonus = i;
        TEST_ASSERT_EQUAL_INT(i == 1, SkillHasConvoy(grants, 2, defs, 2, 1, 2));
        TEST_ASSERT_EQUAL_INT(i == 1 ? SKILL_CATALOG_OK : SKILL_CATALOG_BAD_CONFIG,
            SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    }
    defs[1].bonus = 1;
    grants[1].source = 99;
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 2, defs, 2, 1, 2));
    grants[1].source = SKILL_GRANT_CLASS;
    grants[1].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 2, defs, 2, 1, 2));
    grants[1].ownerId = 2;
    defs[1].skillId = grants[1].skillId = 91;
    TEST_ASSERT_EQUAL_INT(0, SkillHasConvoy(grants, 2, defs, 2, 1, 2));
}

static void test_diffuse_healer_uses_best_grant_and_actual_hp(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_STAFF_HEAL_SHARE, 50 },
        { 52, SKILL_EFFECT_STAFF_HEAL_SHARE, 60 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 7, 51 },
        { SKILL_GRANT_CLASS, 2, 51 },
        { SKILL_GRANT_CLASS, 2, 52 },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 1, 9));
    TEST_ASSERT_EQUAL_INT(5, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 2, 9));
    TEST_ASSERT_EQUAL_INT(6, SkillDiffuseHealerAmount(grants, 3, defs, 2, 9, 2, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(grants, 3, defs, 2, 9, 1, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 2, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 2, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 2, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 2, 128));
    defs[0].bonus = 100;
    TEST_ASSERT_EQUAL_INT(127, SkillDiffuseHealerAmount(grants, 3, defs, 2, 7, 2, 127));
}

static void test_diffuse_healer_rejects_invalid_catalogs(void)
{
    struct SkillDef def = { 45, SKILL_EFFECT_STAFF_HEAL_SHARE, 101 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 2, 45 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(&grant, 1, &def, 1, 1, 2, 10));
    def.bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    def.bonus = 1;
    TEST_ASSERT_EQUAL_INT(1, SkillDiffuseHealerAmount(&grant, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(NULL, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(&grant, 1, NULL, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(&grant, 1, &def, 1, 1, 0, 100));
    grant.skillId = 46;
    TEST_ASSERT_EQUAL_INT(0, SkillDiffuseHealerAmount(&grant, 1, &def, 1, 1, 2, 100));
}

static void test_divine_spirit_shortens_the_meter_once_per_unit(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_ENGAGE_METER_REDUCTION, 1 },
        { 52, SKILL_EFFECT_ENGAGE_METER_REDUCTION, 1 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 3, 51 },
        { SKILL_GRANT_CLASS, 2, 52 },
        { SKILL_GRANT_CHARACTER, 3, 51 },
    };

    TEST_ASSERT_EQUAL_INT(46, SKILL_DIVINE_SPIRIT);
    TEST_ASSERT_EQUAL_INT(7, SkillDivineSpiritCapacity(grants, 3, defs, 2, 3, 2));
    TEST_ASSERT_EQUAL_INT(7, SkillDivineSpiritCapacity(grants, 3, defs, 2, 3, 1));
    TEST_ASSERT_EQUAL_INT(7, SkillDivineSpiritCapacity(grants, 3, defs, 2, 4, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 3, defs, 2, 4, 1));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 3, defs, 2, 0, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 3, defs, 2, 3, 256));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
}

static void test_divine_spirit_invalid_data_keeps_the_standard_capacity(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_ENGAGE_METER_REDUCTION, 1 },
        { 52, SKILL_EFFECT_ENGAGE_METER_REDUCTION, 1 },
    };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 3, 51 },
        { SKILL_GRANT_CLASS, 2, 52 },
    };
    int i;

    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(NULL, 2, defs, 2, 3, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 2, NULL, 2, 3, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, -1, defs, 2, 3, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 1, defs, 2, 3, 2));
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 2, defs, 1, 3, 2));
    for (i = -1; i <= 2; i++)
    {
        defs[1].bonus = i;
        TEST_ASSERT_EQUAL_INT(i == 1 ? 7 : 8, SkillDivineSpiritCapacity(grants, 2, defs, 2, 3, 2));
        TEST_ASSERT_EQUAL_INT(i == 1 ? SKILL_CATALOG_OK : SKILL_CATALOG_BAD_CONFIG,
            SkillValidateCatalog(grants, 2, defs, 2, NULL, 0));
    }
    defs[1].bonus = 1;
    grants[1].source = 99;
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 2, defs, 2, 3, 2));
    grants[1].source = SKILL_GRANT_CLASS;
    grants[1].ownerId = 0;
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 2, defs, 2, 3, 2));
    grants[1].ownerId = 2;
    defs[1].skillId = grants[1].skillId = 51;
    TEST_ASSERT_EQUAL_INT(8, SkillDivineSpiritCapacity(grants, 2, defs, 2, 3, 2));
}

static void test_golden_lotus_rounds_remaining_damage_down_once(void)
{
    struct SkillDef defs[] =
    {
        { 47, SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION, 50 },
        { 52, SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION, 60 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 7, 47 },
        { SKILL_GRANT_CLASS, 2, 47 },
        { SKILL_GRANT_CLASS, 2, 52 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 1, 9));
    TEST_ASSERT_EQUAL_INT(3, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 2, 9));
    TEST_ASSERT_EQUAL_INT(4, SkillGoldenLotusDamage(grants, 3, defs, 2, 9, 2, 10));
    TEST_ASSERT_EQUAL_INT(10, SkillGoldenLotusDamage(grants, 3, defs, 2, 9, 1, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 2, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 2, 0));
    TEST_ASSERT_EQUAL_INT(-1, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 2, -1));
    TEST_ASSERT_EQUAL_INT(128, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 2, 128));
    defs[0].bonus = 100;
    TEST_ASSERT_EQUAL_INT(0, SkillGoldenLotusDamage(grants, 3, defs, 2, 7, 2, 127));
}

static void test_golden_lotus_preserves_damage_on_bad_input(void)
{
    struct SkillDef def = { 47, SKILL_EFFECT_PHYSICAL_DAMAGE_REDUCTION, 101 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 2, 47 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(10, SkillGoldenLotusDamage(&grant, 1, &def, 1, 1, 2, 10));
    def.bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    def.bonus = 1;
    TEST_ASSERT_EQUAL_INT(99, SkillGoldenLotusDamage(&grant, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(100, SkillGoldenLotusDamage(NULL, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(100, SkillGoldenLotusDamage(&grant, 1, NULL, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(100, SkillGoldenLotusDamage(&grant, 1, &def, 1, 1, 0, 100));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, &def, 1, NULL, 0));
    grant.skillId = 46;
    TEST_ASSERT_EQUAL_INT(100, SkillGoldenLotusDamage(&grant, 1, &def, 1, 1, 2, 100));
}

static void test_hobble_checks_both_grant_sources_once(void)
{
    struct SkillDef def = { 49, SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY, 2 };
    struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CLASS, 7, 49 },
        { SKILL_GRANT_CHARACTER, 1, 49 },
        { SKILL_GRANT_CHARACTER, 1, 49 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(2, SkillHobblePenalty(grants, 3, &def, 1, 1, 7));
    TEST_ASSERT_EQUAL_INT(2, SkillHobblePenalty(grants, 3, &def, 1, 2, 7));
    TEST_ASSERT_EQUAL_INT(2, SkillHobblePenalty(grants, 3, &def, 1, 1, 8));
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(grants, 3, &def, 1, 2, 8));
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(NULL, 3, &def, 1, 1, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(grants, 3, NULL, 1, 1, 7));
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(grants, 3, &def, 1, 1, 0));
}

static void test_hobble_rejects_malformed_definitions_and_grants(void)
{
    struct SkillDef def = { 49, SKILL_EFFECT_KNIFE_MOVEMENT_PENALTY, 2 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 1, 49 };
    int i;

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalog(NULL, 0, &def, 1, NULL, 0));
    for (i = -1; i <= 3; i++)
    {
        def.bonus = i;
        TEST_ASSERT_EQUAL_INT(i == 2 ? 2 : 0, SkillHobblePenalty(&grant, 1, &def, 1, 1, 1));
        TEST_ASSERT_EQUAL_INT(i == 2 ? SKILL_CATALOG_OK : SKILL_CATALOG_BAD_CONFIG,
            SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    }
    def.bonus = 2;
    grant.ownerId = 0;
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(&grant, 1, &def, 1, 1, 1));
    grant.ownerId = 1;
    grant.skillId = 50;
    TEST_ASSERT_EQUAL_INT(0, SkillHobblePenalty(&grant, 1, &def, 1, 1, 1));
}

static void test_grasping_void_uses_best_grant_and_foe_power(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_TOME_FOE_POWER_PERCENT, 50 },
        { 52, SKILL_EFFECT_TOME_FOE_POWER_PERCENT, 60 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 7, 51 },
        { SKILL_GRANT_CLASS, 2, 51 },
        { SKILL_GRANT_CLASS, 2, 52 },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 1, 9));
    TEST_ASSERT_EQUAL_INT(5, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 2, 9));
    TEST_ASSERT_EQUAL_INT(6, SkillGraspingVoidBonus(grants, 3, defs, 2, 9, 2, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(grants, 3, defs, 2, 9, 1, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 2, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 2, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 2, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 2, 128));
    defs[0].bonus = 100;
    TEST_ASSERT_EQUAL_INT(127, SkillGraspingVoidBonus(grants, 3, defs, 2, 7, 2, 127));
}

static void test_grasping_void_rejects_invalid_catalogs(void)
{
    struct SkillDef def = { 48, SKILL_EFFECT_TOME_FOE_POWER_PERCENT, 101 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 2, 48 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(&grant, 1, &def, 1, 1, 2, 10));
    def.bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    def.bonus = 1;
    TEST_ASSERT_EQUAL_INT(1, SkillGraspingVoidBonus(&grant, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(NULL, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(&grant, 1, NULL, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(&grant, 1, &def, 1, 1, 0, 100));
    grant.skillId = 46;
    TEST_ASSERT_EQUAL_INT(0, SkillGraspingVoidBonus(&grant, 1, &def, 1, 1, 2, 100));
}

static void test_ignis_uses_best_grant_and_own_power(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_OWN_POWER_PERCENT, 50 },
        { 52, SKILL_EFFECT_OWN_POWER_PERCENT, 60 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 7, 51 },
        { SKILL_GRANT_CLASS, 2, 51 },
        { SKILL_GRANT_CLASS, 2, 52 },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(4, SkillIgnisBonus(grants, 3, defs, 2, 7, 1, 9));
    TEST_ASSERT_EQUAL_INT(5, SkillIgnisBonus(grants, 3, defs, 2, 7, 2, 9));
    TEST_ASSERT_EQUAL_INT(6, SkillIgnisBonus(grants, 3, defs, 2, 9, 2, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(grants, 3, defs, 2, 9, 1, 10));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(grants, 3, defs, 2, 7, 2, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(grants, 3, defs, 2, 7, 2, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(grants, 3, defs, 2, 7, 2, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(grants, 3, defs, 2, 7, 2, 128));
    defs[0].bonus = 100;
    TEST_ASSERT_EQUAL_INT(127, SkillIgnisBonus(grants, 3, defs, 2, 7, 2, 127));
}

static void test_ignis_rejects_invalid_catalogs(void)
{
    struct SkillDef def = { 50, SKILL_EFFECT_OWN_POWER_PERCENT, 101 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 2, 50 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(&grant, 1, &def, 1, 1, 2, 10));
    def.bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    def.bonus = 1;
    TEST_ASSERT_EQUAL_INT(1, SkillIgnisBonus(&grant, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(NULL, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(&grant, 1, NULL, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(&grant, 1, &def, 1, 1, 0, 100));
    grant.skillId = 46;
    TEST_ASSERT_EQUAL_INT(0, SkillIgnisBonus(&grant, 1, &def, 1, 1, 2, 100));
}

static void test_luna_retains_odd_points_and_uses_one_grant(void)
{
    struct SkillDef defs[] =
    {
        { 51, SKILL_EFFECT_DEFENSE_PIERCE_PERCENT, 50 },
        { 52, SKILL_EFFECT_DEFENSE_PIERCE_PERCENT, 60 },
    };
    const struct SkillGrant grants[] =
    {
        { SKILL_GRANT_CHARACTER, 7, 51 },
        { SKILL_GRANT_CLASS, 2, 51 },
        { SKILL_GRANT_CLASS, 2, 52 },
    };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalog(grants, 3, defs, 2, NULL, 0));
    TEST_ASSERT_EQUAL_INT(5, SkillLunaDefense(grants, 3, defs, 2, 7, 1, 9));
    TEST_ASSERT_EQUAL_INT(4, SkillLunaDefense(grants, 3, defs, 2, 7, 2, 9));
    TEST_ASSERT_EQUAL_INT(4, SkillLunaDefense(grants, 3, defs, 2, 9, 2, 10));
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDefense(grants, 3, defs, 2, 9, 1, 10));
    TEST_ASSERT_EQUAL_INT(1, SkillLunaDefense(grants, 3, defs, 2, 7, 2, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillLunaDefense(grants, 3, defs, 2, 7, 2, 0));
    TEST_ASSERT_EQUAL_INT(-1, SkillLunaDefense(grants, 3, defs, 2, 7, 2, -1));
    TEST_ASSERT_EQUAL_INT(32768, SkillLunaDefense(grants, 3, defs, 2, 7, 2, 32768));
    defs[0].bonus = 100;
    TEST_ASSERT_EQUAL_INT(0, SkillLunaDefense(grants, 3, defs, 2, 7, 2, 32767));
}

static void test_luna_preserves_defense_for_invalid_catalogs(void)
{
    struct SkillDef def = { 51, SKILL_EFFECT_DEFENSE_PIERCE_PERCENT, 101 };
    struct SkillGrant grant = { SKILL_GRANT_CLASS, 2, 51 };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    TEST_ASSERT_EQUAL_INT(10, SkillLunaDefense(&grant, 1, &def, 1, 1, 2, 10));
    def.bonus = 0;
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalog(&grant, 1, &def, 1, NULL, 0));
    def.bonus = 1;
    TEST_ASSERT_EQUAL_INT(99, SkillLunaDefense(&grant, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(100, SkillLunaDefense(NULL, 1, &def, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(100, SkillLunaDefense(&grant, 1, NULL, 1, 1, 2, 100));
    TEST_ASSERT_EQUAL_INT(100, SkillLunaDefense(&grant, 1, &def, 1, 1, 0, 100));
    grant.skillId = 46;
    TEST_ASSERT_EQUAL_INT(100, SkillLunaDefense(&grant, 1, &def, 1, 1, 2, 100));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_divine_spirit_shortens_the_meter_once_per_unit);
    RUN_TEST(test_divine_spirit_invalid_data_keeps_the_standard_capacity);
    RUN_TEST(test_golden_lotus_rounds_remaining_damage_down_once);
    RUN_TEST(test_golden_lotus_preserves_damage_on_bad_input);
    RUN_TEST(test_clear_the_way_only_reduces_passable_costs_at_distance_zero_or_one);
    RUN_TEST(test_clear_the_way_preserves_cost_for_invalid_grants_and_amounts);
    RUN_TEST(test_diffuse_healer_uses_best_grant_and_actual_hp);
    RUN_TEST(test_diffuse_healer_rejects_invalid_catalogs);
    RUN_TEST(test_hobble_checks_both_grant_sources_once);
    RUN_TEST(test_hobble_rejects_malformed_definitions_and_grants);
    RUN_TEST(test_grasping_void_uses_best_grant_and_foe_power);
    RUN_TEST(test_grasping_void_rejects_invalid_catalogs);
    RUN_TEST(test_ignis_uses_best_grant_and_own_power);
    RUN_TEST(test_ignis_rejects_invalid_catalogs);
    RUN_TEST(test_luna_retains_odd_points_and_uses_one_grant);
    RUN_TEST(test_luna_preserves_defense_for_invalid_catalogs);
    RUN_TEST(test_brave_assist_full_hp_boundary_and_grants);
    RUN_TEST(test_brave_assist_invalid_catalog_fails_closed);
    RUN_TEST(test_careful_aim_uses_strongest_bonus_when_stationary);
    RUN_TEST(test_careful_aim_rejects_invalid_catalogs);
    RUN_TEST(test_chaos_style_restricts_both_styles_and_uses_strongest_grant);
    RUN_TEST(test_chaos_style_invalid_inputs);
    RUN_TEST(test_convoy_grants_access_once_to_its_holder);
    RUN_TEST(test_convoy_rejects_invalid_definitions_and_references);
    RUN_TEST(test_air_raid_uses_strongest_passability_bonus);
    RUN_TEST(test_air_raid_rejects_invalid_catalogs);
    RUN_TEST(test_back_at_you_percentage_and_rounding);
    RUN_TEST(test_back_at_you_rejects_invalid_catalogs);
    RUN_TEST(test_verdant_faith_adjacency);
    RUN_TEST(test_verdant_faith_catalog);
    RUN_TEST(test_item_heal_aura_uses_strongest_grant_once);
    RUN_TEST(test_item_heal_aura_rounding_and_neutral_inputs);
    RUN_TEST(test_item_heal_aura_rejects_bad_catalogs_in_either_order);
    RUN_TEST(test_item_heal_aura_includes_percent_limits_and_saturates);
    RUN_TEST(test_item_heal_aura_catalog_validation);
    RUN_TEST(test_shared_item_heal_uses_highest_matching_percentage_once);
    RUN_TEST(test_shared_item_heal_boundaries_and_invalid_neutral_inputs);
    RUN_TEST(test_shared_item_heal_rejects_bad_catalogs_in_either_order);
    RUN_TEST(test_shared_item_heal_catalog_validation);
    RUN_TEST(test_class_growth_uses_strongest_grant_once);
    RUN_TEST(test_class_growth_neutral_for_empty_or_invalid_inputs);
    RUN_TEST(test_class_growth_malformed_grants_disable_all_multipliers);
    RUN_TEST(test_class_growth_requires_unique_granted_multipliers_above_one);
    RUN_TEST(test_male_foe_hit_uses_holder_grant_and_female_flag);
    RUN_TEST(test_male_foe_hit_class_grant_and_duplicate_grants);
    RUN_TEST(test_male_foe_hit_rejects_nonnegative_and_duplicate_defs);
    RUN_TEST(test_male_foe_hit_ignores_conflicting_definitions_in_either_order);
    RUN_TEST(test_male_foe_hit_catalog_validation);
    RUN_TEST(test_initiator_counter_hit_requires_counter_and_weapon);
    RUN_TEST(test_initiator_counter_hit_class_grant_and_duplicate_grants);
    RUN_TEST(test_initiator_counter_hit_rejects_nonpositive_and_duplicate_defs);
    RUN_TEST(test_fair_fight_invalid_grant_cancels_the_bonus_in_either_order);
    RUN_TEST(test_fair_fight_rejects_ungranted_companion_definition);
    RUN_TEST(test_initiator_counter_hit_catalog_validation);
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
    RUN_TEST(test_phase_heal_flat_single_config_is_valid);
    RUN_TEST(test_phase_heal_percent_boundary_configs_are_valid);
    RUN_TEST(test_phase_heal_all_target_flat_config_is_valid);
    RUN_TEST(test_phase_heal_invalid_target_mode_rejected);
    RUN_TEST(test_phase_heal_invalid_heal_mode_rejected);
    RUN_TEST(test_phase_heal_zero_percent_rejected);
    RUN_TEST(test_phase_heal_over_100_percent_rejected);
    RUN_TEST(test_phase_heal_zero_or_negative_flat_rejected);
    RUN_TEST(test_invalid_catalog_bad_ref);
    RUN_TEST(test_duplicate_definition_catalog);
    RUN_TEST(test_duplicate_crit_effect_catalog);
    RUN_TEST(test_crit_skill_without_effect_rejected);
    RUN_TEST(test_crit_effect_for_non_crit_skill_rejected);
    RUN_TEST(test_empty_catalog_valid);
    RUN_TEST(test_definitions_validated_without_grants);
    RUN_TEST(test_grants_without_definitions_rejected);
    RUN_TEST(test_trace_records_match_condition_delta);
    RUN_TEST(test_trace_records_duplicate);
    RUN_TEST(test_null_trace_result_identical);
    RUN_TEST(test_full_trace_overflows_without_changing_result);
    RUN_TEST(test_trace_disabled_enabled_full_equivalence);
    RUN_TEST(test_evaluator_is_pure);
    RUN_TEST(test_mixed_catalog_validates);
    RUN_TEST(test_mixed_catalog_ownership);
    RUN_TEST(test_mixed_catalog_crit_evaluation);
    RUN_TEST(test_mixed_catalog_ally_heal_trace_is_silent);
    RUN_TEST(test_mixed_catalog_unit_owning_both_skills);
    RUN_TEST(test_mixed_catalog_duplicate_grants_do_not_double_count);
    RUN_TEST(test_mixed_catalog_undefined_reference_still_rejected);
    RUN_TEST(test_boundary_255_256_257_grants_agree);
    RUN_TEST(test_boundary_invalid_final_grant_traced);
    RUN_TEST(test_negative_grant_counts_safe);
    RUN_TEST(test_empty_grant_tables_with_valid_registry);
    RUN_TEST(test_zero_id_registry_entry_rejected);
    RUN_TEST(test_zero_id_cannot_award_crit_bonus);
    RUN_TEST(test_zero_id_grant_rejected);
    RUN_TEST(test_zero_id_crit_effect_rejected);
    RUN_TEST(test_unknown_effect_kind_rejected);
    RUN_TEST(test_known_effect_kinds_still_valid);
    RUN_TEST(test_null_table_with_positive_count_rejected);
    RUN_TEST(test_get_behind_me_strongest_grant_once_in_both_orders);
    RUN_TEST(test_get_behind_me_neutral_bounds_and_malformed_definitions);
    RUN_TEST(test_get_behind_me_rejects_bad_grants_atomically_in_both_orders);
    RUN_TEST(test_get_behind_me_catalog_and_full_validation);
    RUN_TEST(test_knightly_escort_strongest_grant_once_in_both_orders);
    RUN_TEST(test_knightly_escort_neutral_bounds_and_malformed_definitions);
    RUN_TEST(test_knightly_escort_rejects_bad_grants_atomically_in_both_orders);
    RUN_TEST(test_knightly_escort_catalog_and_full_validation);
    RUN_TEST(test_make_a_killing_strongest_grant_once_in_both_orders);
    RUN_TEST(test_make_a_killing_neutral_bounds_and_malformed_definitions);
    RUN_TEST(test_make_a_killing_rejects_bad_grants_atomically_in_both_orders);
    RUN_TEST(test_make_a_killing_catalog_and_full_validation);
    RUN_TEST(test_wait_resistance_stacks_distinct_ids_once);
    RUN_TEST(test_wait_resistance_amount_and_id_boundaries);
    RUN_TEST(test_wait_resistance_malformed_definitions_and_grants_are_inert);
    RUN_TEST(test_wait_strength_stacks_distinct_ids_once);
    RUN_TEST(test_wait_strength_amount_and_id_boundaries);
    RUN_TEST(test_wait_strength_malformed_definitions_and_grants_are_inert);
    RUN_TEST(test_moved_to_tears_strongest_grant_once_and_bounds);
    RUN_TEST(test_moved_to_tears_malformed_catalogs_are_atomic);
    RUN_TEST(test_moved_to_tears_catalog_coexists_with_meditation);
    RUN_TEST(test_not_quite_grants_and_bounds);
    RUN_TEST(test_not_quite_invalid_inputs);
    RUN_TEST(test_party_animal_grants_and_bounds);
    RUN_TEST(test_party_animal_invalid_inputs);
    RUN_TEST(test_racket_of_solm_grants_and_bounds);
    RUN_TEST(test_racket_of_solm_invalid_inputs);
    RUN_TEST(test_seconds_luck_grants_and_invalid_data);
    RUN_TEST(test_share_spoils_grants_and_bounds);
    RUN_TEST(test_share_spoils_invalid_inputs);
    RUN_TEST(test_single_minded_strongest_repeat_and_invalid_inputs);
    RUN_TEST(test_stunning_smile_grants_and_bounds);
    RUN_TEST(test_stunning_smile_invalid_inputs);
    RUN_TEST(test_trained_to_kill_grants_and_bounds);
    RUN_TEST(test_trained_to_kill_invalid_inputs);
    RUN_TEST(test_weapon_insight_compares_rank_tiers_and_takes_strongest);
    RUN_TEST(test_weapon_insight_invalid_inputs);
    RUN_TEST(test_will_to_win_grants_and_bounds);
    RUN_TEST(test_will_to_win_invalid_inputs);
    RUN_TEST(test_allied_defense_requires_a_line_and_uses_the_strongest_grant);
    RUN_TEST(test_allied_defense_invalid_inputs);
    return UNITY_END();
}