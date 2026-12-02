/*
 * test_list.h — 모든 테스트 이름 목록 (X-매크로)
 * 여기에 한 줄 추가하면 test_main.c 의 표와 CTest 등록에 모두 들어갑니다.
 */
TEST_ENTRY(rng_is_deterministic)
TEST_ENTRY(rng_range_stays_in_bounds)
TEST_ENTRY(clock_math) /* clock_math 검사를 실행 목록에 등록함 */
TEST_ENTRY(events_grow_and_drop_oldest)
TEST_ENTRY(economy_bank_rules)
TEST_ENTRY(grid_generation_is_deterministic) /* grid_generation_is_deterministic 검사를 실행 목록에 등록함 */
TEST_ENTRY(grid_fair_start_many_seeds)
TEST_ENTRY(grid_connectivity_many_seeds)
TEST_ENTRY(grid_terrain_mix_is_reasonable) /* grid_terrain_mix_is_reasonable 검사를 실행 목록에 등록함 */
TEST_ENTRY(world_create_and_destroy)
TEST_ENTRY(world_rejects_bad_params)
TEST_ENTRY(world_tick_emits_events) /* world_tick_emits_events 검사를 실행 목록에 등록함 */
TEST_ENTRY(world_same_seed_same_state)
TEST_ENTRY(world_out_of_memory_is_clean)
TEST_ENTRY(validate_detects_corruption) /* validate_detects_corruption 검사를 실행 목록에 등록함 */
TEST_ENTRY(api_rejects_null_and_bad_args)
TEST_ENTRY(api_struct_sizes_and_config)
TEST_ENTRY(api_events_drain) /* api_events_drain 검사를 실행 목록에 등록함 */
TEST_ENTRY(save_roundtrip_same_hash)
TEST_ENTRY(save_keeps_backup)
TEST_ENTRY(save_korean_path) /* save_korean_path 검사를 실행 목록에 등록함 */
TEST_ENTRY(save_refuses_invalid_world)
TEST_ENTRY(load_missing_file)
TEST_ENTRY(load_wrong_version) /* load_wrong_version 검사를 실행 목록에 등록함 */
TEST_ENTRY(load_rejects_bad_values)
TEST_ENTRY(load_truncated_files)
TEST_ENTRY(load_garbled_files) /* load_garbled_files 검사를 실행 목록에 등록함 */
TEST_ENTRY(load_out_of_memory_is_clean)
TEST_ENTRY(save_peek_summarizes_slot)
TEST_ENTRY(save_peek_broken_offers_backup) /* save_peek_broken_offers_backup 검사를 실행 목록에 등록함 */
TEST_ENTRY(castle_name_check)
TEST_ENTRY(platform_replace_and_copy)
TEST_ENTRY(defs_builtin_roundtrip) /* defs_builtin_roundtrip 검사를 실행 목록에 등록함 */
TEST_ENTRY(defs_errors_keep_defaults)
TEST_ENTRY(defs_traits_and_names_grow)
TEST_ENTRY(entity_links_both_directions) /* entity_links_both_directions 검사를 실행 목록에 등록함 */
TEST_ENTRY(placement_rules)
TEST_ENTRY(placement_roads_and_paths)
TEST_ENTRY(demolish_refunds_and_unlinks) /* demolish_refunds_and_unlinks 검사를 실행 목록에 등록함 */
TEST_ENTRY(villager_handshake_stale_rev)
TEST_ENTRY(production_only_while_working)
TEST_ENTRY(consumption_and_starvation) /* consumption_and_starvation 검사를 실행 목록에 등록함 */
TEST_ENTRY(wages_and_taxes)
TEST_ENTRY(departure_after_low_mood)
TEST_ENTRY(immigration_needs_housing_and_food) /* immigration_needs_housing_and_food 검사를 실행 목록에 등록함 */
TEST_ENTRY(auto_and_manual_assignment)
TEST_ENTRY(auto_assign_unstaffed_type_first)
TEST_ENTRY(autumn_immigration_needs_winter_food) /* autumn_immigration_needs_winter_food 검사를 실행 목록에 등록함 */
TEST_ENTRY(debug_stress_town)
TEST_ENTRY(save_roundtrip_colony)
TEST_ENTRY(winter_farms_stop_and_houses_burn_wood) /* winter_farms_stop_and_houses_burn_wood 검사를 실행 목록에 등록함 */
TEST_ENTRY(nature_forecast_then_drought)
TEST_ENTRY(nature_events_follow_seasons)
TEST_ENTRY(storm_damage_ruin_and_repair) /* storm_damage_ruin_and_repair 검사를 실행 목록에 등록함 */
TEST_ENTRY(sickness_and_healer)
TEST_ENTRY(market_trade_rules)
TEST_ENTRY(merchant_visits_and_deals) /* merchant_visits_and_deals 검사를 실행 목록에 등록함 */
TEST_ENTRY(ledger_matches_bank)
TEST_ENTRY(save_roundtrip_world_pressure)
TEST_ENTRY(threat_first_bandits_announced) /* threat_first_bandits_announced 검사를 실행 목록에 등록함 */
TEST_ENTRY(raid_start_flee_and_guards)
TEST_ENTRY(raid_reports_apply)
TEST_ENTRY(raid_times_out) /* raid_times_out 검사를 실행 목록에 등록함 */
TEST_ENTRY(ruined_wall_is_passable)
TEST_ENTRY(no_repair_during_raid)
TEST_ENTRY(sheltered_villagers_eat) /* sheltered_villagers_eat 검사를 실행 목록에 등록함 */
TEST_ENTRY(research_flow)
TEST_ENTRY(research_effects_and_save)
TEST_ENTRY(rank_up_rules) /* rank_up_rules 검사를 실행 목록에 등록함 */
TEST_ENTRY(victory_at_royal_castle)
TEST_ENTRY(keep_falls_defeat)
TEST_ENTRY(population_zero_defeat) /* population_zero_defeat 검사를 실행 목록에 등록함 */
TEST_ENTRY(tutorial_objectives)
TEST_ENTRY(guide_start_and_info_steps)
TEST_ENTRY(guide_full_playthrough) /* guide_full_playthrough 검사를 실행 목록에 등록함 */
TEST_ENTRY(guide_holds_raids_until_defense)
TEST_ENTRY(guide_save_roundtrip)
TEST_ENTRY(difficulty_presets) /* difficulty_presets 검사를 실행 목록에 등록함 */
TEST_ENTRY(research_and_rank_files)
TEST_ENTRY(building_def_counted_terrain)
TEST_ENTRY(enemy_defs_and_composition) /* enemy_defs_and_composition 검사를 실행 목록에 등록함 */
TEST_ENTRY(threat_save_roundtrip)
TEST_ENTRY(expansion_world_and_save)
TEST_ENTRY(expansion_fuel_and_recipe) /* expansion_fuel_and_recipe 검사를 실행 목록에 등록함 */
TEST_ENTRY(expansion_harvest_once)
TEST_ENTRY(expansion_rotation_and_road_guard)
TEST_ENTRY(expansion_medical_and_growth) /* expansion_medical_and_growth 검사를 실행 목록에 등록함 */
TEST_ENTRY(expansion_alert_and_departure)
TEST_ENTRY(expansion_shared_logging)
TEST_ENTRY(expansion_protected_gate) /* expansion_protected_gate 검사를 실행 목록에 등록함 */
TEST_ENTRY(expansion_candidates_and_housing)
TEST_ENTRY(expansion_feed_before_output)
TEST_ENTRY(expansion_xp_and_stock) /* expansion_xp_and_stock 검사를 실행 목록에 등록함 */
TEST_ENTRY(expansion_allocation_failures)
TEST_ENTRY(expansion_validation_bounds)
TEST_ENTRY(expansion_contract_deadline) /* expansion_contract_deadline 검사를 실행 목록에 등록함 */
TEST_ENTRY(expansion_magic_consumption)
TEST_ENTRY(expansion_gate_connectivity)
TEST_ENTRY(expansion_nearest_refuge) /* expansion_nearest_refuge 검사를 실행 목록에 등록함 */
TEST_ENTRY(expansion_guaranteed_starter_waves)
TEST_ENTRY(expansion_repair_protection)
TEST_ENTRY(settlement_population_floor_and_refill) /* settlement_population_floor_and_refill 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_immigration_status)
TEST_ENTRY(settlement_long_happiness)
TEST_ENTRY(settlement_manor_promotion_save) /* settlement_manor_promotion_save 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_market_split_quotes)
TEST_ENTRY(settlement_ecology_water_and_roads)
TEST_ENTRY(settlement_migrant_fog_and_save) /* settlement_migrant_fog_and_save 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_weighted_hubs)
TEST_ENTRY(settlement_water_temperature_and_fishing)
TEST_ENTRY(settlement_hunting_and_debug_cap) /* settlement_hunting_and_debug_cap 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_attack_impact_and_save)
TEST_ENTRY(labor_identity_and_save)
TEST_ENTRY(labor_actual_labor_and_xp) /* labor_actual_labor_and_xp 검사를 실행 목록에 등록함 */
TEST_ENTRY(labor_event_labor_and_services)
TEST_ENTRY(labor_visibility_trade_and_centers)
TEST_ENTRY(labor_livestock_age_and_breeding) /* labor_livestock_age_and_breeding 검사를 실행 목록에 등록함 */
TEST_ENTRY(labor_raids_summons_and_drops)
TEST_ENTRY(labor_exact_crop_and_magic_cost)
TEST_ENTRY(labor_medical_actual_staff) /* labor_medical_actual_staff 검사를 실행 목록에 등록함 */
TEST_ENTRY(lifecycle_rules_and_save)
TEST_ENTRY(lifecycle_discovery_timer_and_shift)

