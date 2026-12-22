// the widgets only 3D uis have, on canvas3's frames: spawned with the 3D twins (windows), after its import
entity prefab_button3;
entity prefab_label3D;
entity prefab_popup3D;

void spawn_prefabs_widgets3(ecs* world) {
    prefab_button3 = spawn_prefab_button3(world, prefab_frame3);
    prefab_popup3D = spawn_prefab_popup3(world, prefab_element3);
    prefab_label3D = spawn_prefab_label3D(world, prefab_frame3);
}
