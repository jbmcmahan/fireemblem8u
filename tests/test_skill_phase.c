// Host tests for the pure phase-healing resolver (single-target flat
// healing and all-target percentage healing).
// The resolver reads its parameters only, combines offers per recipient,
// caps once at missing HP, and publishes atomically: on any error *outCount
// is 0 and the result rows are untouched. Scratch may change on failure.
#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_phase.h"
#include "engine_mechanics/skill_target.h"
#include "engine_mechanics/skill_condition.h"

// Internal (non-public) helper from src/engine_mechanics/skill_phase.c,
// declared here so the combination rules can be tested directly with
// unequal contributions in both orders.
s32 SkillPhaseCombineAmount(s32 running, s32 incoming, u8 combinePolicy);

void setUp(void) {}
void tearDown(void) {}

#define SENTINEL 0xBEEF

static struct SkillTargetCandidate cand(int id, int x, int y, int cur, int max)
{
    struct SkillTargetCandidate c;
    c.depId = (u16) id;
    c.x = (s16) x;
    c.y = (s16) y;
    c.currentHp = (s16) cur;
    c.effectiveMaxHp = (s16) max;
    c.excluded = SKILL_TARGET_EXCL_NONE;
    return c;
}

static struct SkillPhaseConfig pcfg(int combinePolicy, int amount)
{
    struct SkillPhaseConfig c;
    c.rangeMin = 1;
    c.rangeMax = 5;
    c.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    c.combinePolicy = (u8) combinePolicy;
    c.healAmount = (s16) amount;
    c.targetMode = SKILL_PHASE_TARGET_SINGLE;
    c.healMode = SKILL_PHASE_HEAL_FLAT;
    c.healPercent = 0;
    return c;
}

static struct SkillPhaseConfig pcur(int combinePolicy, int percent)
{
    struct SkillPhaseConfig c;
    c.rangeMin = 1;
    c.rangeMax = 2;
    c.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    c.combinePolicy = (u8) combinePolicy;
    c.healAmount = 0;
    c.targetMode = SKILL_PHASE_TARGET_ALL_IN_RANGE;
    c.healMode = SKILL_PHASE_HEAL_PERCENT_MAX;
    c.healPercent = (u8) percent;
    return c;
}

static void check_change(const struct SkillPhaseChange * ch, u16 id, int delta)
{
    TEST_ASSERT_EQUAL_UINT16(id, ch->depId);
    TEST_ASSERT_EQUAL_INT(delta, ch->delta);
}

// Seed an error-path observation: count with 99, rows with sentinels.
static void seed_out(s32 * count, struct SkillPhaseChange * rows, s32 n)
{
    s32 i;
    *count = 99;
    for (i = 0; i < n; i++)
    {
        rows[i].depId = SENTINEL;
        rows[i].delta = (s16) SENTINEL;
    }
}

static void check_out_untouched(s32 count, const struct SkillPhaseChange * rows, s32 n)
{
    s32 i;
    TEST_ASSERT_EQUAL_INT(0, count);
    for (i = 0; i < n; i++)
    {
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, rows[i].depId, "depId");
        TEST_ASSERT_EQUAL_INT_MESSAGE((s16) SENTINEL, rows[i].delta, "delta");
    }
}

// Healthy A and B, Eirika at 30%, Seth missing more. Both medics sit two
// steps from Eirika and three from Seth.
static void seed_medic_fixture(struct SkillTargetCandidate * roster)
{
    roster[0] = cand(1, 2, 2, 30, 30);  // A
    roster[1] = cand(2, 6, 2, 28, 28);  // B
    roster[2] = cand(3, 4, 2, 6, 20);   // Eirika, lower fraction
    roster[3] = cand(4, 4, 3, 13, 30);  // Seth, more missing HP
}