TEST_ENTRY(workforce_economy_and_vision) /* workforce_economy_and_vision 검사를 실행 목록에 등록함 */
TEST_ENTRY(workforce_uniform_route)

TEST_ENTRY(services_world_and_clay)
TEST_ENTRY(services_barter_atomic) /* services_barter_atomic 검사를 실행 목록에 등록함 */
TEST_ENTRY(services_exile_floor)
TEST_ENTRY(services_forecast_rng)
TEST_ENTRY(services_bridge_and_boats) /* services_bridge_and_boats 검사를 실행 목록에 등록함 */
TEST_ENTRY(services_merchant_visit_and_save)
TEST_ENTRY(services_water_and_medicine)
TEST_ENTRY(services_meal_water_hygiene) /* services_meal_water_hygiene 검사를 실행 목록에 등록함 */
TEST_ENTRY(services_hunter_retaliation)

TEST_ENTRY(content_harvest_six_days)
TEST_ENTRY(content_immigration_samples) /* content_immigration_samples 검사를 실행 목록에 등록함 */
TEST_ENTRY(content_livestock_purchase)
TEST_ENTRY(content_rank_groups)
TEST_ENTRY(content_medical_qualification) /* content_medical_qualification 검사를 실행 목록에 등록함 */
TEST_ENTRY(content_catalog)
TEST_ENTRY(content_harvest_actual_tick)
TEST_ENTRY(content_livestock_daily_budget) /* content_livestock_daily_budget 검사를 실행 목록에 등록함 */

