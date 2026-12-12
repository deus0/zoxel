zox_tag(Dungeon);
zox_tag(DungeonCore);
zox_tag(BlockDungeonCore);
zox_tag(BlockDungeonBricks);
zoxc_entity(DungeonWallType);
// a dungeon's layout (dat/_.c), its children: boxes of open space, BlockPosition (lowest corner) and BlockSize
zox_tag(DungeonRoom);
zox_tag(DungeonEntrance);   // the room its tree of corridors grew from, the shaft's
zox_tag(DungeonCorridor);   // a straight corridor, linked to the rooms it joins (RoomLinks)
zox_tag(DungeonShaft);      // a corridor up from the entrance to the ground, linked to the entrance alone
zox_tag(RoomLinks);         // a corridor's rooms
zoxc_byte(DungeonMonsters); // a room where monsters spawn: how many (npcs spawn them as its chunks come near)
zox_tag(DungeonTreasure);   // a room with a chest
zoxc_byte(DungeonWall);     // a dungeon's walls' thickness (its layout's), its boxes' in chunks
zoxc_byte(DungeonChest);    // a chest (a child of its dungeon, at its BlockPosition): its direction, block data's

void zox_components_dungeons(ecs* world) {
    zoxd_tag(Dungeon);
    zoxd_tag(DungeonCore);
    zoxd_tag(BlockDungeonCore);
    zoxd_tag(BlockDungeonBricks);
    zoxd_entity(DungeonWallType);
    zoxd_tag(DungeonRoom);
    zoxd_tag(DungeonEntrance);
    zoxd_tag(DungeonCorridor);
    zoxd_tag(DungeonShaft);
    zoxd_nf_links(RoomLinks);
    zoxd_byte(DungeonMonsters);
    zoxd_tag(DungeonTreasure);
    zoxd_byte(DungeonWall);
    zoxd_byte(DungeonChest);
}
