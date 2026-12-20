# Source lists of gpl-defrag's native game modules, read by engine/gamecode.mk.
# One name per .c file; bg_* and q_* come from code/game. Native only: no QVM build (decision 2026-12-18).

QA_SRC = \
 g_main g_syscalls \
 bg_misc bg_lib bg_pmove bg_slidemove bg_phy \
 q_math q_shared \
 ai_dmnet ai_dmq3 ai_team ai_main ai_chat ai_cmd ai_vcmd \
 g_active g_arenas g_bot g_client g_cmds g_combat g_items g_mem g_misc \
 g_missile g_mover g_rotation g_session g_spawn g_svcmds g_target g_team \
 g_trigger g_unlagged g_utils g_weapon \

CG_SRC = \
 cg_main cg_syscalls \
 cg_consolecmds cg_draw cg_drawtools cg_effects cg_ents cg_event cg_info \
 cg_localents cg_marks cg_players cg_playerstate cg_predict cg_scoreboard \
 cg_servercmds cg_snapshot cg_view cg_weapons cg_cgaz \
 cg_superhud cg_superhud_compat cg_superhud_configparser cg_superhud_edit cg_superhud_element_ammomessage \
 cg_superhud_element_announcer cg_superhud_element_attackdefend cg_superhud_element_attacker_icon \
 cg_superhud_element_attacker_name cg_superhud_element_centermessage cg_superhud_element_chat cg_superhud_element_defragtimer \
 cg_superhud_element_flagstatus cg_superhud_element_followmessage cg_superhud_element_fps \
 cg_superhud_element_fragmessage cg_superhud_element_gametime cg_superhud_element_gametype \
 cg_superhud_element_grid cg_superhud_element_itempickup cg_superhud_element_itempickupicon \
 cg_superhud_element_laststanding cg_superhud_element_localtime cg_superhud_element_location \
 cg_superhud_element_name cg_superhud_element_ng cg_superhud_element_ngp cg_superhud_element_obituaries \
 cg_superhud_element_player_name cg_superhud_element_player_stats cg_superhud_element_powerup \
 cg_superhud_element_pred cg_superhud_element_rankmessage cg_superhud_element_recordmessage \
 cg_superhud_element_reward cg_superhud_element_roundscoreboard cg_superhud_element_roundwarmup \
 cg_superhud_element_sbab cg_superhud_element_sbac cg_superhud_element_sbai cg_superhud_element_sbamb \
 cg_superhud_element_sbamc cg_superhud_element_sbami cg_superhud_element_sbhb cg_superhud_element_sbhc \
 cg_superhud_element_sbhi cg_superhud_element_score cg_superhud_element_spawnprotect \
 cg_superhud_element_specmessage cg_superhud_element_spectators cg_superhud_element_speed \
 cg_superhud_element_target_name cg_superhud_element_target_status cg_superhud_element_team \
 cg_superhud_element_teamcount cg_superhud_element_tempAcc cg_superhud_element_timelimit \
 cg_superhud_element_vmw cg_superhud_element_warmupinfo cg_superhud_element_weapon_stats \
 cg_superhud_element_weaponlist cg_superhud_private cg_superhud_util cg_shud_defrag cg_zone \
 bg_slidemove bg_pmove bg_phy bg_lib bg_misc \
 q_math q_shared \

