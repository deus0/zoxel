// what --trees draws and how far it is (dbg/view.c)
#define trees_view_most 6           // trees side by side

typedef struct {
    char out[128];                  // where its pictures go
    int seeds[trees_view_most];
    int count;
    int seed;                       // its realm's
    entity realm;
    byte stage;
    byte page;                      // side by side, the first from the front, from a corner, swaying
    byte frame;                     // of its sway
    int frames;                     // in its stage
    entity models[trees_view_most];
    entity body;                    // the one swaying
} trees_view;

zox_tag(TreeGraph);                 // the graph every tree grows by
zox_tag(ViewTrees);                 // drawing its pictures (--trees), until the last
zox_tag(TreesViewPage);             // drawn for one picture, gone after it
zoxc(TreesView, trees_view);

static void zox_components_zoxel_trees(ecs* world) {
    zoxd_tag(TreeGraph);
    zoxd_tag(ViewTrees);
    zoxd_tag(TreesViewPage);
    zoxd(TreesView);
}