TEST_ENTRY(current_save_cycles)
TEST_ENTRY(current_save_unsupported)
TEST_ENTRY(current_save_integrity) /* current_save_integrity 검사를 실행 목록에 등록함 */
TEST_ENTRY(achievement_catalog_and_rewards)
TEST_ENTRY(achievement_progress_and_save)
TEST_ENTRY(wildlife_generation_table) /* wildlife_generation_table 검사를 실행 목록에 등록함 */
TEST_ENTRY(wildlife_counterattack_timing)
TEST_ENTRY(bridge_shared_water_invariance)
TEST_ENTRY(ui_rule_queries) /* ui_rule_queries 검사를 실행 목록에 등록함 */
TEST_ENTRY(final_time_and_keep)
TEST_ENTRY(final_dragon_calendar)
TEST_ENTRY(final_dragon_phases_rewards) /* final_dragon_phases_rewards 검사를 실행 목록에 등록함 */
TEST_ENTRY(final_battle_save_and_loot)
TEST_ENTRY(final_raid_results)

TEST_ENTRY(final_battle_notices) /* final_battle_notices 검사를 실행 목록에 등록함 */
TEST_ENTRY(final_air_validation)
TEST_ENTRY(final_skill_timing)
TEST_ENTRY(final_battle_checkpoints) /* final_battle_checkpoints 검사를 실행 목록에 등록함 */