// Run a valid case with forward/reversed owners crossed with forward/reversed
// roster (four combinations) and check the ordered rows, the count, and that
// unused output slots stay untouched. Reversing two distinct results forces
// at least some calls to reorder.
static void run_valid_case_all_orders(
    struct SkillTargetCandidate * roster, s32 rosterCount,
    u16 * owners, s32 ownerCount,
    struct SkillPhaseConfig config,
    struct SkillPhaseOffer * scratch, s32 scratchCapacity,
    const u16 * expectIds, const s32 * expectDeltas, s32 expectCount)
{
    struct SkillTargetCandidate revRoster[8];
    u16 revOwners[8];
    struct SkillPhaseChange rows[8];
    int ro;
    int oo;
    int i;

    for (i = 0; i < rosterCount; i++)
        revRoster[rosterCount - 1 - i] = roster[i];
    for (i = 0; i < ownerCount; i++)
        revOwners[ownerCount - 1 - i] = owners[i];

    for (ro = 0; ro < 2; ro++)
    {
        for (oo = 0; oo < 2; oo++)
        {
            struct SkillTargetCandidate * useRoster = (ro == 0) ? roster : revRoster;
            u16 * useOwners = (oo == 0) ? owners : revOwners;
            s32 count = 99;
            enum SkillPhaseResult r;

            for (i = 0; i < 8; i++)
            {
                rows[i].depId = SENTINEL;
                rows[i].delta = (s16) SENTINEL;
            }

            r = SkillResolvePhaseHealing(&config, useOwners, ownerCount,
                                         useRoster, rosterCount, scratch,
                                         scratchCapacity, rows, 8, &count);
            TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
            TEST_ASSERT_EQUAL_INT(expectCount, count);

            for (i = 0; i < expectCount; i++)
                check_change(&rows[i], expectIds[i], expectDeltas[i]);
            for (i = expectCount; i < 8; i++)
            {
                TEST_ASSERT_EQUAL_UINT16(SENTINEL, rows[i].depId);
                TEST_ASSERT_EQUAL_INT((s16) SENTINEL, rows[i].delta);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Acceptance cases
// ---------------------------------------------------------------------------

static void test_two_medic_lowest_fraction_single_row(void)
{
    // Eirika 6/20 (30%) and Seth 13/30 (~43%): both medics choose Eirika.
    // SUM caps one increase at her missing 14; Seth gets zero.
    struct SkillTargetCandidate forward[] = {
        cand(1, 2, 2, 30, 30),  // Medic A, healthy
        cand(2, 6, 2, 28, 28),  // Medic B, healthy
        cand(3, 4, 2, 6, 20),   // Eirika
        cand(4, 4, 3, 13, 30),  // Seth
    };
    struct SkillTargetCandidate reversed[] = {
        cand(4, 4, 3, 13, 30),
        cand(3, 4, 2, 6, 20),
        cand(2, 6, 2, 28, 28),
        cand(1, 2, 2, 30, 30),
    };
    u16 ownersForward[] = { 1, 2 };
    u16 ownersReversed[] = { 2, 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[4];
    struct SkillTargetCandidate rosterBefore[4];
    s32 count = 99;
    enum SkillPhaseResult r;

    memcpy(rosterBefore, forward, sizeof(forward));

    r = SkillResolvePhaseHealing(&c, ownersForward, 2, forward, 4,
                                 scratch, 2, rows, 4, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);

    // Reverse owners and roster independently: identical result.
    count = 99;
    r = SkillResolvePhaseHealing(&c, ownersForward, 2, reversed, 4,
                                 scratch, 2, rows, 4, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);

    count = 99;
    r = SkillResolvePhaseHealing(&c, ownersReversed, 2, forward, 4,
                                 scratch, 2, rows, 4, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);

    count = 99;
    r = SkillResolvePhaseHealing(&c, ownersReversed, 2, reversed, 4,
                                 scratch, 2, rows, 4, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);

    TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, forward, sizeof(forward)));
}

static void test_sum_and_highest_differ(void)
{
    // One ally at 5/50, two distinct medics: SUM gives 40, HIGHEST 20.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 5, 50),
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    struct SkillPhaseConfig sum = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseConfig highest = pcfg(SKILL_PHASE_COMBINE_HIGHEST, 20);
    s32 count;
    enum SkillPhaseResult r;

    count = 99;
    r = SkillResolvePhaseHealing(&sum, owners, 2, roster, 3,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 40);

    count = 99;
    r = SkillResolvePhaseHealing(&highest, owners, 2, roster, 3,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 20);
}

static void test_duplicate_owner_counts_once(void)
{
    // Personal and class grants may repeat an ID. One medic listed twice
    // offers 20; adding a second distinct medic under SUM gives 40.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 5, 50),
    };
    u16 once[] = { 1, 1 };
    u16 twice[] = { 1, 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, once, 2, roster, 3,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 20);

    count = 99;
    r = SkillResolvePhaseHealing(&c, twice, 3, roster, 3,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 40);
}

static void test_terrain_healed_patient_skipped(void)
{
    // After terrain healing Eirika is full and skipped by the unchanged
    // wounded condition; both medics choose Seth at 42/50 once for 8.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 30, 30),  // Eirika, full
        cand(4, 4, 3, 42, 50),  // Seth
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 4, 8);
}

static void test_split_patients_deployment_order(void)
{
    // Eirika 6/20 at (0, 2), Seth 13/30 at (8, 2). Medic A at (2, 2)
    // reaches only Eirika; medic B at (6, 2) only Seth. Rows publish in
    // ascending unsigned deployment order: +14 then +17.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 0, 2, 6, 20),
        cand(4, 8, 2, 13, 30),
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(2, count);
    check_change(&rows[0], 3, 14);
    check_change(&rows[1], 4, 17);
}

static void test_split_patients_one_slot_rejects_batch(void)
{
    // Same batch with room for only one result: reject the whole batch,
    // leave the count at zero and every row byte-identical.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 0, 2, 6, 20),
        cand(4, 8, 2, 13, 30),
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 2);
}

static void test_mutual_healing_between_injured_medic(void)
{
    // Medics at 12/30 and 11/25 with no other allies heal one another:
    // medic 1 (40%) heals medic 2 for min(20, 14) = 14; medic 2 heals
    // medic 1 for min(20, 18) = 18. Rows: +18 on ID 1, +14 on ID 2.
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 2, 12, 30),
        cand(2, 5, 2, 11, 25),
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 2,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(2, count);
    check_change(&rows[0], 1, 18);
    check_change(&rows[1], 2, 14);
}

static void test_empty_owner_list_succeeds(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 4, 2, 6, 20),
    };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, NULL, 0, roster, 2,
                                 NULL, 0, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(0, count);
    check_out_untouched(count, rows, 2);
}

static void test_no_eligible_patient_succeeds_empty(void)
{
    // Owners exist but every ally is healthy: a valid empty result with no
    // stale changes.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 4, 2, 20, 20),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 2,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(0, count);
    check_out_untouched(count, rows, 2);
}

// ---------------------------------------------------------------------------
// Stacking with the Blood Fury evaluator
// ---------------------------------------------------------------------------

// Apply the single published delta to a fresh combat snapshot and ask the
// unchanged evaluator for the raw Crit bonus. Blood Fury: wounded, +10.
static s32 blood_fury_after(const struct SkillPhaseChange * ch)
{
    struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, 2, 1 } };
    struct SkillDef defs[] = { { 1, SKILL_EFFECT_RAW_CRIT } };
    struct SkillCritEffect crit[] = { { 1, 10, SKILL_COND_WOUNDED } };
    struct SkillCritContext ctx;

    ctx.charId = 2;
    ctx.classId = 0;
    ctx.currentHp = (s8) (13 + ch->delta);
    ctx.effectiveMaxHp = 30;
    return SkillEvalRawCritBonus(grants, 1, defs, 1, crit, 1, &ctx, NULL);
}

static void test_stacking_sum_restores_full_then_crit_off(void)
{
    // Seth alone at 13/30, two medics each offering 10. SUM totals 20 and
    // caps at the missing 17, restoring him to full: Blood Fury reads 0.
    struct SkillTargetCandidate roster[] = {
        cand(1, 3, 2, 30, 30),
        cand(2, 4, 3, 13, 30),
        cand(3, 5, 2, 30, 30),
    };
    u16 owners[] = { 1, 3 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 10);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[1];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 3,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 2, 17);
    TEST_ASSERT_EQUAL_INT(0, blood_fury_after(&rows[0]));
}

static void test_stacking_highest_partial_then_crit_on(void)
{
    // Same inputs under HIGHEST: one offer of 10 wins, Seth stays wounded
    // at 23/30 and Blood Fury gives +10 raw Crit.
    struct SkillTargetCandidate roster[] = {
        cand(1, 3, 2, 30, 30),
        cand(2, 4, 3, 13, 30),
        cand(3, 5, 2, 30, 30),
    };
    u16 owners[] = { 1, 3 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_HIGHEST, 10);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[1];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 3,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 2, 10);
    TEST_ASSERT_EQUAL_INT(10, blood_fury_after(&rows[0]));
}