# The menus: NOTQ3L's q3_ui and OSP2-BE's BE UI (code/beui, its IMPORT.md), built against their own headers
UI_SRC = \
 be_ui/beui_main \
 be_ui/beui_overrides \
 be_ui/beui_qlcvars \
 be_ui/screens/beui_bots \
 be_ui/screens/beui_colors \
 be_ui/screens/beui_connect \
 be_ui/screens/beui_createserver \
 be_ui/screens/beui_crosshair \
 be_ui/screens/beui_cvar_desc \
 be_ui/screens/beui_demos \
 be_ui/screens/beui_editkit \
 be_ui/screens/beui_favcards \
 be_ui/screens/beui_favdns \
 be_ui/screens/beui_fxpreview \
 be_ui/screens/beui_ingame \
 be_ui/screens/beui_layout \
 be_ui/screens/beui_list \
 be_ui/screens/beui_mainmenu \
 be_ui/screens/beui_maps \
 be_ui/screens/beui_models \
 be_ui/screens/beui_player \
 be_ui/screens/beui_preview \
 be_ui/screens/beui_serverinfo \
 be_ui/screens/beui_serverlist \
 be_ui/screens/beui_servers \
 be_ui/screens/beui_settings \
 be_ui/screens/beui_settings_data \
 be_ui/screens/beui_shud_doc \
 be_ui/screens/beui_shud_edit \
 be_ui/screens/beui_shud_meta \
 be_ui/screens/beui_shud_props \
 be_ui/screens/beui_solo \
 be_ui/screens/beui_srvstatus \
 be_ui/screens/beui_superhud \
 be_ui/screens/beui_team \
 be_ui/screens/beui_ttwheel \
 be_ui/screens/beui_vote \
 be_ui/screens/beui_vote_data \
 be_ui/shared/be_demoscan \
 be_ui/shared/be_loadscreen \
 be_ui/shared/be_msg \
 be_ui/uikit/uik_colorpicker \
 be_ui/uikit/uik_confirm \
 be_ui/uikit/uik_core \
 be_ui/uikit/uik_draw \
 be_ui/uikit/uik_flags \
 be_ui/uikit/uik_screen \
 be_ui/uikit/uik_table \
 be_ui/uikit/uik_textedit \
 be_ui/uikit/uik_widgets \
 game/bg_lib \
 game/bg_misc \
 q3_ui/ui_addbots \
 q3_ui/ui_advanced \
 q3_ui/ui_atoms \
 q3_ui/ui_cdkey \
 q3_ui/ui_cinematics \
 q3_ui/ui_colorparse \
 q3_ui/ui_colorpicker \
 q3_ui/ui_confirm \
 q3_ui/ui_connect \
 q3_ui/ui_controls2 \
 q3_ui/ui_credits \
 q3_ui/ui_credits2 \
 q3_ui/ui_cvardescriptions \
 q3_ui/ui_demo2 \
 q3_ui/ui_display \
 q3_ui/ui_favourite_server \
 q3_ui/ui_fav_server_parse \
 q3_ui/ui_gameinfo \
 q3_ui/ui_ingame \
 q3_ui/ui_loadconfig \
 q3_ui/ui_main \
 q3_ui/ui_md5 \
 q3_ui/ui_menu \
 q3_ui/ui_mfield \
 q3_ui/ui_mods \
 q3_ui/ui_network \
 q3_ui/ui_options \
 q3_ui/ui_ospdrawtools \
 q3_ui/ui_playermodel \
 q3_ui/ui_players \
 q3_ui/ui_playersettings \
 q3_ui/ui_preferences \
 q3_ui/ui_qmenu \
 q3_ui/ui_removebots \
 q3_ui/ui_saveconfig \
 q3_ui/ui_serverinfo \
 q3_ui/ui_servers2 \
 q3_ui/ui_server_status \
 q3_ui/ui_setup \
 q3_ui/ui_sound \
 q3_ui/ui_sparena \
 q3_ui/ui_specifyserver \
 q3_ui/ui_splevel \
 q3_ui/ui_sppostgame \
 q3_ui/ui_spskill \
 q3_ui/ui_startserver \
 q3_ui/ui_status_sign \
 q3_ui/ui_superhudconfig \
 q3_ui/ui_syscalls \
 q3_ui/ui_team \
 q3_ui/ui_teamorders \
 q3_ui/ui_video \
 q3_ui/ui_votemenu \
 q3_ui/ui_votemenu_custom \
 q3_ui/ui_votemenu_fraglimit \
 q3_ui/ui_votemenu_gametype \
 q3_ui/ui_votemenu_kick \
 q3_ui/ui_votemenu_map \
 q3_ui/ui_votemenu_timelimit \
 qcommon/a51_fonts \
 qcommon/be_font_shadow \
 qcommon/beinfo_cfg \
 qcommon/beinfo_colors \
 qcommon/common \
 qcommon/engine_fonts \
 qcommon/l_crc \
 qcommon/osp_fonts \
 qcommon/ql_crosshair \
 qcommon/q_math \
 qcommon/q_shared \
