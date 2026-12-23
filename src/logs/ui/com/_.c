zox_tag(GameLogLine);       // a line on screen, bottom left, fading out (ins/line.c)
zox_tag(MenuGameLog);       // the log's window
zox_tag(GameLogList);       // its list, a slot a line (eve/list.c)
zox_tag(GameLogLink);       // the list -> the log it shows
zox_tag(GameLogFilter);     // the list -> the kind (its tag) it shows, all without

void zox_components_logs_ui(ecs* world) {
    zoxd_nf_tag(GameLogLine);
    zoxd_nf_tag(MenuGameLog);
    zoxd_tag(GameLogList);
    zoxd_nf_link(GameLogLink);
    zoxd_nf_link(GameLogFilter);
}