static void test_combine_helper_unequal_amounts_both_orders(void)
{
    // Two ordinary resolver calls share one configured amount, so unequal
    // contributions are verified against the production helper directly.
    TEST_ASSERT_EQUAL_INT(15, SkillPhaseCombineAmount(15, 5, SKILL_PHASE_COMBINE_HIGHEST));
    TEST_ASSERT_EQUAL_INT(15, SkillPhaseCombineAmount(5, 15, SKILL_PHASE_COMBINE_HIGHEST));
    TEST_ASSERT_EQUAL_INT(20, SkillPhaseCombineAmount(15, 5, SKILL_PHASE_COMBINE_SUM));
    TEST_ASSERT_EQUAL_INT(20, SkillPhaseCombineAmount(5, 15, SKILL_PHASE_COMBINE_SUM));

    // Two 20,000 offers total 40,000 before the HP cap (s32 is wide enough).
    TEST_ASSERT_EQUAL_INT(40000, SkillPhaseCombineAmount(20000, 20000, SKILL_PHASE_COMBINE_SUM));
    TEST_ASSERT_EQUAL_INT(20000, SkillPhaseCombineAmount(20000, 20000, SKILL_PHASE_COMBINE_HIGHEST));
}

// ---------------------------------------------------------------------------
// Roster identity validation
// ---------------------------------------------------------------------------

static void test_identity_conflict_both_roster_orders(void)
{
    // ID 3 listed at both 6/20 and 19/20. A first-match lookup could
    // otherwise give +14 or +1; either order must be rejected.
    struct SkillTargetCandidate orderA[] = {
        cand(1, 2, 2, 30, 30),
        cand(3, 4, 2, 6, 20),
        cand(3, 4, 3, 19, 20),
    };
    struct SkillTargetCandidate orderB[] = {
        cand(3, 4, 3, 19, 20),
        cand(1, 2, 2, 30, 30),
        cand(3, 4, 2, 6, 20),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 1, orderA, 3,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_ROSTER_CONFLICT, r);
    check_out_untouched(count, rows, 2);

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 1, orderB, 3,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_ROSTER_CONFLICT, r);
    check_out_untouched(count, rows, 2);
}

static void test_identity_exclusion_only_mismatch_conflicts(void)
{
    // Same unit twice with identical HP but different exclusion flags is a
    // contradiction, since the fields feed selection.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(3, 4, 2, 6, 20),
        cand(3, 4, 2, 6, 20),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    roster[2].excluded = SKILL_TARGET_EXCL_ENEMY;
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 3,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_ROSTER_CONFLICT, r);
    check_out_untouched(count, rows, 2);
}

static void test_identical_duplicate_rows_accepted(void)
{
    // Repeated identical entries are one logical unit, not a conflict.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(3, 4, 2, 6, 20),
        cand(3, 4, 2, 6, 20),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 3,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);
}

static void test_zero_id_holes_are_skipped(void)
{
    // Zero-ID slots are absence, not identity: repeated holes must not
    // conflict with each other or with real units.
    struct SkillTargetCandidate roster[] = {
        cand(0, 0, 0, 0, 0),
        cand(1, 2, 2, 30, 30),
        cand(0, 9, 9, 9, 9),
        cand(3, 4, 2, 6, 20),
        cand(0, 0, 0, 0, 0),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 5,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);
}

// ---------------------------------------------------------------------------
// Scratch accounting, medics without a target, atomicity
// ---------------------------------------------------------------------------

static void test_ownerless_medic_still_occupies_scratch(void)
{
    // Owners A B B C A: three distinct owners each take a scratch slot even
    // though B at (20, 20) finds no patient. With three slots SUM returns
    // one +40 row; with two the batch fails cleanly. Scratch is prefilled
    // with nonzero bytes to expose use of uninitialized entries.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),   // A
        cand(2, 20, 20, 30, 30), // B, far away
        cand(3, 6, 2, 30, 30),   // C
        cand(4, 4, 2, 5, 50),    // patient
    };
    u16 owners[] = { 1, 2, 2, 3, 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[3];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    memset(scratch, 0xAA, sizeof(scratch));
    r = SkillResolvePhaseHealing(&c, owners, 5, roster, 4,
                                 scratch, 3, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 4, 40);

    memset(scratch, 0xAA, sizeof(scratch));
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 5, roster, 4,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 2);
}

static void test_missing_owner_after_valid_offer_is_atomic(void)
{
    // A valid offer is followed by an owner absent from the roster: the
    // batch fails with no partial results and untouched rows.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 4, 2, 5, 50),
    };
    u16 owners[] = { 1, 9 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 2,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OWNER_MISSING, r);
    check_out_untouched(count, rows, 2);
}

static void test_two_patients_one_slot_is_atomic(void)
{
    // Two distinct patients reached by two split medics, with only one
    // result slot: reject the batch, count zero, rows byte-identical.
    struct SkillTargetCandidate roster[] = {
        cand(1, 0, 2, 30, 30),  // medic A reaches only patient 2
        cand(2, 1, 2, 6, 20),
        cand(3, 8, 2, 30, 30),  // medic B reaches only patient 4
        cand(4, 9, 2, 13, 30),
    };
    u16 owners[] = { 1, 3 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 2);
}

static void test_exact_capacity_boundaries(void)
{
    // Scratch exactly two for two distinct owners succeeds; one slot fails.
    // Output exactly one for one recipient succeeds.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 5, 50),
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[1];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 3,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 40);

    seed_out(&count, rows, 1);
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 3,
                                 scratch, 1, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 1);
}

// ---------------------------------------------------------------------------
// Large rosters and high-bit IDs
// ---------------------------------------------------------------------------

static void test_recipient_beyond_row_62(void)
{
    // Synthetic roster of 71 rows: the best candidate sits after native
    // row 62 and must still publish with its exact depId.
    struct SkillTargetCandidate roster[71];
    u16 owners[] = { 0x01 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[1];
    s32 count = 99;
    enum SkillPhaseResult r;
    int i;

    roster[0] = cand(0x01, 5, 5, 19, 20); // healthy medic owner
    for (i = 0; i < 70; i++)
        roster[1 + i] = cand(0x10 + i, 5 + (i % 5) + 1, 5, 19, 20);
    roster[1 + 65].currentHp = 2; // 10%, far outside everyone else

    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 71,
                                 scratch, 1, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 0x51, 18);
}

