zox_tag(HierarchySlot);
zox_tag(HierarchyReveal);    // a hierarchy list keeps its selected row in view, until scrolled (editor_select)
zox_tag(EditorElement);
zox_tag(EditorMenubarDirty);
zox_tag(EditorThemeDirty);   // the editor's look on a window or the menubar, once (fun/theme.c)
zox_tag(EditorWindowMenu);
zox_tag(InspectorUI);
zox_tag(NodegraphUI);       // the nodegraph window (ins/nodegraph/)
zox_tag(NodegraphView);     // its pan view: a right click there its menu (eve/_.c)
zox_tag(NodegraphSourceLink);   // the pin or variable it's wiring from, until an input is clicked
zox_tag(NodegraphMoveLink);     // the node awaiting a placement click
zox_tag(NodegraphSocketLink);   // a socket -> its pin, variable or node
zox_tag(NodegraphExecOutput);   // a socket an execution wire leaves from
zox_tag(NodegraphPreviewLink);  // what the preview runs on, its steps under it
zox_tag(NodegraphPreviewGraphLink); // the copy of the graph it runs
zoxc_byte(NodegraphPreviewPending); // a run waiting to start (ins/nodegraph/preview.c)
zox_tag(NodegraphSelectedLink); // the node clicked last: its step drawn bigger
zoxc_lint(NodegraphPreviewSeed);    // its preview's seed (the menu's "next seed")
zox_tag(NodegraphStepsHidden);  // its steps' icons folded away (the menu's "hide steps")
zox_tag(NodegraphValueField);   // a variable's value typed in, set on Enter (its Target the variable)
zox_tag(NodegraphPropertyLink); // a field -> its component, a properties header -> its node
zox_tag(NodegraphCollapsedLink);    // a window -> the nodes with their properties folded
zox_tag(NodegraphStepIcon);     // a step drawn on its card
zox_tag(NodegraphPlay);         // a sound node's wave, clicked it plays (ins/nodegraph/wave.c)
zox_tag(NodegraphPlaySymbol);   // the play or pause over it
zox_tag(NodegraphSoundLink);    // a window -> the sound it plays; that sound, a wave -> its node
zox_tag(NodegraphCard);         // a node's panel
zox_tag(NodegraphCapture);      // a window drawn once for a picture: no preview of its own
zoxc_byte(NodegraphMenuKind);     // a menu item: 0 a variable, else a registered node kind (add_graph_node_kind) + 1, or an action
zoxc_byte(NodegraphRedraw);     // a redraw pending or its panels being placed (written in place): requests in one frame draw it once
// the music editor, a tab showing its Target's notes (ins/music.c)
#define music_editor_instruments 12
typedef struct {
    entity first;       // its first note and how many: others are another song
    int count;
    int low, high;      // the notes its rows are from and to
    float seconds;      // a bar's
    byte instruments[music_editor_instruments];     // what plays it, 0 past the last
    int2 size, scroll;  // its roll drawn at
    float zoom;
    byte playing;       // its button's symbol
} music_editor_view;
zoxc(MusicEditorView, music_editor_view);
zox_tag(MusicEditor);
zox_tag(MusicRoll);             // its notes' pan view
zox_tag(MusicRollKeys);         // the keyboard left of it
zox_tag(MusicRollLine);         // the playhead
zox_tag(MusicRollNote);         // a note's bar, only the ones in view
zox_tag(MusicRollNoteLink);     // it -> the note
zox_tag(MusicRollLit);          // it sounds
zox_tag(MusicPlayButton);
zox_tag(MusicTimeLabel);
zox_tag(MusicTitles);           // its song and instruments, in the header
zox_tag(InspectorLabel);
zox_tag(InspectorDirty);
zox_tag(HierarchyUI);
zox_tag(HierarchyPrefabs);    // a hierarchy list showing prefabs too (its header's p toggle)
zox_tag(FileWindowUI);
zox_tag(MaxSystemTimeLabel);
zox_tag(FPSDisplay);
zox_tag(SettingFPSDisplay);     // the "FPS" setting (Video): the fps display top right, in every build
zox_tag(GameDebugLabel);
zox_tag(Profiler);
zoxc_double(FPSDisplayTicker);
zoxc(DebugLabelData, DebugLabelEvent);

void zox_components_editor(ecs* world) {
    zoxd_tag(EditorElement);
    zoxd_nf_tag(EditorMenubarDirty);
    zoxd_nf_tag(EditorThemeDirty);
    zoxd_tag(EditorWindowMenu);
    zoxd_tag(InspectorLabel);
    zoxd_tag(InspectorUI);
    zoxd_tag(NodegraphUI);
    zoxd_tag(NodegraphView);
    zoxd_nf_link(NodegraphSourceLink);
    zoxd_nf_link(NodegraphMoveLink);
    zoxd_nf_link(NodegraphSocketLink);
    zoxd_tag(NodegraphExecOutput);
    zoxd_nf_link(NodegraphPreviewLink);
    zoxd_nf_link(NodegraphPreviewGraphLink);
    zoxd_byte(NodegraphPreviewPending);
    zoxd_nf_link(NodegraphSelectedLink);
    zoxd_lint(NodegraphPreviewSeed);
    zoxd_tag(NodegraphStepsHidden);
    zoxd_tag(NodegraphValueField);
    zoxd_nf_link(NodegraphPropertyLink);
    zoxd_nf_links(NodegraphCollapsedLink);
    zoxd_tag(NodegraphStepIcon);
    zoxd_tag(NodegraphPlay);
    zoxd_tag(NodegraphPlaySymbol);
    zoxd_nf_link(NodegraphSoundLink);
    zoxd_tag(NodegraphCard);
    zoxd_tag(NodegraphCapture);
    zoxd_byte(NodegraphMenuKind);
    zoxd_byte(NodegraphRedraw);
    zoxd(MusicEditorView);
    zoxd_tag(MusicEditor);
    zoxd_tag(MusicRoll);
    zoxd_tag(MusicRollKeys);
    zoxd_tag(MusicRollLine);
    zoxd_tag(MusicRollNote);
    zoxd_nf_link_owned(MusicRollNoteLink);
    zoxd_nf_tag(MusicRollLit);
    zoxd_tag(MusicPlayButton);
    zoxd_tag(MusicTimeLabel);
    zoxd_tag(MusicTitles);
    zoxd_tag(HierarchyUI);
    zoxd_tag(HierarchyPrefabs);
    zoxd_tag(HierarchySlot);
    zoxd_tag(HierarchyReveal);
    zoxd_tag(FileWindowUI);
    zoxd_nf_tag(InspectorDirty);
    zoxd_tag(MaxSystemTimeLabel);
    zoxd_tag(FPSDisplay);
    zoxd_tag(SettingFPSDisplay);
    zoxd_tag(GameDebugLabel);
    zoxd_tag(Profiler);
    zoxd_double(FPSDisplayTicker);
    zoxd(DebugLabelData);
}
