zox_tag(MenuMain);
zox_tag(MenuOptions);
zox_tag(MenuPaused);
zox_tag(MenuPlayTouch);
zox_tag(MenuStart);
zox_tag(MenuLoad);
zox_tag(MenuTerminal);
zox_tag(TerminalLog);
zoxc_byte(TerminalMouseLock);
zox_tag(TerminalJustClosed);
zoxc_fixed_string(TerminalHistory, 4096);
zoxc_int(TerminalScroll);
zox_tag(MenuRealm);
zox_tag(MenuNewRealm);
zox_tag(Crosshair);
zox_tag(RespawnUI);
zox_tag(LoadUI);
zox_tag(LoadUIChunks);   // the load ui's second text, near chunks loaded: Chunks [loaded/near] (load_ui_chunks_system)
zox_tag(MenuMirror);
zox_tag(PlayerJoinUI);   // the main menu's local coop players (player_join_system)
zox_tag(DisconnectUI);   // a player's gamepad unplugged, on its screen (huds/eve/disconnect.c)
zox_tag(Toast);          // a short message at the top, gone after toast_seconds (spawn_toast)
zox_tag(GameLogLine);    // a line of the game log, bottom left, fading out (game_log)
zoxc_byte(HitType);
// Taskbar
#include "taskbar.c"
zox_tag(Taskbar);
zoxc_entity(TaskbarWindowID);

void zox_components_game_ui(ecs *world) {
    zoxd_nf_tag(MenuMain);
    zoxd_nf_tag(MenuOptions);
    zoxd_nf_tag(MenuPaused);
    zoxd_nf_tag(MenuPlayTouch);
    zoxd_nf_link(MenuStart);
    zoxd_nf_tag(MenuLoad);
    zoxd_nf_tag(MenuTerminal);
    zoxd_nf_tag(TerminalLog);
    zoxd_byte(TerminalMouseLock);
    zoxd_nf_tag(TerminalJustClosed);
    zoxd_fixed_string(TerminalHistory);
    zoxd_int(TerminalScroll);
    zoxd_nf_tag(MenuRealm);
    zoxd_nf_tag(MenuNewRealm);
    zoxd_nf_tag(Crosshair);
    zoxd_nf_tag(RespawnUI);
    zoxd_nf_tag(PlayerJoinUI);
    zoxd_nf_tag(DisconnectUI);
    zoxd_nf_tag(Toast);
    zoxd_nf_tag(GameLogLine);
    zoxd_nf_tag(LoadUI);
    zoxd_nf_tag(LoadUIChunks);
    zoxd_nf_tag(MenuMirror);
    // Others
    zoxd_byte(HitType);
    // taskbar
    zoxd(TaskbarData);
    zoxd(SpawnWindowEvent);
    zoxd_nf_tag(Taskbar);
    zoxd_entity(TaskbarWindowID);
}
