# Naming

Names move from the operation to the thing it acts on, then to the specific variant. Module groups name their
responsibility before their owning module.

## Individual entities

Use `spawn_` for functions that spawn entity instances, even when an ordered system fills some of their data later.

```c
spawn_material_basic3();
spawn_material_colored3_lit();
spawn_shader_cloud();
spawn_shader_skybox();
spawn_prefab_material();
spawn_prefab_mesh3();
```

The order is **action → type → distinctive name → variant**. Keep the action first:

```c
spawn_material_basic3();       // correct
material_spawn_basic3();       // wrong: type first
request_material_basic3();     // wrong: it still spawns an entity
create_material_basic3();      // wrong: create_ is for plain non-entity data
```

`spawn_prefab_` is the entity type in this ordering, so it comes before the prefab's distinctive name.

## Module groups

Use `zox_ + responsibility + module`:

```c
zox_prefabs_rendering2();
zox_components_rendering3();
zox_systems_lines3();
zox_shaders_rendering2();
zox_shaders_rendering3();
zox_shaders_lines2();
zox_shaders_lines3();
zox_shaders_particles3();
zox_shaders_sky();
zox_shaders_weather();
```

A `zox_shaders_` function spawns the module's shaders and the materials that use them. For one shader or material, use
`spawn_shader_<name>()` or `spawn_material_<name>()` instead.

```c
zox_shaders_lines3();          // correct: the owning module is lines3
zox_shaders_lines3D();         // wrong: old D suffix
zox_spawns_sky();              // wrong: name the responsibility, not a generic spawn action
spawn_shaders_basics3D();      // wrong for a module group: use zox_shaders_rendering3()
```

Dimension suffixes follow the module name: `2` or `3`, without an added `D`.

## Systems and observers

Name the subject first and the callback role last:

```c
shader_requests_system();
material_basic3_ready_event();
gpu_restore_rendering3_event();
```

The suffix does not schedule the callback. Its Flecs system phase or observer query does.

## Other names

- Components and tags use PascalCase: `Material`, `Shader`, `Mesh`, `RenderParallel`.
- Functions and modules use lowercase snake_case: `import_rendering()`, `rendering3`.
- Aggregation files are named `_.c`.
- Use `create_` for plain data constructors, not entity instances.

The short rules live in [coding_standards.md](../coding_standards.md#naming).
