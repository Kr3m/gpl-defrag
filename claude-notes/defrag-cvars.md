# DeFRaG cvars: the parity inventory

The menus and the game must have cvar parity with DeFRaG 1.91.31 (`hud-ui.md`): every cvar it registers exists in
gpl-defrag with the same name, default and archive flags, and the menus reach every user-facing one.

## Inventory (names only)

Taken 2026-12-17 from the strings of DeFRaG 1.91.31's `vm/cgame.qvm`, `vm/qagame.qvm` and `vm/ui.qvm`
(`zz-defrag_vm_191.pk3` in the player's `~/.q3a/defrag`; only names are recorded here, nothing of the modules is copied):
**255 `df_` names**, 217 in the cgame, 40 in the game, 212 in the ui; most are registered by both the cgame and the ui.
A few may be command or argument names rather than cvars: the dump below settles it. **gpl-defrag has 1 of them**
(`df_promode`).

To finish the table (name, default, flags), dump `cvarlist` from DeFRaG itself after `cvar_restart`, in the parity
harness (`physics-parity.md`), and from gpl-defrag; a test compares the two lists. DeFRaG's own `docs/` (`readme-[HUD]`,
`readme-[MenuSystem]`, `readme-[Meters]`, `readme-[DF-Configs]` and the rest) give the meaning of each one.
Proxymod's `mdd_*` cvars (`cgaz.md`) are added to the same table.

The stock Quake 3 cvars DeFRaG's modules also register (`cg_*`, `ui_*`, `g_*` and others) are part of parity too; the
dump lists them with their DeFRaG defaults.

By family (count; modules):

