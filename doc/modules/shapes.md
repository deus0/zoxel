# Shapes

Shapes owns reusable geometry. Models and Textures consume it through node pins. The Shapes module
builds independently of both consumers. Game content belongs to the [realm shape library](../../gam/zoxel/characters/sys/shapes.c).

## Ownership

A parent owns a shape's lifetime. Input links, union references and node pin links borrow shapes.
Deleting a consumer releases its references. Deleting the owner removes the shape and clears its
incoming links.

- Use `shape2_union_add` or `shape3_union_add` when the union owns a newly created member.
- Use `shape2_union_reference` or `shape3_union_reference` for a member that already has an owner.
  A union can combine both kinds of member.
- Fill and hollow constructors link their input shapes. Parent a private shape or cutout to the
  graph or node that should dispose of it. Inline model nodes can still carry a box directly.
- Scaling, translation and subtraction create new output shapes. Their inputs keep their owners.
  Traversal skips cycles and missing links.

## Shape3 geometry

`spawn_shape3_volume` takes an axis-aligned lower corner, extent and primitive kind. Its floating-point
coordinates support fractions, including geometry authored in a unit box. `spawn_shape3_primitive`
takes byte-grid coordinates for existing authoring code. Boxes, spheres, ellipsoids, cylinders and
cones are available. Cylinders and cones run along Y, with the cone narrowing toward positive Y.

Use `spawn_shape3_union` to combine volumes, `spawn_shape3_scale` to scale about the input's bounds
centre, `spawn_shape3_translation` to move a shape, and `spawn_shape3_subtraction` to cut one volume
from another. `spawn_shape3_inset` provides the existing centred, integer-thickness inset.

`shape3_bounds_f` gives continuous bounds and `shape3_bounds` rounds them out for legacy callers.
Subtraction retains the minuend's conservative bounds. `shape3_contains` tests a point in authoring
coordinates. `shape3_visit_occupied` applies a caller-supplied scale and offset and visits occupied voxel
centres within the destination grid. The same unit-space volume can therefore be sampled at different
depths. `shape3_visit_boxes` retains the old rounded-leaf convention for existing box graphs.

Model graph pins and dynamic create-shape outputs use the same stack data as before. `spawn_node_model_fit`
links a shared primitive from a node with a private fit. The pin still points to the fit, so the
editor can save a self-contained positioned node. The saved node retains its embedded fit when the
external library is absent. The linked definition's kind picks the fill: a box fills from the node's corner, an
ellipsoid, cylinder or cone fills round the node's centre, centre ± size / 2 on each axis (`voctree_fill_round`,
src/models/fun/ellipsoid.c). The round kinds share the ellipsoid's half-voxel radii, so one fit has the same bounds
whichever of them it is: a cylinder is the ellipsoid's middle layer at every height, a cone narrows from it at its base
to one voxel at its top. Their geometry is `shape3_primitive_contains`, the definitions' own.
Each run applies its own model-size and depth adjustments.

## Shape2 geometry

Shape2 coordinates are fractions of the destination texture. Boxes, circles and triangles have
leaf entities. Unions combine owned and referenced members. A scale output borrows its input and
scales about the input's combined centre. `shape2_depth` evaluates distance from the edge in pixels,
including the run's corner setting for boxes. The icon blueprint's outline and inset fill borrow
the same graph-owned circle.

## Realm library

Zoxel creates the named definitions during the realm's models stage, ahead of the items and
equipment stages. The realm owns both the library entities and its generated blueprints. Consumers
resolve definitions with `child_named` and link their pins to them.

| Family | Definitions |
|---|---|
| Shape2 | Rectangle, disc, triangle |
| Shape3 primitives | Box, sphere, ellipsoid, cylinder, cone |
| Composites | Pedestal built from a slab and post |
| Anatomy | Head with cranium, jaw and neck. Chest with belly, ribs, yoke and waist. Reusable limb. |
| Equipment | Shoe shell and sole |

The head, chest, limb and shoe blueprints borrow these definitions and supply their own fits and
materials. The shirt's custom shell and inset stay local to its blueprint.

## Validation

Run `bash bsh/tst.sh all --module shapes` for isolated geometry and ownership tests. The game
tests `realm_shapes` (a bare realm), `realm_models` (generation order) and `chicken_head_views` exercise the linked head
blueprint. `model_shape_node`, `clothes`, and `texture_nodes` cover dynamic shape outputs, equipment
masks, and texture graph consumers.
