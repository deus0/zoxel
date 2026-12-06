// Types
zox_tag(Node);
zox_tag(NodeRun);
zoxc_byte(NodeBegin);       // pending entry; node_begin_system emits Begin after the previous one clears
zoxc_byte(NodeEnd);         // a node's delayed work finished; next_node_system clears and consumes it
zoxc_byte(NodeExit);        // the graph finished; exit_node_system waits for core Exit before deleting
zox_tag(Nodeleaf);
zox_tag(Nodetree);
// TODO: Replace this with tags in the modules theyre used
zoxc_byte(NodeType);
// Conditional Nodes
zox_tag(NodeTrue);
zox_tag(NodeFalse);
// Links
zox_tag(NodeLink);          // links nodes to their next nodes (branches have many), and a runner to its first
zox_tag(CurrentNodeLink);   // Current node runner is at
zox_tag(NextNodeLink);      // Next node runner will move to

void zox_components_nodes(ecs* world) {
    zoxd_tag(Node);
    zoxd_tag(NodeRun);
    zoxd_byte(NodeBegin);
    zoxd_byte(NodeEnd);
    zoxd_byte(NodeExit);
    zoxd_tag(Nodeleaf);
    zoxd_tag(Nodetree);
    // Proprties
    zoxd_tag_event(NodeTrue);
    zoxd_tag_event(NodeFalse);
    zoxd_byte(NodeType);
    // Links
    // many: a branch (has quest) links its NodeTrue and NodeFalse nodes, exclusive kept only the last
    zoxd_nf_links(NodeLink);
    zoxd_nf_link(CurrentNodeLink);
    zoxd_nf_link(NextNodeLink);
}
