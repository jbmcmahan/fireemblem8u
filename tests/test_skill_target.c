// Host tests for the pure phase-effect target selector and eligibility
// predicate. Compiles with make test against src/engine_mechanics/*.c.
// The selector is pure: it reads only its parameters and writes the output
// exclusively on SKILL_TARGET_OK.
#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_target.h"
#include "engine_mechanics/skill_condition.h"

#define SENTINEL 0xBEEF

void setUp(void) {}
void tearDown(void) {}

static struct SkillTargetOwner own(int id, int x, int y)
{
    struct SkillTargetOwner o;
    o.depId = (u16) id;
    o.x = (s16) x;
    o.y = (s16) y;
    return o;
}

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

static struct SkillTargetConfig cfg(int rmin, int rmax, int policy)
{
    struct SkillTargetConfig c;
    c.rangeMin = (s8) rmin;
    c.rangeMax = (s8) rmax;
    c.policy = (u8) policy;
    return c;
}

static struct SkillTargetConfig defaultCfg(void)
{
    return cfg(1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION);
}

// ---------------------------------------------------------------------------
// Selection policy
// ---------------------------------------------------------------------------

static void test_lowest_fraction_picks_eirika(void)
{
    // Eirika 6/20 (30%), Seth 13/30 (~43%), Franz 16/24 (~67%).
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(2, 6, 5, 6, 20),   // Eirika, distance 1
        cand(3, 4, 5, 13, 30),  // Seth, distance 1
        cand(4, 5, 7, 16, 24),  // Franz, distance 2
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 3, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);
}

static void test_most_missing_policy_prefers_seth(void)
{
    // Same roster, policy changed through data alone: Seth is missing 17,
    // Eirika 14, Franz 8.
    struct SkillTargetConfig c = cfg(1, 5, SKILL_TARGET_POLICY_MOST_MISSING_HP);
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(2, 6, 5, 6, 20),
        cand(3, 4, 5, 13, 30),
        cand(4, 5, 7, 16, 24),
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 3, &out));
    TEST_ASSERT_EQUAL_UINT16(3, out);
}

static void test_fraction_beats_current_hp(void)
{
    // 5/10 (50%) versus 6/20 (30%): the 6/20 unit wins despite having
    // higher current HP.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(2, 6, 5, 5, 10),
        cand(3, 4, 5, 6, 20),
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(3, out);
}

static void test_exact_tie_lower_unsigned_dep_id_wins(void)
{
    // Both at 30%. ID 2 beats ID 4.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(4, 6, 5, 3, 10),
        cand(2, 4, 5, 6, 20),
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);
}

static void test_near_tie_uses_exact_cross_multiplication(void)
{
    // 3/10 = 30.0% versus 10/33 ~= 30.3%. Truncating both percentages to 30
    // would wrongly pick ID 2; exact comparison picks ID 4.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(4, 6, 5, 3, 10),
        cand(2, 4, 5, 10, 33),
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(4, out);
}

static void test_reversed_order_same_winner_both_policies(void)
{
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate forward[] = {
        cand(2, 6, 5, 6, 20),
        cand(3, 4, 5, 13, 30),
        cand(4, 5, 7, 16, 24),
    };
    struct SkillTargetCandidate reversed[] = {
        cand(4, 5, 7, 16, 24),
        cand(3, 4, 5, 13, 30),
        cand(2, 6, 5, 6, 20),
    };
    struct SkillTargetConfig fraction = defaultCfg();
    struct SkillTargetConfig missing = cfg(1, 5, SKILL_TARGET_POLICY_MOST_MISSING_HP);
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&fraction, &o, forward, 3, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&fraction, &o, reversed, 3, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&missing, &o, forward, 3, &out));
    TEST_ASSERT_EQUAL_UINT16(3, out);
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&missing, &o, reversed, 3, &out));
    TEST_ASSERT_EQUAL_UINT16(3, out);
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

