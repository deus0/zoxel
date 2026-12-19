#pragma once

#define zox_new() \
    ecs_new(world)

#define zox_has_id(e, id) \
    ecs_has_id(world, e, id)

#define zox_set_id_bytes(e, id, size, data) \
    ecs_set_id(world, e, id, size, data)

#define zox_set_id(e, id, T, data) \
    zox_set_id_bytes(e, id, sizeof(T), &data)

// a component's size in bytes, 0 for a tag or a non component
#define zox_id_size(id) \
    (ecs_get_type_info(world, id) ? (uint) ecs_get_type_info(world, id)->size : 0)

#define zox_get_id(e, id) \
    ecs_get_id(world, e, id)

#define zox_has_id_flag(id, flag) \
    ECS_HAS_ID_FLAG(id, flag)

#define zox_add(e, T) \
    ecs_add(world, e, T)

#define zox_remove(e, T) \
    ecs_remove(world, e, T)

#define zox_remove_id(e, id) \
    ecs_remove_id(world, e, id)

#define zox_has(e, T) \
    ecs_has(world, e, T)

#define zox_alive(e) \
    (e && ecs_is_alive(world, e))

// NOTE: Checks whether id is inside a ecs world
#define zox_valid(e) \
    (e && ecs_is_valid(world, e))

#define zox_getn(e)\
    (zox_valid(e) ? ecs_get_name(world, e) : "Invalid")