static void test_unsigned_sort_high_bit_id(void)
{
    // Patients 0x02 and 0x81 each reached by a different medic. Ascending
    // unsigned order publishes 0x02 first; a signed comparison would
    // invert them.
    struct SkillTargetCandidate roster[] = {
        cand(1, 3, 2, 30, 30),   // medic A, reaches only 0x02
        cand(0x02, 4, 2, 6, 20),
        cand(3, 8, 2, 30, 30),   // medic B: 0x81 at 15% beats 0x02 at 30%
        cand(0x81, 9, 2, 3, 20),
    };
    u16 owners[] = { 1, 3 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(2, count);
    check_change(&rows[0], 0x02, 14);
    check_change(&rows[1], 0x81, 17);
}

// ---------------------------------------------------------------------------
// Validation and purity
// ---------------------------------------------------------------------------

static void test_invalid_configs_rejected(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 4, 2, 6, 20),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    struct SkillPhaseConfig unknownCombine = pcfg(99, 20);
    struct SkillPhaseConfig unknownTarget = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseConfig zeroAmount = pcfg(SKILL_PHASE_COMBINE_SUM, 0);
    struct SkillPhaseConfig negativeAmount = pcfg(SKILL_PHASE_COMBINE_SUM, -5);
    struct SkillPhaseConfig negativeRange = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseConfig invertedRange = pcfg(SKILL_PHASE_COMBINE_SUM, 20);

    unknownTarget.targetPolicy = 99;
    negativeRange.rangeMin = -1;
    invertedRange.rangeMin = 3;
    invertedRange.rangeMax = 2;

#define CHECK_BAD_CONFIG(cfg) \
    do { \
        seed_out(&count, rows, 2); \
        r = SkillResolvePhaseHealing(&(cfg), owners, 1, roster, 2, \
                                     scratch, 1, rows, 2, &count); \
        TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_CONFIG, r); \
        check_out_untouched(count, rows, 2); \
    } while (0)

    CHECK_BAD_CONFIG(unknownCombine);
    CHECK_BAD_CONFIG(unknownTarget);
    CHECK_BAD_CONFIG(zeroAmount);
    CHECK_BAD_CONFIG(negativeAmount);
    CHECK_BAD_CONFIG(negativeRange);
    CHECK_BAD_CONFIG(invertedRange);
#undef CHECK_BAD_CONFIG
}

static void test_invalid_args_rejected(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 4, 2, 6, 20),
    };
    u16 owners[] = { 1 };
    u16 zeroOwner[] = { 0 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count = 99;

    seed_out(&count, rows, 2);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(NULL, owners, 1, roster, 2,
                                 scratch, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, NULL, 1, roster, 2,
                                 scratch, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, NULL, 2,
                                 scratch, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, roster, 2,
                                 NULL, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, roster, 2,
                                 scratch, 1, NULL, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, roster, 2,
                                 scratch, 1, rows, 2, NULL));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, zeroOwner, 1, roster, 2,
                                 scratch, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, -1, roster, 2,
                                 scratch, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, roster, -2,
                                 scratch, 1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, roster, 2,
                                 scratch, -1, rows, 2, &count));
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG,
        SkillResolvePhaseHealing(&c, owners, 1, roster, 2,
                                 scratch, 1, rows, -1, &count));
    check_out_untouched(count, rows, 2);
}

static void test_inputs_unchanged_on_success_and_failure(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 6, 20),
    };
    u16 owners[] = { 1, 2, 3 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[3];
    struct SkillPhaseChange rows[2];
    struct SkillTargetCandidate rosterBefore[3];
    struct SkillPhaseConfig configBefore = c;
    s32 count;
    enum SkillPhaseResult r;

    memcpy(rosterBefore, roster, sizeof(roster));

    count = 99;
    r = SkillResolvePhaseHealing(&c, owners, 3, roster, 3,
                                 scratch, 3, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);

    // Failure path: owner 9 is absent.
    owners[2] = 9;
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 3, roster, 3,
                                 scratch, 3, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OWNER_MISSING, r);
    check_out_untouched(count, rows, 2);

    TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, roster, sizeof(roster)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(&configBefore, &c, sizeof(c)));
}

// ---------------------------------------------------------------------------
// Hack settings reach the selector (targeting policy and range)
// ---------------------------------------------------------------------------

static void test_config_data_reaches_selector(void)
{
    struct SkillTargetCandidate roster[4];
    u16 owners[] = { 1, 2 };
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[1];
    struct SkillPhaseConfig c;
    s32 count;
    enum SkillPhaseResult r;

    seed_medic_fixture(roster);

    // Lowest HP fraction, inclusive 1-5: both medics pick Eirika, +14.
    c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    count = 99;
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 14);

    // Most missing HP, inclusive 1-5: Seth's 17 missing beats Eirika's 14.
    c.targetPolicy = SKILL_TARGET_POLICY_MOST_MISSING_HP;
    count = 99;
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 4, 17);

    // Lowest HP fraction, inclusive 3-5: Eirika at distance 2 is excluded,
    // so Seth at distance 3 wins instead.
    c.targetPolicy = SKILL_TARGET_POLICY_LOWEST_HP_FRACTION;
    c.rangeMin = 3;
    count = 99;
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 4, 17);

    // Inclusive 1-1: every candidate is out of range, valid empty result.
    c.rangeMin = 1;
    c.rangeMax = 1;
    count = 99;
    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 4,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(0, count);
}

// ---------------------------------------------------------------------------
// Identity checks, isolated per HP field
// ---------------------------------------------------------------------------

// Two copies of Eirika at (4, 2) with identical flags, differing in exactly
// one HP field. Both roster orders must conflict, with a reseed before each
// call so stale state cannot mask the check.
static void check_identity_conflict_with(struct SkillTargetCandidate alt)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(3, 4, 2, 6, 20),
        alt,
    };
    u16 owners[] = { 1 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[1];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 3,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_ROSTER_CONFLICT, r);
    check_out_untouched(count, rows, 2);

    // Swap the two ID-3 rows and repeat.
    roster[1] = alt;
    roster[2] = cand(3, 4, 2, 6, 20);

    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&c, owners, 1, roster, 3,
                                 scratch, 1, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_ROSTER_CONFLICT, r);
    check_out_untouched(count, rows, 2);
}

