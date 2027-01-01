#include "unity.h"
#include <string.h>

#include "engine_mechanics/skill_isolation.h"
#include "constants/characters.h"
#include "constants/classes.h"

#include "skill_grants_catalog_aspiring_hero.h"
#include "fixtures/skill_grants_catalog_mixed_full.h"

void setUp(void) {}
void tearDown(void) {}

static void test_aspiring_hero_catalog_configuration(void)
{
    TEST_ASSERT_EQUAL_INT(4, SKILL_ASPIRING_HERO);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(0, SKILL_CATALOG_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_ISOLATION_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_CATALOG_GRANTS_COUNT);

    TEST_ASSERT_EQUAL_INT(SKILL_ASPIRING_HERO, sSkillDefs[0].skillId);
    TEST_ASSERT_EQUAL_INT(SKILL_EFFECT_ISOLATION, sSkillDefs[0].effectKind);
    TEST_ASSERT_EQUAL_INT(SKILL_ASPIRING_HERO, sSkillIsolationEffects[0].skillId);
    TEST_ASSERT_EQUAL_INT(20, sSkillIsolationEffects[0].hitBonus);
    TEST_ASSERT_EQUAL_INT(-10, sSkillIsolationEffects[0].avoidBonus);

    TEST_ASSERT_EQUAL_INT(SKILL_GRANT_CHARACTER, sSkillGrants[0].source);
    TEST_ASSERT_EQUAL_INT(CHARACTER_EIRIKA, sSkillGrants[0].ownerId);
    TEST_ASSERT_EQUAL_INT(SKILL_ASPIRING_HERO, sSkillGrants[0].skillId);
}

static void test_aspiring_hero_catalog_validates(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalog(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT,
        sSkillIsolationEffects, SKILL_CATALOG_ISOLATION_COUNT,
        sSkillInitiatorEffects, SKILL_CATALOG_INITIATOR_COUNT));
}

static void test_aspiring_hero_catalog_rejected_without_isolation_tables(void)
{
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacency(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacencyAndIsolation(
        sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, sSkillDefs, SKILL_CATALOG_DEFS_COUNT,
        sSkillCritEffects, SKILL_CATALOG_CRIT_COUNT, sSkillPhaseEffects, SKILL_CATALOG_PHASE_COUNT,
        sSkillAdjacencyEffects, SKILL_CATALOG_ADJACENCY_COUNT, NULL, 0));
}

static void test_aspiring_hero_ownership_only_eirika(void)
{
    TEST_ASSERT_EQUAL_INT(1, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, SKILL_ASPIRING_HERO));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_SETH, CLASS_PALADIN, SKILL_ASPIRING_HERO));
    TEST_ASSERT_EQUAL_INT(0, SkillUnitHasSkill(sSkillGrants, SKILL_CATALOG_GRANTS_COUNT, CHARACTER_EIRIKA, CLASS_EIRIKA_LORD, 1));
}

static void test_malformed_isolation_catalogs_rejected(void)
{
    static const struct SkillGrant grants[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, SKILL_ASPIRING_HERO } };
    static const struct SkillDef defs[] = { { SKILL_ASPIRING_HERO, SKILL_EFFECT_ISOLATION } };
    static const struct SkillIsolationEffect dupEffects[] =
    {
        { SKILL_ASPIRING_HERO, 20, -10 },
        { SKILL_ASPIRING_HERO, 20, -10 },
    };
    static const struct SkillIsolationEffect zeroHit[] = { { SKILL_ASPIRING_HERO, 0, -10 } };
    static const struct SkillIsolationEffect zeroAvoid[] = { { SKILL_ASPIRING_HERO, 20, 0 } };
    static const struct SkillIsolationEffect zeroId[] = { { 0, 20, -10 } };
    static const struct SkillIsolationEffect wrongSkill[] = { { 99, 20, -10 } };
    static const struct SkillCritEffect critEffect[] = { { SKILL_ASPIRING_HERO, 1, SKILL_COND_ALWAYS } };
    static const struct SkillDef critDef[] = { { SKILL_ASPIRING_HERO, SKILL_EFFECT_RAW_CRIT } };
    static const struct SkillIsolationEffect good[] = { { SKILL_ASPIRING_HERO, 20, -10 } };
    static const struct SkillGrant unknownGrant[] = { { SKILL_GRANT_CHARACTER, CHARACTER_EIRIKA, 99 } };

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_DUP_EFFECT, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, dupEffects, 2));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, zeroHit, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_CONFIG, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, zeroAvoid, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, zeroId, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, wrongSkill, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, critDef, 1, critEffect, 1, NULL, 0, NULL, 0, NULL, 0));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, critDef, 1, critEffect, 1, NULL, 0, NULL, 0, good, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_REF, SkillValidateCatalogWithAdjacencyAndIsolation(
        unknownGrant, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, good, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, NULL, 1));
    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_BAD_ARG, SkillValidateCatalogWithAdjacencyAndIsolation(
        grants, 1, defs, 1, NULL, 0, NULL, 0, NULL, 0, good, -1));
}

static void test_mixed_full_catalog_validates_with_isolation(void)
{
    TEST_ASSERT_EQUAL_INT(61, SKILL_MIXED_FULL_DEFS_COUNT);
    TEST_ASSERT_EQUAL_INT(2, SKILL_MIXED_FULL_CRIT_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_MIXED_FULL_PHASE_COUNT);
    TEST_ASSERT_EQUAL_INT(3, SKILL_MIXED_FULL_ADJACENCY_COUNT);
    TEST_ASSERT_EQUAL_INT(1, SKILL_MIXED_FULL_ISOLATION_COUNT);
    TEST_ASSERT_EQUAL_INT(110, SKILL_MIXED_FULL_GRANTS_COUNT);
    TEST_ASSERT_EQUAL_INT(20, sMixedFullIsolationEffects[0].hitBonus);
    TEST_ASSERT_EQUAL_INT(-10, sMixedFullIsolationEffects[0].avoidBonus);

    TEST_ASSERT_EQUAL_INT(SKILL_CATALOG_OK, SkillValidateFullCatalogWithPairEffectsAndAura(
        sMixedFullGrants, SKILL_MIXED_FULL_GRANTS_COUNT,
        sMixedFullDefs, SKILL_MIXED_FULL_DEFS_COUNT,
        sMixedFullCritEffects, SKILL_MIXED_FULL_CRIT_COUNT,
        sMixedFullPhaseEffects, SKILL_MIXED_FULL_PHASE_COUNT,
        sMixedFullAdjacencyEffects, SKILL_MIXED_FULL_ADJACENCY_COUNT,
        sMixedFullIsolationEffects, SKILL_MIXED_FULL_ISOLATION_COUNT,
        sMixedFullInitiatorEffects, SKILL_MIXED_FULL_INITIATOR_COUNT,
        sMixedFullPairGuardEffects, SKILL_MIXED_FULL_PAIR_GUARD_COUNT,
        sMixedFullPairAttackEffects, SKILL_MIXED_FULL_PAIR_ATTACK_COUNT,
        sMixedFullAuraEffects, SKILL_MIXED_FULL_AURA_COUNT));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_aspiring_hero_catalog_configuration);
    RUN_TEST(test_aspiring_hero_catalog_validates);
    RUN_TEST(test_aspiring_hero_catalog_rejected_without_isolation_tables);
    RUN_TEST(test_aspiring_hero_ownership_only_eirika);
    RUN_TEST(test_malformed_isolation_catalogs_rejected);
    RUN_TEST(test_mixed_full_catalog_validates_with_isolation);
    return UNITY_END();
}
