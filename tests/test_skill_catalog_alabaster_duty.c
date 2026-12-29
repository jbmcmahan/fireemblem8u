#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_condition.h"
#include "engine_mechanics/skill_adjacency.h"
#include "engine_mechanics/skill_roster.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "skill_grants_catalog_alabaster_duty.h"
#include "fixtures/skill_grants_catalog_mixed_adjacency.h"

#define FACTION_BLUE_TEST 0x00
#define FACTION_RED_TEST 0x80

void setUp(void) {}
void tearDown(void) {}

static struct SkillAdjacencyContext MakeCtx(u16 depId, u16 charId, u16 classId, s16 x, s16 y, u8 faction)
{
    struct SkillAdjacencyContext ctx;
    ctx.depId = depId;
    ctx.charId = charId;
    ctx.classId = classId;
    ctx.x = x;
    ctx.y = y;
    ctx.faction = faction;
    ctx.isValid = 1;
    return ctx;
}

static struct SkillAdjacencyNeighbor MakeNeighbor(u16 depId, u16 charId, u16 classId, s16 x, s16 y, u8 faction, u8 state)
{
    struct SkillAdjacencyNeighbor neighbor;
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

static s32 EvalProduction(const struct SkillAdjacencyContext * ctx, const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount)
{
    return SkillEvalAdjacencyRawCritBonus(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT,
        sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        ctx, neighbors, neighborCount);
}

static s32 EvalMixedAdjacency(const struct SkillAdjacencyContext * ctx, const struct SkillAdjacencyNeighbor * neighbors, s32 neighborCount)
{
    return SkillEvalAdjacencyRawCritBonus(
        sMixedAdjGrants, SKILL_MIXED_ADJ_GRANTS_COUNT,
        sMixedAdjDefs, SKILL_MIXED_ADJ_DEFS_COUNT,
        sMixedAdjAdjacencyEffects, SKILL_MIXED_ADJ_ADJACENCY_COUNT,
        ctx, neighbors, neighborCount);
}

static s32 EvalMixedCrit(const struct SkillCritContext * ctx)
{
    return SkillEvalRawCritBonus(
        sMixedAdjGrants, SKILL_MIXED_ADJ_GRANTS_COUNT,
        sMixedAdjDefs, SKILL_MIXED_ADJ_DEFS_COUNT,
        sMixedAdjCritEffects, SKILL_MIXED_ADJ_CRIT_COUNT,
        ctx, NULL);
}

static void test_alabaster_catalog_configuration(void)
{
    TEST_ASSERT_EQUAL_INT(3, SKILL_ALABASTER_DUTY);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);

    TEST_ASSERT_EQUAL_INT(SKILL_ALABASTER_DUTY, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ADJACENCY_CRIT, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(SKILL_ALABASTER_DUTY, sSkillAdjacencyEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(5, sSkillAdjacencyEffects[0].rawCritBonus);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillAdjacencyEffects[0].partnerCharId);

    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_SETH, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_ALABASTER_DUTY, sSkillGrants[0].skillId);
}

static void test_alabaster_catalog_validates(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_alabaster_ownership_only_seth(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, SKILL_ALABASTER_DUTY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, SKILL_ALABASTER_DUTY));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_FRANZ, CLASS_PALADIN, SKILL_ALABASTER_DUTY));
}

static void test_seth_adjacent_eirika_gets_bonus_all_neighbors(void)
{
    static const s16 offsets[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    s32 i;

    for (i = 0; i < 4; i++)
    {
        struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
        struct SkillAdjacencyNeighbor neighbor = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, (s16)(5 + offsets[i][0]), (s16)(5 + offsets[i][1]), FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
        TEST_ASSERT_EQUAL_INT_MESSAGE(5, EvalProduction(&ctx, &neighbor, 1), "neighbor direction");
    }
}

static void test_eirika_adjacent_seth_gets_bonus(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor neighbor = MakeNeighbor(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&ctx, &neighbor, 1));
}

static void test_full_health_qualifies(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor neighbor = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor sethNeighbor = MakeNeighbor(1, CHARACTER_SETH, CLASS_PALADIN, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&ctx, &neighbor, 1));
    ctx.depId = 2;
    ctx.charId = CHARACTER_EIRIKA;
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&ctx, &sethNeighbor, 1));
}

static void test_diagonal_and_distance_two_do_not_qualify(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor diagonal = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 6, 6, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor distanceTwo = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 7, 5, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor sameTile = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 5, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &diagonal, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &distanceTwo, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &sameTile, 1));
}