static void test_identity_current_hp_only_mismatch_conflicts(void)
{
    // Same position and max HP; only current HP differs (6 vs 19).
    check_identity_conflict_with(cand(3, 4, 2, 19, 20));
}

static void test_identity_max_hp_only_mismatch_conflicts(void)
{
    // Same position and current HP; only effective max HP differs (20 vs 21).
    check_identity_conflict_with(cand(3, 4, 2, 6, 21));
}

// ---------------------------------------------------------------------------
// Whole resolver: three medics, wide sums, boundary amounts
// ---------------------------------------------------------------------------

static void test_three_medic_wide_sum_and_highest(void)
{
    // Owners [1, 2, 5, 1]: the duplicate contributes nothing, so three
    // scratch entries and three offers reach one patient at 1/100. SUM
    // totals 60; HIGHEST keeps a single 20.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),  // A
        cand(2, 6, 2, 28, 28),  // B
        cand(5, 4, 1, 30, 30),  // C
        cand(3, 4, 2, 1, 100),  // patient, 1%
    };
    u16 owners[] = { 1, 2, 5, 1 };
    struct SkillPhaseOffer scratch[3];
    struct SkillPhaseChange rows[1];
    struct SkillPhaseConfig sum = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseConfig highest = pcfg(SKILL_PHASE_COMBINE_HIGHEST, 20);
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&sum, owners, 4, roster, 4,
                                 scratch, 3, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 60);

    count = 99;
    r = SkillResolvePhaseHealing(&highest, owners, 4, roster, 4,
                                 scratch, 3, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 20);
}

static void test_wide_amount_caps_at_missing_boundary(void)
{
    // Synthetic boundary: patient 1/32767 is missing 32,766. Two offers of
    // 20,000 total 40,000 in s32, then cap once at the missing HP and
    // narrow to s16. Exercises production merge, cap and final conversion.
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 1, 32767),
    };
    u16 owners[] = { 1, 2 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20000);
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[1];
    s32 count = 99;
    enum SkillPhaseResult r;

    r = SkillResolvePhaseHealing(&c, owners, 2, roster, 3,
                                 scratch, 2, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 3, 32766);
}

// ---------------------------------------------------------------------------
// Both input orders, via the shared helper
// ---------------------------------------------------------------------------

static void test_two_medic_single_row_all_orders(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 4, 2, 6, 20),
        cand(4, 4, 3, 13, 30),
    };
    u16 owners[] = { 1, 2 };
    u16 ids[] = { 3 };
    s32 deltas[] = { 14 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];

    run_valid_case_all_orders(roster, 4, owners, 2, c, scratch, 2,
                              ids, deltas, 1);
}

static void test_split_patients_all_orders(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 2, 2, 30, 30),
        cand(2, 6, 2, 28, 28),
        cand(3, 0, 2, 6, 20),
        cand(4, 8, 2, 13, 30),
    };
    u16 owners[] = { 1, 2 };
    u16 ids[] = { 3, 4 };
    s32 deltas[] = { 14, 17 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];

    run_valid_case_all_orders(roster, 4, owners, 2, c, scratch, 2,
                              ids, deltas, 2);
}

static void test_mutual_healing_all_orders(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 2, 12, 30),
        cand(2, 5, 2, 11, 25),
    };
    u16 owners[] = { 1, 2 };
    u16 ids[] = { 1, 2 };
    s32 deltas[] = { 18, 14 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];

    run_valid_case_all_orders(roster, 2, owners, 2, c, scratch, 2,
                              ids, deltas, 2);
}

static void test_high_bit_sort_all_orders(void)
{
    // Two distinct results, one of them a high-bit ID: reversed owner or
    // roster order must still publish 0x02 before 0x81.
    struct SkillTargetCandidate roster[] = {
        cand(1, 3, 2, 30, 30),
        cand(0x02, 4, 2, 6, 20),
        cand(3, 8, 2, 30, 30),
        cand(0x81, 9, 2, 3, 20),
    };
    u16 owners[] = { 1, 3 };
    u16 ids[] = { 0x02, 0x81 };
    s32 deltas[] = { 14, 17 };
    struct SkillPhaseConfig c = pcfg(SKILL_PHASE_COMBINE_SUM, 20);
    struct SkillPhaseOffer scratch[2];

    run_valid_case_all_orders(roster, 4, owners, 2, c, scratch, 2,
                              ids, deltas, 2);
}

static void run_all_targets_ok(const struct SkillPhaseConfig * config,
                               u16 * owners, s32 ownerCount,
                               struct SkillTargetCandidate * roster, s32 rosterCount,
                               struct SkillPhaseOffer * scratch, s32 scratchCapacity,
                               const u16 * expectIds, const s32 * expectDeltas, s32 expectCount)
{
    struct SkillPhaseChange rows[62];
    s32 count = 99;
    s32 i;
    enum SkillPhaseResult r;

    for (i = 0; i < 62; i++)
    {
        rows[i].depId = SENTINEL;
        rows[i].delta = (s16) SENTINEL;
    }

    r = SkillResolvePhaseHealing(config, owners, ownerCount, roster, rosterCount,
                                 scratch, scratchCapacity, rows, 62, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(expectCount, count);
    for (i = 0; i < expectCount; i++)
        check_change(&rows[i], expectIds[i], expectDeltas[i]);
    for (i = expectCount; i < 62; i++)
    {
        TEST_ASSERT_EQUAL_UINT16(SENTINEL, rows[i].depId);
        TEST_ASSERT_EQUAL_INT((s16) SENTINEL, rows[i].delta);
    }
}

static void test_all_target_one_owner_heals_many_allies(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
        cand(3, 5, 4, 5, 25),
        cand(4, 6, 4, 1, 40),
        cand(5, 3, 5, 10, 50),
        cand(6, 4, 7, 2, 30),
    };
    u16 ids[] = { 2, 3, 4, 5 };
    s32 deltas[] = { 3, 2, 4, 5 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 1, roster, 6, scratch, 8, ids, deltas, 4);
}

static void test_all_target_owner_hp_does_not_scale_healing(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
        cand(3, 4, 5, 10, 30),
    };
    u16 ids[] = { 2, 3 };
    s32 deltas[] = { 3, 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 1, roster, 3, scratch, 8, ids, deltas, 2);
}

