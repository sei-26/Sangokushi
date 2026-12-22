cmake_minimum_required(VERSION 3.20)
project(SangokushiRules LANGUAGES CXX)

# Portable simulation target: no Siv3D SDK, textures, audio or windowing required.
# The native game remains in Sangokushi.sln. This library can later be linked
# into another engine through a deliberately small adapter.
add_library(sangokushi_rules STATIC
    NewGame/JourneyCouncil.cpp
    NewGame/JourneyBattleMomentum.cpp
    NewGame/JourneyCampaignOverview.cpp
    NewGame/JourneyReserveWork.cpp
    NewGame/JourneyCommitment.cpp
    NewGame/JourneyCoordinatedRelief.cpp
    NewGame/JourneyNpcTactics.cpp
    NewGame/JourneyTacticRead.cpp
    NewGame/JourneyChoiceTradeoff.cpp
    NewGame/JourneyStrategyLegacy.cpp
    NewGame/JourneyMissionImpact.cpp
    NewGame/JourneyChapter.cpp
    NewGame/JourneyPatron.cpp
    NewGame/JourneySouth.cpp
    NewGame/JourneyXuzhou.cpp
    NewGame/JourneyXuzhouDrama.cpp
    NewGame/JourneyXuzhouRead.cpp
    NewGame/JourneyXuzhouRoles.cpp
    NewGame/JourneyXuzhouOpportunity.cpp
    NewGame/JourneyLuoyangGate.cpp
    NewGame/TacticBattlefield.cpp
    NewGame/TacticChain.cpp
    NewGame/TacticCatalog.cpp
    NewGame/TacticChainActions.cpp
    NewGame/BattleIntelligence.cpp
    NewGame/StrategistJourney.cpp
    NewGame/StrategistJourneyAI.cpp
    NewGame/JourneyEnemyPlan.cpp
    NewGame/JourneyEnemyDoctrine.cpp
    NewGame/JourneyStrategicResponse.cpp
    NewGame/JourneyCampaignSupport.cpp
    NewGame/JourneyAutoBattle.cpp
    NewGame/JourneyAutoEngagement.cpp
    NewGame/JourneyAutoTactics.cpp
    NewGame/JourneyBattleChoices.cpp
    NewGame/JourneyAutoPosition.cpp
    NewGame/JourneyCoalitionYield.cpp
    NewGame/JourneyYangrenYield.cpp
    NewGame/JourneyYangrenEscort.cpp
    NewGame/JourneyRealtime.cpp
    NewGame/JourneyRealtimeRouting.cpp
    NewGame/JourneyMarch.cpp
    NewGame/JourneySave.cpp
    NewGame/JourneySaveValidation.cpp
    NewGame/JourneyArchiveWorld.cpp
    NewGame/JourneyArchiveBattle.cpp
    NewGame/JourneyArchiveSession.cpp
    NewGame/JourneyOpening.cpp
    NewGame/JourneyBattleStory.cpp
    NewGame/JourneyAssignment.cpp
    NewGame/JourneyAssignmentOrders.cpp
    NewGame/JourneyPlanExample.cpp
    NewGame/JourneyPlanAdvice.cpp
    NewGame/JourneyPreparation.cpp
    NewGame/JourneyCampaign.cpp
    NewGame/JourneyCampaignDrama.cpp
    NewGame/JourneyDrama.cpp
    NewGame/JourneyRelief.cpp
    NewGame/JourneyReliefDrama.cpp
    NewGame/JourneyReliefAdvice.cpp
    NewGame/JourneyPreparationDrama.cpp
    NewGame/JourneyCouncilStage.cpp
    NewGame/JourneyCouncilBrief.cpp
    NewGame/JourneyPortAssault.cpp
    NewGame/JourneyGuangzong.cpp
    NewGame/JourneyGrandBattle.cpp
    NewGame/JourneyGrandApproach.cpp
    NewGame/JourneyPrelude.cpp
    NewGame/JourneyPreludeOpening.cpp
    NewGame/JourneyPreludeAftermath.cpp
    NewGame/JourneyCoalitionBattle.cpp
    NewGame/JourneyCoalitionDrama.cpp
    NewGame/JourneyYangrenBattle.cpp
    NewGame/JourneyYangrenDrama.cpp
    NewGame/JourneyGrandDrama.cpp
    NewGame/JourneyGrandStrategyDrama.cpp
    NewGame/JourneyCouncilDrama.cpp
    NewGame/JourneyEpisode.cpp
    NewGame/JourneyEpisodeCouncil.cpp
    NewGame/JourneyEpisodeAftermath.cpp
    NewGame/JourneyDutyAftermath.cpp
    NewGame/JourneyCoalitionEpisode.cpp
    NewGame/JourneyYellowTurbanEpisode.cpp
    NewGame/JourneyAftermathRole.cpp
    NewGame/JourneyAftermathRoleVoices.cpp
    NewGame/JourneyContributionAftermath.cpp
    NewGame/JourneyContributionVoices.cpp
    NewGame/JourneyContributionPlan.cpp
    NewGame/JourneyContributionCouncil.cpp
    NewGame/JourneySupport.cpp
    NewGame/JourneySupportContext.cpp
    NewGame/JourneySupportActions.cpp
    NewGame/JourneySupportActionPreview.cpp
    NewGame/JourneySupportCombination.cpp
    NewGame/JourneySupportFollowup.cpp
    NewGame/JourneyDefense.cpp
    NewGame/JourneyDefenseAftermath.cpp
    NewGame/JourneyDefenseVoices.cpp
    NewGame/JourneyDefenseAdvice.cpp
    NewGame/JourneyDefenseRetryPlan.cpp
    NewGame/JourneyDefenseRetryCouncil.cpp
    NewGame/JourneyChainSignal.cpp
    NewGame/JourneyBattleWatch.cpp
    NewGame/JourneyOrderRead.cpp
    NewGame/StrategistJourneyObjectives.cpp
    NewGame/StrategistBattle.cpp
    NewGame/StrategistBattleIntelligence.cpp
    NewGame/StrategistBattleOperations.cpp
    NewGame/Campaign.cpp
    NewGame/CampaignRoster.cpp
    NewGame/CampaignRegions.cpp
    NewGame/CampaignAI.cpp
    NewGame/CampaignAIPlanning.cpp
    NewGame/CampaignAIArmies.cpp
    NewGame/CampaignAIOperations.cpp
    NewGame/CampaignAssignments.cpp
    NewGame/CampaignLogistics.cpp
    NewGame/CampaignCombat.cpp
    NewGame/CampaignBattleRules.cpp
    NewGame/CampaignBattlefield.cpp
    NewGame/CampaignDailyCombat.cpp
    NewGame/CampaignDiplomacy.cpp
    NewGame/CampaignEconomy.cpp
    NewGame/CampaignTraining.cpp
    NewGame/CampaignGovernance.cpp
    NewGame/CampaignDevelopment.cpp
    NewGame/CampaignOfficers.cpp
    NewGame/CampaignOrders.cpp
    NewGame/CampaignReturn.cpp
    NewGame/CampaignSupply.cpp
    NewGame/CampaignTurn.cpp
)
target_compile_features(sangokushi_rules PUBLIC cxx_std_17)
target_include_directories(sangokushi_rules PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/NewGame")
set_target_properties(sangokushi_rules PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(sangokushi_rules PUBLIC /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    function(add_rules_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE sangokushi_rules)
        # Tests use assert, including Release configurations.
        if(MSVC)
            target_compile_options(${name} PRIVATE /UNDEBUG)
            target_link_options(${name} PRIVATE /STACK:8388608)
        else()
            target_compile_options(${name} PRIVATE -UNDEBUG)
            if(WIN32)
                target_link_options(${name} PRIVATE -Wl,--stack,8388608)
            endif()
        endif()
        add_test(NAME ${name} COMMAND ${name})
    endfunction()
    add_rules_test(tactic_chain tests/TacticChainTests.cpp)
    add_rules_test(tactic_repertoire tests/TacticRepertoireTests.cpp)
    add_rules_test(tactic_combo tests/TacticComboTests.cpp)
    add_rules_test(journey_battle_story tests/JourneyBattleStoryTests.cpp)
    add_rules_test(journey_realtime tests/JourneyRealtimeTests.cpp)
    add_rules_test(journey_auto tests/JourneyAutoBattleTests.cpp)
    add_rules_test(journey_grand tests/JourneyGrandBattleTests.cpp)
    add_rules_test(journey_grand_strategy tests/JourneyGrandStrategyTests.cpp)
    add_rules_test(journey_strategic_response tests/JourneyStrategicResponseTests.cpp)
    add_rules_test(journey_war_flow tests/JourneyWarFlowTests.cpp)
    add_rules_test(journey_campaign_arc tests/JourneyCampaignArcTests.cpp)
    add_rules_test(journey_campaign_support tests/JourneyCampaignSupportTests.cpp)
    add_rules_test(journey_luoyang_gate tests/JourneyLuoyangGateTests.cpp)
    add_rules_test(journey_pacing_decision tests/JourneyPacingDecisionTests.cpp)
    add_rules_test(journey_command_clarity tests/JourneyCommandClarityTests.cpp)
    add_rules_test(journey_battle_momentum tests/JourneyBattleMomentumTests.cpp)
    add_rules_test(journey_momentum_decisions tests/JourneyMomentumDecisionTests.cpp)
    add_rules_test(journey_choice_tradeoff tests/JourneyChoiceTradeoffTests.cpp)
    add_rules_test(journey_strategy_legacy tests/JourneyStrategyLegacyTests.cpp)
    add_rules_test(journey_mission_impact tests/JourneyMissionImpactTests.cpp)
    add_rules_test(journey_xuzhou tests/JourneyXuzhouTests.cpp)
    add_rules_test(journey_xuzhou_read tests/JourneyXuzhouReadTests.cpp)
    add_rules_test(journey_xuzhou_roles tests/JourneyXuzhouRoleTests.cpp)
    add_rules_test(journey_xuzhou_opportunity tests/JourneyXuzhouOpportunityTests.cpp)
    add_rules_test(journey_commitment tests/JourneyCommitmentTests.cpp)
    add_rules_test(journey_coordinated_relief tests/JourneyCoordinatedReliefTests.cpp)
    add_rules_test(journey_npc_tactics tests/JourneyNpcTacticsTests.cpp)
    add_rules_test(journey_tactic_read tests/JourneyTacticReadTests.cpp)
    add_rules_test(journey_council_decision tests/JourneyCouncilDecisionTests.cpp)
    add_rules_test(journey_chapter tests/JourneyChapterTests.cpp)
    add_rules_test(journey_epic_campaign tests/JourneyEpicCampaignTests.cpp)
    add_rules_test(journey_coalition_grand tests/JourneyCoalitionGrandTests.cpp)
    add_rules_test(journey_council_stage tests/JourneyCouncilStageTests.cpp)
    add_rules_test(tactic_battlefield tests/TacticBattlefieldTests.cpp)
    add_rules_test(journey_march tests/JourneyMarchTests.cpp)
    add_rules_test(journey_save tests/JourneySaveTests.cpp)
    add_rules_test(journey_assignments tests/JourneyAssignmentTests.cpp)
    add_rules_test(journey_duty_aftermath tests/JourneyDutyAftermathTests.cpp)
    add_rules_test(journey_accessibility tests/JourneyAccessibilityTests.cpp)
    add_rules_test(journey_plan_advice tests/JourneyPlanAdviceTests.cpp)
    add_rules_test(journey_campaign_pacing tests/JourneyCampaignPacingTests.cpp)
    add_rules_test(journey_preparation tests/JourneyPreparationTests.cpp)
    add_rules_test(journey_relief_story tests/JourneyReliefStoryTests.cpp)
    add_rules_test(journey_role_aftermath tests/JourneyRoleAftermathTests.cpp)
    add_rules_test(journey_contribution_aftermath tests/JourneyContributionAftermathTests.cpp)
    add_rules_test(journey_cooperation_plan tests/JourneyCooperationPlanTests.cpp)
    add_rules_test(journey_support tests/JourneySupportTests.cpp)
    add_rules_test(journey_support_actions tests/JourneySupportActionTests.cpp)
    add_rules_test(journey_support_combination tests/JourneySupportCombinationTests.cpp)
    add_rules_test(journey_defense tests/JourneyDefenseTests.cpp)
    add_rules_test(journey_defense_history tests/JourneyDefenseHistoryTests.cpp)
    add_rules_test(journey_defense_save tests/JourneyDefenseSaveTests.cpp)
    add_rules_test(journey_defense_aftermath tests/JourneyDefenseAftermathTests.cpp)
    add_rules_test(journey_retry_defense tests/JourneyRetryDefenseTests.cpp)
    add_rules_test(journey_retry_defense_save tests/JourneyRetryDefenseSaveTests.cpp)
    add_rules_test(journey_defense_retry_council tests/JourneyDefenseRetryCouncilTests.cpp)
    add_rules_test(journey_relief_advice tests/JourneyReliefAdviceTests.cpp)
    add_rules_test(journey_relief_approach tests/JourneyReliefApproachTests.cpp)
    add_rules_test(journey_opening tests/JourneyOpeningTests.cpp)
    add_rules_test(journey_prelude_opening tests/JourneyPreludeOpeningTests.cpp)
    add_rules_test(journey_chain_signal tests/JourneyChainSignalTests.cpp)
    add_rules_test(journey_battle_watch tests/JourneyBattleWatchTests.cpp)
    add_rules_test(journey_enemy_plans tests/JourneyEnemyPlanTests.cpp)
    add_rules_test(journey_enemy_doctrine tests/JourneyEnemyDoctrineTests.cpp)
    add_rules_test(journey_battle_choices tests/JourneyBattleChoiceTests.cpp)
    add_rules_test(journey_missions tests/JourneyMissionTests.cpp)
    add_rules_test(journey_battlefields tests/JourneyBattlefieldTests.cpp)
    add_rules_test(journey_playthrough tests/JourneyPlaythroughTests.cpp)
    add_test(NAME journey_story_playthrough COMMAND journey_playthrough --story)
    add_rules_test(campaign_regression tests/CampaignTests.cpp)
    add_rules_test(observation_and_operations tests/StrategistOperationsTests.cpp)
endif()