static void test_wrong_partner_and_enemy_do_not_qualify(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor wrong = MakeNeighbor(2, CHARACTER_FRANZ, CLASS_PALADIN, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor enemy = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_RED_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor redPartner = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &wrong, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &enemy, 1));
    redPartner.faction = FACTION_RED_TEST;
    ctx.faction = FACTION_RED_TEST;
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&ctx, &redPartner, 1));
}

static void test_self_and_ineligible_neighbors_do_not_qualify(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor selfNeighbor = MakeNeighbor(1, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor dead = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_DEAD);
    struct SkillAdjacencyNeighbor rescued = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_RESCUED);
    struct SkillAdjacencyNeighbor notDeployed = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NOT_DEPLOYED);
    struct SkillAdjacencyNeighbor unavailable = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_UNAVAILABLE);
    struct SkillAdjacencyNeighbor invalid = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor zeroId = MakeNeighbor(0, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);

    invalid.isValid = 0;
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &selfNeighbor, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &dead, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &rescued, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &notDeployed, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &unavailable, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &invalid, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &zeroId, 1));
}

static void test_duplicate_grants_and_multiple_neighbors_apply_once(void)
{
    static const struct SkillGrant duplicateGrants[] =
    {
        { SKILL_GRANT_CHARACTER, CHARACTER_SETH, SKILL_ALABASTER_DUTY },
        { SKILL_GRANT_CLASS, CLASS_PALADIN, SKILL_ALABASTER_DUTY },
    };
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor neighbors[2];
    neighbors[0] = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    neighbors[1] = MakeNeighbor(3, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 6, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(5, SkillEvalAdjacencyRawCritBonus(
        duplicateGrants, 2, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, &ctx, neighbors, 2));
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&ctx, neighbors, 2));
}

static void test_map_edges(void)
{
    struct SkillAdjacencyContext corner = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 0, 0, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor east = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1, 0, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor south = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 0, 1, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor westOff = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, -1, 0, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&corner, &east, 1));
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&corner, &south, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&corner, &westOff, 1));

    corner.x = 10;
    corner.y = 10;
    east.x = 9; east.y = 10;
    TEST_ASSERT_EQUAL_INT(5, EvalProduction(&corner, &east, 1));
}

static void test_invalid_inputs(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor neighbor = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    ctx.isValid = 0;
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &neighbor, 1));
    ctx.isValid = 1;
    ctx.depId = 0;
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &neighbor, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(NULL, &neighbor, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, NULL, 0));
    TEST_ASSERT_EQUAL_INT(0, EvalProduction(&ctx, &neighbor, -1));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalAdjacencyRawCritBonus(NULL, 0, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, &ctx, &neighbor, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalAdjacencyRawCritBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, NULL, 0, sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, &ctx, &neighbor, 1));
    TEST_ASSERT_EQUAL_INT(0, SkillEvalAdjacencyRawCritBonus(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT, NULL, 0, &ctx, &neighbor, 1));
}

static void test_inactive_catalog(void)
{
    struct SkillAdjacencyContext ctx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor neighbor = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    TEST_ASSERT_EQUAL_INT(0, SkillEvalAdjacencyRawCritBonus(NULL, 0, NULL, 0, NULL, 0, &ctx, &neighbor, 1));
}

static void test_mixed_fixture_seth_blood_fury_plus_adjacency_and_eirika_only_adjacency(void)
{
    struct SkillAdjacencyContext sethCtx = MakeCtx(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST);
    struct SkillAdjacencyContext eirikaCtx = MakeCtx(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST);
    struct SkillAdjacencyNeighbor eirikaNeighbor = MakeNeighbor(2, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 5, 4, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillAdjacencyNeighbor sethNeighbor = MakeNeighbor(1, CHARACTER_SETH, CLASS_PALADIN, 5, 5, FACTION_BLUE_TEST, SKILL_ROSTER_STATE_NONE);
    struct SkillCritContext woundedSeth = { CHARACTER_SETH, CLASS_PALADIN, 13, 30 };
    struct SkillCritContext fullEirika = { CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 30, 30 };

    TEST_ASSERT_EQUAL_INT(10, EvalMixedCrit(&woundedSeth));
    TEST_ASSERT_EQUAL_INT(5, EvalMixedAdjacency(&sethCtx, &eirikaNeighbor, 1));
    TEST_ASSERT_EQUAL_INT(0, EvalMixedCrit(&fullEirika));
    TEST_ASSERT_EQUAL_INT(5, EvalMixedAdjacency(&eirikaCtx, &sethNeighbor, 1));
}

static void test_adjacency_effect_missing_definition_rejected(void)
{
    static const struct SkillAdjacencyEffect missingDef[] =
    {
        { 99, 5, CHARACTER_EIRIKA },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        missingDef, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        NULL, 1));
}