static void test_distance_boundaries(void)
{
    // Distance 0, 1, 5, 6 with bounds {1, 5}: only 1 and 5 qualify.
    static const int distances[] = { 0, 1, 5, 6 };
    static const int expected[] = { 0, 1, 1, 0 };
    int i;

    for (i = 0; i < 4; i++)
    {
        struct SkillTargetConfig c = defaultCfg();
        struct SkillTargetOwner o = own(1, 5, 5);
        struct SkillTargetCandidate list[] = { cand(2, 5 + distances[i], 5, 6, 20) };
        u16 out = SENTINEL;
        enum SkillTargetResult r = SkillSelectTarget(&c, &o, list, 1, &out);

        if (expected[i] == 1)
        {
            TEST_ASSERT_EQUAL_INT_MESSAGE(SKILL_TARGET_OK, r, "distance");
            TEST_ASSERT_EQUAL_UINT16(2, out);
        }
        else
        {
            TEST_ASSERT_EQUAL_INT_MESSAGE(SKILL_TARGET_NONE, r, "distance");
            TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, out, "sentinel");
        }
    }
}

static void test_max_range_shrink_excludes_distance_five(void)
{
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = { cand(2, 10, 5, 6, 20) }; // distance 5
    struct SkillTargetConfig tight = cfg(1, 4, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION);
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_NONE,
        SkillSelectTarget(&tight, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_owner_move_changes_winner(void)
{
    // One unchanged roster. At owner (3, 2): candidate B sits at Manhattan
    // offset (3, 3), distance 6, out of range, so A wins at 30%. Moving the
    // owner alone to (3, 3) shrinks B's offset to (3, 2), distance 5, and
    // B's 10% fraction wins.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetCandidate list[] = {
        cand(2, 4, 2, 6, 20),  // A
        cand(3, 6, 5, 2, 20),  // B
    };
    struct SkillTargetOwner before = own(1, 3, 2);
    struct SkillTargetOwner after = own(1, 3, 3);
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &before, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &after, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(3, out);
}

// ---------------------------------------------------------------------------
// Exclusions and identity
// ---------------------------------------------------------------------------

static void test_self_is_skipped(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(7, 5, 5);
    struct SkillTargetCandidate list[] = { cand(7, 6, 5, 3, 20) }; // owner itself
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_NONE,
        SkillSelectTarget(&c, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_each_exclusion_flag_is_skipped(void)
{
    static const u8 flags[] = {
        SKILL_TARGET_EXCL_ENEMY,
        SKILL_TARGET_EXCL_CARRIED,
        SKILL_TARGET_EXCL_UNAVAILABLE,
    };
    int i;

    for (i = 0; i < 3; i++)
    {
        struct SkillTargetConfig c = defaultCfg();
        struct SkillTargetOwner o = own(1, 5, 5);
        struct SkillTargetCandidate list[] = { cand(2, 6, 5, 3, 20) };
        u16 out = SENTINEL;
        list[0].excluded = flags[i];
        TEST_ASSERT_EQUAL_INT_MESSAGE(SKILL_TARGET_NONE,
            SkillSelectTarget(&c, &o, list, 1, &out), "flag");
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(SENTINEL, out, "sentinel");
    }
}

static void test_full_and_dead_hp_are_skipped(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(2, 6, 5, 20, 20), // full
        cand(3, 4, 5, 0, 20),  // dead
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_NONE,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_zero_dep_id_candidate_is_absence(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = { cand(0, 6, 5, 3, 20) };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_NONE,
        SkillSelectTarget(&c, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_eligible_carrier_and_ineligible_carried(void)
{
    // A carrier who is merely holding a rescue is still a valid recipient;
    // a unit that rides inside a rescue carries EXCL_CARRIED and is skipped
    // even though its fraction is lower.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(2, 6, 5, 6, 20),                    // carrier, eligible, 30%
        cand(3, 4, 5, 1, 20),                    // carried, 5% but excluded
    };
    list[1].excluded = SKILL_TARGET_EXCL_CARRIED;
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);

    list[0].excluded = SKILL_TARGET_EXCL_CARRIED;
    out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_NONE,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_identity_is_dep_id_not_character(void)
{
    // Two allies standing identically except for depId: both are evaluated,
    // the lower ID wins. Identity comparisons use the deployment ID only.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(9, 6, 5, 6, 20),
        cand(5, 4, 5, 6, 20),
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(5, out);
}

// ---------------------------------------------------------------------------
// Large rosters and high-bit IDs
// ---------------------------------------------------------------------------

static void test_winner_beyond_slot_62(void)
{
    // Synthetic input larger than the 62 native deployment slots: the best
    // candidate sits after index 62 and must still win.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[70];
    int i;
    u16 out = SENTINEL;

    for (i = 0; i < 70; i++)
        list[i] = cand(0x10 + i, 5 + (i % 5) + 1, 5, 19, 20); // all 95%
    list[65].currentHp = 2; // 10%, far outside everyone else

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 70, &out));
    TEST_ASSERT_EQUAL_UINT16(0x10 + 65, out);
}

static void test_high_bit_dep_id_preserved_exactly(void)
{
    // Red faction units: the adapter marks them allied and eligible, and the
    // selector must echo 0x81 byte-for-byte.
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(0x82, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(0x81, 6, 5, 2, 20),
        cand(0x83, 4, 5, 12, 20),
    };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, list, 2, &out));
    TEST_ASSERT_EQUAL_UINT16(0x81, out);
}

// ---------------------------------------------------------------------------
// Error handling
// ---------------------------------------------------------------------------

static void test_null_required_pointers_rejected(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = { cand(2, 6, 5, 6, 20) };
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(NULL, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(&c, NULL, list, 1, &out));
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(&c, &o, list, 1, NULL));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_negative_count_rejected(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(&c, &o, NULL, -1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_missing_storage_with_positive_count_rejected(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(&c, &o, NULL, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_zero_owner_id_rejected(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner absent = own(0, 5, 5);
    struct SkillTargetCandidate list[] = { cand(2, 6, 5, 6, 20) };
    u16 out = SENTINEL;
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(&c, &absent, list, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_invalid_configs_rejected(void)
{
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = { cand(2, 6, 5, 6, 20) };
    struct SkillTargetConfig unknownPolicy = cfg(1, 5, 99);
    struct SkillTargetConfig negativeMin = cfg(-1, 5, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION);
    struct SkillTargetConfig inverted = cfg(3, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION);
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_CONFIG,
        SkillSelectTarget(&unknownPolicy, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_CONFIG,
        SkillSelectTarget(&negativeMin, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_CONFIG,
        SkillSelectTarget(&inverted, &o, list, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
}

static void test_sentinel_survives_every_non_success(void)
{
    // NONE, INVALID_ARG and INVALID_CONFIG must all leave the output byte
    // untouched; only OK may write it.
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate good[] = { cand(2, 6, 5, 6, 20) };
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetConfig badPolicy = cfg(1, 5, 99);
    u16 out = SENTINEL;

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_NONE,
        SkillSelectTarget(&c, &o, good, 0, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_ARG,
        SkillSelectTarget(NULL, &o, good, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_INVALID_CONFIG,
        SkillSelectTarget(&badPolicy, &o, good, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(SENTINEL, out);
    // A success really does overwrite.
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK,
        SkillSelectTarget(&c, &o, good, 1, &out));
    TEST_ASSERT_EQUAL_UINT16(2, out);
}

// ---------------------------------------------------------------------------
// Purity
// ---------------------------------------------------------------------------

static void test_inputs_unchanged_across_calls(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 5, 5);
    struct SkillTargetCandidate list[] = {
        cand(2, 6, 5, 6, 20),
        cand(3, 4, 5, 13, 30),
        cand(4, 5, 7, 16, 24),
    };
    struct SkillTargetOwner ownerBefore = o;
    struct SkillTargetCandidate listBefore[3];
    u16 out = SENTINEL;
    u16 outAgain = SENTINEL;

    memcpy(listBefore, list, sizeof(list));

    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK, SkillSelectTarget(&c, &o, list, 3, &out));
    TEST_ASSERT_EQUAL_INT(SKILL_TARGET_OK, SkillSelectTarget(&c, &o, list, 3, &outAgain));

    TEST_ASSERT_EQUAL_INT(0, memcmp(listBefore, list, sizeof(list)));
    TEST_ASSERT_EQUAL_INT(0, memcmp(&ownerBefore, &o, sizeof(o)));
    TEST_ASSERT_EQUAL_UINT16(out, outAgain);
}

// ---------------------------------------------------------------------------
// Shared wounded predicate (same rule Blood Fury uses)
// ---------------------------------------------------------------------------

static void test_shared_wounded_predicate(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillIsWounded(13, 30));  // injured
    TEST_ASSERT_EQUAL_INT(1, SkillIsWounded(29, 30));  // one below max
    TEST_ASSERT_EQUAL_INT(1, SkillIsWounded(30, 33));  // effective max counts
    TEST_ASSERT_EQUAL_INT(0, SkillIsWounded(10, 10));  // full
    TEST_ASSERT_EQUAL_INT(0, SkillIsWounded(33, 33));  // full at effective max
    TEST_ASSERT_EQUAL_INT(0, SkillIsWounded(0, 20));   // dead
    TEST_ASSERT_EQUAL_INT(0, SkillIsWounded(0, 0));    // boundary
    TEST_ASSERT_EQUAL_INT(0, SkillIsWounded(-1, 10));  // negative snapshot
}

static void test_is_eligible_accepts_wounded_ally_in_range(void)
{
    struct SkillTargetConfig c = cfg(1, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION);
    struct SkillTargetOwner o = own(1, 4, 4);
    struct SkillTargetCandidate near = cand(2, 4, 3, 10, 30);
    struct SkillTargetCandidate diag = cand(3, 5, 5, 10, 30);
    struct SkillTargetCandidate far = cand(4, 4, 7, 10, 30);

    TEST_ASSERT_EQUAL_INT(1, SkillTargetIsEligible(&c, &o, &near));
    TEST_ASSERT_EQUAL_INT(1, SkillTargetIsEligible(&c, &o, &diag));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, &far));
}

static void test_is_eligible_rejects_self_and_ineligible(void)
{
    struct SkillTargetConfig c = cfg(1, 2, SKILL_TARGET_POLICY_LOWEST_HP_FRACTION);
    struct SkillTargetOwner o = own(1, 4, 4);
    struct SkillTargetCandidate self = cand(1, 4, 3, 10, 30);
    struct SkillTargetCandidate full = cand(2, 4, 3, 30, 30);
    struct SkillTargetCandidate dead = cand(3, 4, 3, 0, 30);
    struct SkillTargetCandidate zero = cand(0, 4, 3, 10, 30);
    struct SkillTargetCandidate excluded = cand(5, 4, 3, 10, 30);

    excluded.excluded = SKILL_TARGET_EXCL_CARRIED;

    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, &self));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, &full));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, &dead));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, &zero));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, &excluded));
}