TEST_ENTRY(settlement_00)
TEST_ENTRY(settlement_01)
TEST_ENTRY(settlement_02) /* settlement_02 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_03)
TEST_ENTRY(settlement_04)
TEST_ENTRY(settlement_05) /* settlement_05 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_06)
TEST_ENTRY(settlement_07)
TEST_ENTRY(settlement_08) /* settlement_08 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_09)
TEST_ENTRY(settlement_10)
TEST_ENTRY(settlement_11) /* settlement_11 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_12)
TEST_ENTRY(settlement_13)
TEST_ENTRY(settlement_14) /* settlement_14 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_15)
TEST_ENTRY(settlement_16)
TEST_ENTRY(settlement_17) /* settlement_17 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_18)
TEST_ENTRY(settlement_19)
TEST_ENTRY(settlement_20) /* settlement_20 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_21)
TEST_ENTRY(settlement_22)
TEST_ENTRY(settlement_23) /* settlement_23 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_24)
TEST_ENTRY(settlement_25)
TEST_ENTRY(settlement_26) /* settlement_26 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_27)
TEST_ENTRY(settlement_28)
TEST_ENTRY(settlement_29) /* settlement_29 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_30)
TEST_ENTRY(settlement_31)
TEST_ENTRY(settlement_32) /* settlement_32 검사를 실행 목록에 등록함 */
TEST_ENTRY(settlement_33)
TEST_ENTRY(settlement_34)
TEST_ENTRY(settlement_35) /* settlement_35 검사를 실행 목록에 등록함 */

TEST_ENTRY(settlement_36)

TEST_ENTRY(settlement_37)
TEST_ENTRY(settlement_38) /* settlement_38 검사를 실행 목록에 등록함 */

TEST_ENTRY(settlement_39)
TEST_ENTRY(settlement_40)
TEST_ENTRY(update_catalog) /* update_catalog 검사를 실행 목록에 등록함 */
TEST_ENTRY(housing_resize_load)
TEST_ENTRY(update_herbs)
TEST_ENTRY(update_furnace_fuel) /* update_furnace_fuel 검사를 실행 목록에 등록함 */
TEST_ENTRY(update_mine_cap)
TEST_ENTRY(update_ledger_transactions)
TEST_ENTRY(update_bridge_refresh) /* update_bridge_refresh 검사를 실행 목록에 등록함 */
TEST_ENTRY(update_dragon_geometry)
TEST_ENTRY(update_v17_migration)
TEST_ENTRY(update_breeding) /* update_breeding 검사를 실행 목록에 등록함 */
TEST_ENTRY(building_size_staff_update) /* 광산 규격과 미술관 정원을 검증함 */
TEST_ENTRY(mine_footprint_load) /* 기존 광산 저장의 안전한 점유 확장을 검증함 */