- `df_accel*` (9; cgame, ui): `df_accel_AdjustMaxSpeed`, `df_accel_Draw`, `df_accel_FontSize`, `df_accel_HistoryResetSpeed`, `df_accel_Mode`, `df_accel_OffsetX`, `df_accel_OffsetY`, `df_accel_Output`, `df_accel_Scale`
- `df_ar*` (5; cgame, ui): `df_ar_format`, `df_ar_speedcapture_format`, `df_ar_stopdelay`, `df_ar_targetfolder`, `df_ar_verbose`
- `df_autorecord*` (1; cgame, ui): `df_autorecord`
- `df_checkpoints*` (1; cgame, ui): `df_checkpoints`
- `df_chs*` (50; cgame, ui): `df_chs0_DisplayType`, `df_chs0_Draw`, `df_chs0_FontColor`, `df_chs0_FontShadow`, `df_chs0_FontSize`, `df_chs0_FontTransparency`, `df_chs0_LabelColor`, `df_chs0_OffsetX`, `df_chs0_OffsetY`, `df_chs1_ComboSeparator`, `df_chs1_DisplayType`, `df_chs1_Draw`, `df_chs1_EnableCombos`, `df_chs1_FontColor`, `df_chs1_FontShadow`, `df_chs1_FontSize`, `df_chs1_FontTransparency`, `df_chs1_Info1`, `df_chs1_Info2`, `df_chs1_Info3`, `df_chs1_Info4`, `df_chs1_Info5`, `df_chs1_Info6`, `df_chs1_Info7`, `df_chs1_Info8`, `df_chs1_LabelColor`, `df_chs1_LabelType`, `df_chs1_OffsetX`, `df_chs1_OffsetY`, `df_chs2_ComboSeparator`, `df_chs2_DisplayType`, `df_chs2_Draw`, `df_chs2_EnableCombos`, `df_chs2_FontColor`, `df_chs2_FontShadow`, `df_chs2_FontSize`, `df_chs2_FontTransparency`, `df_chs2_Info1`, `df_chs2_Info2`, `df_chs2_Info3`, `df_chs2_Info4`, `df_chs2_Info5`, `df_chs2_Info6`, `df_chs2_Info7`, `df_chs2_Info8`, `df_chs2_LabelColor`, `df_chs2_LabelType`, `df_chs2_OffsetX`, `df_chs2_OffsetY`, `df_chs_UsePredicted`
- `df_cl*` (2; cgame, qagame): `df_cl_alwaysDrawItems`, `df_cl_respawnMsec`
- `df_competition*` (1; cgame, qagame, ui): `df_competition`
- `df_country*` (1; cgame, ui): `df_country`
- `df_dbg*` (1; qagame): `df_dbg_1mstimer`
- `df_debug*` (2; cgame): `df_debug_OutputPassword`, `df_debug_Password`
- `df_demos*` (33; cgame, ui): `df_demos_CamOffsetAngleX`, `df_demos_CamOffsetAngleY`, `df_demos_CamOffsetAngleZ`, `df_demos_CamOffsetPositionX`, `df_demos_CamOffsetPositionY`, `df_demos_CamOffsetPositionZ`, `df_demos_CamOffsetRadiusF`, `df_demos_CamOffsetRadiusR`, `df_demos_CamOffsetRadiusU`, `df_demos_CamSeqMode`, `df_demos_CamSeqPosition`, `df_demos_CamSeqSpeed`, `df_demos_CameraMode`, `df_demos_CameraTransitionSpeed`, `df_demos_CurrentListVars`, `df_demos_CurrentPath`, `df_demos_HideLocalEntities`, `df_demos_HidePacketEntities`, `df_demos_ModSupport`, `df_demos_ReplayCameraMode`, `df_demos_ReplayDrawMask`, `df_demos_ReplayFilename`, `df_demos_ReplayMode`, `df_demos_ReplayTransitionSpeed`, `df_demos_ReplayVar_FOV`, `df_demos_Seek`, `df_demos_TargetPositionX`, `df_demos_TargetPositionY`, `df_demos_TargetPositionZ`, `df_demos_UICompatibility`, `df_demos_UnlockThirdPersonPitch`, `df_demos_exitAfterPlayback`, `df_demos_validation`
- `df_drawBesttime*` (1; cgame, ui): `df_drawBesttime`
- `df_drawCheckpointEvents*` (1; cgame, ui): `df_drawCheckpointEvents`
- `df_drawCheckpointStats*` (1; cgame, ui): `df_drawCheckpointStats`
- `df_drawJumpmeters*` (1; cgame, ui): `df_drawJumpmeters`
- `df_drawSpeed*` (1; cgame, ui): `df_drawSpeed`
- `df_gametype*` (1; cgame, qagame, ui): `df_gametype`
- `df_ghost*` (16; cgame, ui): `df_ghost1_PlayCameraMode`, `df_ghost1_PlayDrawMissiles`, `df_ghost1_PlayDrawPlayer`, `df_ghost1_PlayLoop`, `df_ghost1_PlayTimescale`, `df_ghost1_RecordFileFormat`, `df_ghost1_RecordInterval`, `df_ghost1_RecordView`, `df_ghost2_PlayCameraMode`, `df_ghost2_PlayDrawMissiles`, `df_ghost2_PlayDrawPlayer`, `df_ghost2_PlayLoop`, `df_ghost2_PlayTimescale`, `df_ghost2_RecordFileFormat`, `df_ghost2_RecordInterval`, `df_ghost2_RecordView`
- `df_ghosts*` (19; cgame, ui): `df_ghosts_AutoMode`, `df_ghosts_AutoModeMP`, `df_ghosts_CheckPVS`, `df_ghosts_Command`, `df_ghosts_DrawOutput`, `df_ghosts_FileExtension`, `df_ghosts_LiveAmmo`, `df_ghosts_MiniviewBorderSize`, `df_ghosts_MiniviewCameraMode`, `df_ghosts_MiniviewDraw`, `df_ghosts_MiniviewDrawGun`, `df_ghosts_MiniviewFOV`, `df_ghosts_MiniviewOffsetX`, `df_ghosts_MiniviewOffsetY`, `df_ghosts_MiniviewSize`, `df_ghosts_NoDrawRadius`, `df_ghosts_SelfMissilesOnly`, `df_ghosts_SpriteInfo`, `df_ghosts_SpriteSize`
- `df_hook*` (1; cgame, qagame, ui): `df_hook_Type`
- `df_hud*` (25; cgame, ui): `df_hud`, `df_hud_3DIcons`, `df_hud_cgaz`, `df_hud_cgaz_opacity`, `df_hud_cgaz_ypos`, `df_hud_color`, `df_hud_colorRGB`, `df_hud_colorwarning`, `df_hud_drawSpectFollow`, `df_hud_drawStatus`, `df_hud_fontcolor`, `df_hud_fontcolorRGB`, `df_hud_fontshadow`, `df_hud_forceteamcolors`, `df_hud_frameTransparency`, `df_hud_scoreboard_showSpectators`, `df_hud_scoreboard_size`, `df_hud_transparency`, `df_hud_videocapture_enable`, `df_hud_videocapture_fontcolor`, `df_hud_videocapture_fontjustify`, `df_hud_videocapture_fontshadow`, `df_hud_videocapture_fontsize`, `df_hud_videocapture_x`, `df_hud_videocapture_y`
- `df_keymaps*` (7; cgame, ui): `df_keymaps`, `df_keymaps_back`, `df_keymaps_forward`, `df_keymaps_movedown`, `df_keymaps_moveleft`, `df_keymaps_moveright`, `df_keymaps_moveup`
- `df_lg*` (3; cgame, qagame, ui): `df_lg_Damage`, `df_lg_Knockback`, `df_lg_Radius`
- `df_mode*` (3; cgame, qagame, ui): `df_mode`, `df_mode_fastcaps`, `df_mode_tricksmode`
- `df_mp*` (3; cgame, qagame, ui): `df_mp_InterferenceOff`, `df_mp_NoDrawRadius`, `df_mp_TrackPlayerNum`
- `df_name*` (1; cgame, qagame, ui): `df_name`
- `df_ndm*` (12; cgame, qagame, ui): `df_ndm_damage`, `df_ndm_itemsSpawn`, `df_ndm_nomover`, `df_ndm_nopad`, `df_ndm_noteleport`, `df_ndm_powerups`, `df_ndm_timer_aliases`, `df_ndm_timer_checkpoint`, `df_ndm_timer_start`, `df_ndm_timer_stop`, `df_ndm_weaponsPickup`, `df_ndm_weaponsSet`
- `df_noEndOfRunStats*` (1; cgame): `df_noEndOfRunStats`
- `df_noTargetPrint*` (1; cgame): `df_noTargetPrint`
- `df_ob*` (5; cgame, qagame, ui): `df_ob_AllSlopes`, `df_ob_Fast`, `df_ob_KillOBs`, `df_ob_OffsetStartPosZ`, `df_ob_OffsetStopPosZ`
- `df_options*` (1; cgame): `df_options`
- `df_player*` (2; cgame, ui): `df_player_SmokeTrails`, `df_player_Sprites`
- `df_promode*` (1; cgame, qagame, ui): `df_promode`
- `df_recfiles*` (2; cgame, ui): `df_recfiles_keepLatest`, `df_recfiles_session`
- `df_script*` (3; cgame, ui): `df_script_onJoinTeam`, `df_script_onMapLoad`, `df_script_onRespawn`
- `df_sound*` (2; cgame, ui): `df_sound_flagGrabbing`, `df_sound_leadChanges`
- `df_sv*` (2; qagame): `df_sv_script_idleCfg`, `df_sv_script_idleDelay`
- `df_tieOverwrites*` (1; cgame): `df_tieOverwrites`
- `df_transitions*` (1; cgame, ui): `df_transitions`
- `df_ui*` (12; ui): `df_ui_CursorColor`, `df_ui_CustomMenu`, `df_ui_DisplayCVarName`, `df_ui_ListbarColor`, `df_ui_PulseColor`, `df_ui_StatusColor`, `df_ui_TextColorBig`, `df_ui_TextColorDisabled`, `df_ui_TextColorHighlight`, `df_ui_TextColorLabel`, `df_ui_TextColorMedium`, `df_ui_TextColorValue`
- `df_unit*` (1; cgame, ui): `df_unit`
- `df_user*` (2; cgame, ui): `df_user_s_musicvolume`, `df_user_s_volume`
- `df_varHelpers*` (1; cgame, ui): `df_varHelpers_DrawOutput`
- `df_vote*` (15; qagame): `df_vote_allowVotes`, `df_vote_allow_clientkick`, `df_vote_allow_devmap`, `df_vote_allow_gametype`, `df_vote_allow_interference`, `df_vote_allow_kick`, `df_vote_allow_killobs`, `df_vote_allow_map`, `df_vote_allow_map_restart`, `df_vote_allow_mode`, `df_vote_allow_nextmap`, `df_vote_allow_promode`, `df_vote_maxVotes`, `df_vote_passVoteOnRatio`, `df_vote_voteDelay`