static void test_is_eligible_null_arguments_rejected(void)
{
    struct SkillTargetConfig c = defaultCfg();
    struct SkillTargetOwner o = own(1, 4, 4);
    struct SkillTargetCandidate patient = cand(2, 4, 3, 10, 30);

    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(NULL, &o, &patient));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, NULL, &patient));
    TEST_ASSERT_EQUAL_INT(0, SkillTargetIsEligible(&c, &o, NULL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_lowest_fraction_picks_eirika);
    RUN_TEST(test_most_missing_policy_prefers_seth);
    RUN_TEST(test_fraction_beats_current_hp);
    RUN_TEST(test_exact_tie_lower_unsigned_dep_id_wins);
    RUN_TEST(test_near_tie_uses_exact_cross_multiplication);
    RUN_TEST(test_reversed_order_same_winner_both_policies);
    RUN_TEST(test_distance_boundaries);
    RUN_TEST(test_max_range_shrink_excludes_distance_five);
    RUN_TEST(test_owner_move_changes_winner);
    RUN_TEST(test_self_is_skipped);
    RUN_TEST(test_each_exclusion_flag_is_skipped);
    RUN_TEST(test_full_and_dead_hp_are_skipped);
    RUN_TEST(test_zero_dep_id_candidate_is_absence);
    RUN_TEST(test_eligible_carrier_and_ineligible_carried);
    RUN_TEST(test_identity_is_dep_id_not_character);
    RUN_TEST(test_winner_beyond_slot_62);
    RUN_TEST(test_high_bit_dep_id_preserved_exactly);
    RUN_TEST(test_null_required_pointers_rejected);
    RUN_TEST(test_negative_count_rejected);
    RUN_TEST(test_missing_storage_with_positive_count_rejected);
    RUN_TEST(test_zero_owner_id_rejected);
    RUN_TEST(test_invalid_configs_rejected);
    RUN_TEST(test_sentinel_survives_every_non_success);
    RUN_TEST(test_inputs_unchanged_across_calls);
    RUN_TEST(test_shared_wounded_predicate);
    RUN_TEST(test_is_eligible_accepts_wounded_ally_in_range);
    RUN_TEST(test_is_eligible_rejects_self_and_ineligible);
    RUN_TEST(test_is_eligible_null_arguments_rejected);
    return UNITY_END();
}