static void test_all_target_distances_cover_one_and_two_but_not_three(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
        cand(3, 4, 5, 10, 30),
        cand(4, 4, 6, 10, 30),
        cand(5, 2, 4, 10, 30),
        cand(6, 6, 4, 10, 30),
        cand(7, 3, 3, 10, 30),
        cand(8, 5, 5, 10, 30),
        cand(9, 4, 7, 10, 30),
        cand(10, 7, 4, 10, 30),
    };
    u16 ids[] = { 2, 3, 4, 5, 6, 7, 8 };
    s32 deltas[] = { 3, 3, 3, 3, 3, 3, 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 1, roster, 10, scratch, 8, ids, deltas, 7);
}

static void test_all_target_excludes_owner_and_ineligible_units(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[7] = {
        cand(1, 4, 4, 5, 20),
        cand(2, 4, 3, 30, 30),
        cand(3, 3, 4, 0, 30),
    };
    struct SkillTargetCandidate wounded = cand(5, 4, 5, 10, 30);
    struct SkillTargetCandidate carried = cand(6, 4, 5, 10, 30);
    struct SkillTargetCandidate unavailable = cand(7, 4, 5, 10, 30);
    struct SkillTargetCandidate rosterBefore[7];
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    u16 ids[] = { 4 };
    s32 deltas[] = { 3 };

    wounded.excluded = SKILL_TARGET_EXCL_ENEMY;
    carried.excluded = SKILL_TARGET_EXCL_CARRIED;
    unavailable.excluded = SKILL_TARGET_EXCL_UNAVAILABLE;
    roster[3] = wounded;
    roster[4] = carried;
    roster[5] = unavailable;
    roster[6] = cand(4, 5, 4, 10, 30);

    memcpy(rosterBefore, roster, sizeof(roster));

    run_all_targets_ok(&config, owners, 1, roster, 7, scratch, 8, ids, deltas, 1);

    TEST_ASSERT_EQUAL_INT(0, memcmp(rosterBefore, roster, sizeof(roster)));
}

static void test_all_target_caps_at_missing_hp(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 29, 30),
        cand(3, 4, 6, 1, 30),
    };
    u16 ids[] = { 2, 3 };
    s32 deltas[] = { 1, 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 1, roster, 3, scratch, 8, ids, deltas, 2);
}

static void test_all_target_max_hp_below_one_percent_is_skipped(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 1, 9),
        cand(3, 4, 5, 1, 30),
    };
    u16 ids[] = { 3 };
    s32 deltas[] = { 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 1, roster, 3, scratch, 8, ids, deltas, 1);
}

static void test_all_target_overlapping_owners_highest_heals_once(void)
{
    u16 owners[] = { 2, 3 };
    struct SkillTargetCandidate roster[] = {
        cand(2, 4, 3, 30, 30),
        cand(3, 5, 4, 30, 30),
        cand(4, 4, 4, 10, 30),
    };
    u16 ids[] = { 4 };
    s32 deltas[] = { 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 2, roster, 3, scratch, 8, ids, deltas, 1);
}

static void test_all_target_overlapping_owners_sum_doubles(void)
{
    u16 owners[] = { 2, 3 };
    struct SkillTargetCandidate roster[] = {
        cand(2, 4, 3, 30, 30),
        cand(3, 5, 4, 30, 30),
        cand(4, 4, 4, 10, 30),
    };
    u16 ids[] = { 4 };
    s32 deltas[] = { 6 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_SUM, 10);

    run_all_targets_ok(&config, owners, 2, roster, 3, scratch, 8, ids, deltas, 1);
}

static void test_all_target_sum_overflow_clamps_before_capping(void)
{
    u16 owners[] = { 3, 4 };
    struct SkillTargetCandidate roster[] = {
        cand(2, 4, 4, 1, 32767),
        cand(3, 5, 4, 30, 30),
        cand(4, 4, 5, 30, 30),
    };
    u16 ids[] = { 2 };
    s32 deltas[] = { 32766 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_SUM, 100);

    run_all_targets_ok(&config, owners, 2, roster, 3, scratch, 8, ids, deltas, 1);
}

static void test_all_target_owners_heal_each_other(void)
{
    u16 owners[] = { 1, 2 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 10, 30),
        cand(2, 5, 4, 15, 40),
    };
    u16 ids[] = { 1, 2 };
    s32 deltas[] = { 3, 4 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 2, roster, 2, scratch, 8, ids, deltas, 2);
}

static void test_all_target_duplicate_owner_ids_count_once(void)
{
    u16 owners[] = { 2, 2, 2 };
    struct SkillTargetCandidate roster[] = {
        cand(2, 4, 3, 30, 30),
        cand(3, 4, 4, 10, 30),
    };
    u16 ids[] = { 3 };
    s32 deltas[] = { 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_SUM, 10);

    run_all_targets_ok(&config, owners, 3, roster, 2, scratch, 8, ids, deltas, 1);
}

static void test_all_target_duplicate_roster_rows_heal_once(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
        cand(2, 4, 3, 10, 30),
    };
    u16 ids[] = { 2 };
    s32 deltas[] = { 3 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_all_targets_ok(&config, owners, 1, roster, 3, scratch, 8, ids, deltas, 1);
}

static void test_all_target_insufficient_scratch_capacity(void)
{
    u16 owners[] = { 1, 2, 3 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
        cand(3, 5, 4, 10, 30),
    };
    struct SkillPhaseOffer scratch[2];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    seed_out(&count, rows, 2);

    r = SkillResolvePhaseHealing(&config, owners, 3, roster, 3,
                                 scratch, 2, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 2);
}

static void test_all_target_insufficient_output_capacity_is_atomic(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
        cand(3, 4, 5, 10, 30),
    };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange rows[1];
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    seed_out(&count, rows, 1);

    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 3,
                                 scratch, 8, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 1);
}

static void test_all_target_missing_owner_is_atomic(void)
{
    u16 owners[] = { 1, 9 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
    };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange rows[2];
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    seed_out(&count, rows, 2);

    r = SkillResolvePhaseHealing(&config, owners, 2, roster, 2,
                                 scratch, 8, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OWNER_MISSING, r);
    check_out_untouched(count, rows, 2);
}