static void test_adjacency_effect_for_wrong_kind_rejected(void)
{
    static const struct SkillDef critDefs[] =
    {
        { 1, SKILL_EFFECT_RAW_CRIT },
    };
    static const struct SkillCritEffect crit[] =
    {
        { 1, 10, SKILL_COND_WOUNDED },
    };
    static const struct SkillAdjacencyEffect wrongKind[] =
    {
        { 1, 5, CHARACTER_EIRIKA },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        NULL, 0, critDefs, 1, crit, 1, NULL, 0, wrongKind, 1));
}

static void test_adjacency_effect_duplicate_rejected(void)
{
    static const struct SkillAdjacencyEffect duplicate[] =
    {
        { SKILL_ALABASTER_DUTY, 5, CHARACTER_EIRIKA },
        { SKILL_ALABASTER_DUTY, 5, CHARACTER_EIRIKA },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        duplicate, 2));
}

static void test_adjacency_effect_invalid_config_rejected(void)
{
    static const struct SkillAdjacencyEffect zeroSkill[] =
    {
        { 0, 5, CHARACTER_EIRIKA },
    };
    static const struct SkillAdjacencyEffect zeroPartner[] =
    {
        { SKILL_ALABASTER_DUTY, 5, 0 },
    };
    static const struct SkillAdjacencyEffect zeroBonus[] =
    {
        { SKILL_ALABASTER_DUTY, 0, CHARACTER_EIRIKA },
    };
    static const struct SkillAdjacencyEffect negativeBonus[] =
    {
        { SKILL_ALABASTER_DUTY, -1, CHARACTER_EIRIKA },
    };
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        zeroSkill, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        zeroPartner, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        zeroBonus, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        negativeBonus, 1));
}

static void test_mixed_full_catalog_validates_with_all_effect_tables(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithAdjacency(
        sMixedAdjGrants, SKILL_MIXED_ADJ_GRANTS_COUNT,
        sMixedAdjDefs, SKILL_MIXED_ADJ_DEFS_COUNT,
        sMixedAdjCritEffects, SKILL_MIXED_ADJ_CRIT_COUNT,
        sMixedAdjPhaseEffects, SKILL_MIXED_ADJ_PHASE_COUNT,
        sMixedAdjAdjacencyEffects, SKILL_MIXED_ADJ_ADJACENCY_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithPhase(
        sMixedAdjGrants, SKILL_MIXED_ADJ_GRANTS_COUNT,
        sMixedAdjDefs, SKILL_MIXED_ADJ_DEFS_COUNT,
        sMixedAdjCritEffects, SKILL_MIXED_ADJ_CRIT_COUNT,
        sMixedAdjPhaseEffects, SKILL_MIXED_ADJ_PHASE_COUNT));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_alabaster_catalog_configuration);
    RUN_TEST(test_alabaster_catalog_validates);
    RUN_TEST(test_alabaster_ownership_only_seth);
    RUN_TEST(test_seth_adjacent_eirika_gets_bonus_all_neighbors);
    RUN_TEST(test_eirika_adjacent_seth_gets_bonus);
    RUN_TEST(test_full_health_qualifies);
    RUN_TEST(test_diagonal_and_distance_two_do_not_qualify);
    RUN_TEST(test_wrong_partner_and_enemy_do_not_qualify);
    RUN_TEST(test_self_and_ineligible_neighbors_do_not_qualify);
    RUN_TEST(test_duplicate_grants_and_multiple_neighbors_apply_once);
    RUN_TEST(test_map_edges);
    RUN_TEST(test_invalid_inputs);
    RUN_TEST(test_inactive_catalog);
    RUN_TEST(test_mixed_fixture_seth_blood_fury_plus_adjacency_and_eirika_only_adjacency);
    RUN_TEST(test_adjacency_effect_missing_definition_rejected);
    RUN_TEST(test_adjacency_effect_for_wrong_kind_rejected);
    RUN_TEST(test_adjacency_effect_duplicate_rejected);
    RUN_TEST(test_adjacency_effect_invalid_config_rejected);
    RUN_TEST(test_mixed_full_catalog_validates_with_all_effect_tables);
    return UNITY_END();
}