static void test_all_target_invalid_configs(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 4, 3, 10, 30),
    };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseChange rows[2];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    s32 count;
    enum SkillPhaseResult r;

    config.targetMode = 99;
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 scratch, 8, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_CONFIG, r);
    check_out_untouched(count, rows, 2);

    config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    config.healMode = 99;
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 scratch, 8, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_CONFIG, r);
    check_out_untouched(count, rows, 2);

    config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 0);
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 scratch, 8, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_CONFIG, r);
    check_out_untouched(count, rows, 2);

    config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 101);
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 scratch, 8, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_CONFIG, r);
    check_out_untouched(count, rows, 2);

    config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    config.healAmount = 0;
    seed_out(&count, rows, 2);
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 scratch, 8, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 2, 3);
}

static void test_all_target_max_roster_capacity(void)
{
    static const s16 slotsX[] = { 1, 0, 1, 2, 0 };
    static const s16 slotsY[] = { 0, 1, 1, 0, 2 };
    struct SkillTargetCandidate roster[62];
    u16 owners[62];
    u16 ids[61];
    s32 deltas[61];
    struct SkillPhaseOffer scratch[62];
    struct SkillPhaseChange rows[62];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    s32 count;
    s32 i;
    enum SkillPhaseResult r;

    roster[0] = cand(1, 0, 0, 100, 100);

    for (i = 1; i < 62; i++)
    {
        roster[i] = cand((u16) (i + 1),
                         slotsX[(i - 1) % 5], slotsY[(i - 1) % 5], 1, 30);
        ids[i - 1] = (u16) (i + 1);
        deltas[i - 1] = 3;
        owners[i - 1] = (u16) (i + 1);
    }
    owners[61] = 1;

    count = 99;

    r = SkillResolvePhaseHealing(&config, owners, 62, roster, 62,
                                 scratch, 62, rows, 62, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(61, count);
    for (i = 0; i < 61; i++)
        check_change(&rows[i], ids[i], deltas[i]);
}

static void test_all_target_result_is_order_independent(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 1, 100),
        cand(2, 7, 7, 30, 30),
        cand(3, 4, 3, 10, 30),
        cand(4, 5, 4, 5, 25),
        cand(5, 6, 4, 1, 40),
        cand(6, 3, 5, 10, 50),
        cand(7, 4, 7, 2, 30),
    };
    u16 owners[] = { 2, 1 };
    u16 ids[] = { 3, 4, 5, 6 };
    s32 deltas[] = { 3, 2, 4, 5 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    run_valid_case_all_orders(roster, 7, owners, 2, config,
                              scratch, 8, ids, deltas, 4);
}

static void test_single_target_percent_heals_selected_recipient(void)
{
    u16 owners[] = { 1 };
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 100, 100),
        cand(2, 4, 3, 6, 20),
        cand(3, 4, 5, 13, 30),
    };
    u16 ids[] = { 2 };
    s32 deltas[] = { 2 };
    struct SkillPhaseOffer scratch[8];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    config.targetMode = SKILL_PHASE_TARGET_SINGLE;

    run_all_targets_ok(&config, owners, 1, roster, 3, scratch, 8, ids, deltas, 1);
}

static void fill_bank_sentinels(struct SkillPhaseOffer * bank, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++)
    {
        bank[i].ownerDepId = SENTINEL;
        bank[i].recipientDepId = SENTINEL;
        bank[i].amount = SENTINEL;
    }
}

static void check_bank_untouched(const struct SkillPhaseOffer * bank, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++)
    {
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, bank[i].ownerDepId, "ownerDepId");
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, bank[i].recipientDepId, "recipientDepId");
        TEST_ASSERT_EQUAL_INT_MESSAGE(SENTINEL, bank[i].amount, "amount");
    }
}

static void test_overlapping_scratch_and_output_buffers_rejected(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 30, 30),
        cand(2, 4, 3, 10, 30),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseOffer bank[8];
    struct SkillPhaseOffer * scratch;
    struct SkillPhaseChange * rows;
    s32 scratchCapacity;
    s32 caseIndex;
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    for (caseIndex = 0; caseIndex < 3; caseIndex++)
    {
        fill_bank_sentinels(bank, 8);

        switch (caseIndex)
        {
        case 0:
            scratch = bank;
            scratchCapacity = 4;
            rows = (struct SkillPhaseChange *)bank;
            break;
        case 1:
            scratch = bank;
            scratchCapacity = 4;
            rows = (struct SkillPhaseChange *)(bank + 2);
            break;
        default:
            scratch = bank + 2;
            scratchCapacity = 4;
            rows = (struct SkillPhaseChange *)bank;
            break;
        }

        count = 99;
        r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                     scratch, scratchCapacity, rows, 8, &count);
        TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG, r);
        TEST_ASSERT_EQUAL_INT(0, count);
        check_bank_untouched(bank, 8);
    }
}

static void test_single_target_exact_overlap_rejected(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 30, 30),
        cand(2, 4, 3, 10, 30),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseOffer bank[8];
    struct SkillPhaseChange * rows = (struct SkillPhaseChange *)bank;
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcfg(SKILL_PHASE_COMBINE_SUM, 20);

    fill_bank_sentinels(bank, 8);

    count = 99;
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 bank, 2, rows, 4, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_INVALID_ARG, r);
    TEST_ASSERT_EQUAL_INT(0, count);
    check_bank_untouched(bank, 8);
}

static void test_adjacent_scratch_and_output_buffers_accepted(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 30, 30),
        cand(2, 4, 3, 10, 30),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseOffer bank[4];
    struct SkillPhaseChange * rows = (struct SkillPhaseChange *)(bank + 2);
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    fill_bank_sentinels(bank, 4);

    count = 99;
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 bank, 2, rows, 4, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 2, 3);
}

static void test_zero_capacity_output_overlap_is_not_invalid_arg(void)
{
    struct SkillTargetCandidate roster[] = {
        cand(1, 4, 4, 30, 30),
        cand(2, 4, 3, 10, 30),
    };
    u16 owners[] = { 1 };
    struct SkillPhaseOffer bank[4];
    struct SkillPhaseChange * rows = (struct SkillPhaseChange *)bank;
    s32 count;
    enum SkillPhaseResult r;
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);

    fill_bank_sentinels(bank, 4);

    count = 99;
    r = SkillResolvePhaseHealing(&config, owners, 1, roster, 2,
                                 bank, 4, rows, 0, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    TEST_ASSERT_EQUAL_INT(0, count);
}

static void test_all_target_owner_slots_at_maximum_is_accepted(void)
{
    struct SkillTargetCandidate roster[63];
    u16 owners[62];
    struct SkillPhaseOffer scratch[63];
    struct SkillPhaseChange rows[1];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    s32 count;
    s32 i;
    enum SkillPhaseResult r;

    roster[0] = cand(1, 4, 4, 30, 30);
    roster[1] = cand(2, 4, 3, 10, 30);
    for (i = 0; i < 61; i++)
        roster[2 + i] = cand((u16)(3 + i), (s16)(3 * i), 40, 30, 30);

    owners[0] = 1;
    for (i = 0; i < 61; i++)
        owners[1 + i] = (u16)(3 + i);

    seed_out(&count, rows, 1);

    r = SkillResolvePhaseHealing(&config, owners, 62, roster, 63,
                                 scratch, 63, rows, 1, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_OK, r);
    TEST_ASSERT_EQUAL_INT(1, count);
    check_change(&rows[0], 2, 3);
}

static void test_all_target_owner_slots_beyond_maximum_is_rejected(void)
{
    struct SkillTargetCandidate roster[64];
    u16 owners[63];
    struct SkillPhaseOffer scratch[64];
    struct SkillPhaseChange rows[2];
    struct SkillPhaseConfig config = pcur(SKILL_PHASE_COMBINE_HIGHEST, 10);
    s32 count;
    s32 i;
    enum SkillPhaseResult r;

    roster[0] = cand(1, 4, 4, 30, 30);
    roster[1] = cand(2, 4, 3, 10, 30);
    for (i = 0; i < 62; i++)
        roster[2 + i] = cand((u16)(3 + i), (s16)(3 * i), 40, 30, 30);

    owners[0] = 1;
    for (i = 0; i < 62; i++)
        owners[1 + i] = (u16)(3 + i);

    seed_out(&count, rows, 2);

    r = SkillResolvePhaseHealing(&config, owners, 63, roster, 64,
                                 scratch, 64, rows, 2, &count);
    TEST_ASSERT_EQUAL_INT(SKILL_PHASE_NO_CAPACITY, r);
    check_out_untouched(count, rows, 2);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_two_medic_lowest_fraction_single_row);
    RUN_TEST(test_sum_and_highest_differ);
    RUN_TEST(test_duplicate_owner_counts_once);
    RUN_TEST(test_terrain_healed_patient_skipped);
    RUN_TEST(test_split_patients_deployment_order);
    RUN_TEST(test_split_patients_one_slot_rejects_batch);
    RUN_TEST(test_mutual_healing_between_injured_medic);
    RUN_TEST(test_empty_owner_list_succeeds);
    RUN_TEST(test_no_eligible_patient_succeeds_empty);
    RUN_TEST(test_stacking_sum_restores_full_then_crit_off);
    RUN_TEST(test_stacking_highest_partial_then_crit_on);
    RUN_TEST(test_combine_helper_unequal_amounts_both_orders);
    RUN_TEST(test_identity_conflict_both_roster_orders);
    RUN_TEST(test_identity_exclusion_only_mismatch_conflicts);
    RUN_TEST(test_identical_duplicate_rows_accepted);
    RUN_TEST(test_zero_id_holes_are_skipped);
    RUN_TEST(test_ownerless_medic_still_occupies_scratch);
    RUN_TEST(test_missing_owner_after_valid_offer_is_atomic);
    RUN_TEST(test_two_patients_one_slot_is_atomic);
    RUN_TEST(test_exact_capacity_boundaries);
    RUN_TEST(test_recipient_beyond_row_62);
    RUN_TEST(test_unsigned_sort_high_bit_id);
    RUN_TEST(test_invalid_configs_rejected);
    RUN_TEST(test_invalid_args_rejected);
    RUN_TEST(test_inputs_unchanged_on_success_and_failure);
    RUN_TEST(test_config_data_reaches_selector);
    RUN_TEST(test_identity_current_hp_only_mismatch_conflicts);
    RUN_TEST(test_identity_max_hp_only_mismatch_conflicts);
    RUN_TEST(test_three_medic_wide_sum_and_highest);
    RUN_TEST(test_wide_amount_caps_at_missing_boundary);
    RUN_TEST(test_two_medic_single_row_all_orders);
    RUN_TEST(test_split_patients_all_orders);
    RUN_TEST(test_mutual_healing_all_orders);
    RUN_TEST(test_high_bit_sort_all_orders);
    RUN_TEST(test_all_target_one_owner_heals_many_allies);
    RUN_TEST(test_all_target_owner_hp_does_not_scale_healing);
    RUN_TEST(test_all_target_distances_cover_one_and_two_but_not_three);
    RUN_TEST(test_all_target_excludes_owner_and_ineligible_units);
    RUN_TEST(test_all_target_caps_at_missing_hp);
    RUN_TEST(test_all_target_max_hp_below_one_percent_is_skipped);
    RUN_TEST(test_all_target_overlapping_owners_highest_heals_once);
    RUN_TEST(test_all_target_overlapping_owners_sum_doubles);
    RUN_TEST(test_all_target_sum_overflow_clamps_before_capping);
    RUN_TEST(test_all_target_owners_heal_each_other);
    RUN_TEST(test_all_target_duplicate_owner_ids_count_once);
    RUN_TEST(test_all_target_duplicate_roster_rows_heal_once);
    RUN_TEST(test_all_target_insufficient_scratch_capacity);
    RUN_TEST(test_all_target_insufficient_output_capacity_is_atomic);
    RUN_TEST(test_all_target_missing_owner_is_atomic);
    RUN_TEST(test_all_target_invalid_configs);
    RUN_TEST(test_all_target_max_roster_capacity);
    RUN_TEST(test_all_target_result_is_order_independent);
    RUN_TEST(test_single_target_percent_heals_selected_recipient);
    RUN_TEST(test_overlapping_scratch_and_output_buffers_rejected);
    RUN_TEST(test_single_target_exact_overlap_rejected);
    RUN_TEST(test_adjacent_scratch_and_output_buffers_accepted);
    RUN_TEST(test_zero_capacity_output_overlap_is_not_invalid_arg);
    RUN_TEST(test_all_target_owner_slots_at_maximum_is_accepted);
    RUN_TEST(test_all_target_owner_slots_beyond_maximum_is_rejected);
    return UNITY_END();
}
