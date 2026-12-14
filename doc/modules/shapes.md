# Shapes

Shape entities describe volumes independently of the model that will use them. They live in `src/shapes/shapes3`; model
operations that consume them live in `src/models`. 2D shapes, for textures, are `src/shapes/shapes2` (below). For the practical node guide and editor direction, see
[howto/nodes.md](../howto/nodes.md).

## Entity model

- A leaf box is an entity with `Shape3`, `Shape3Position`, and `Shape3Size`. Position is its minimum corner; size is its
  extent, not its centre or radius.
- A `Shape3Union` entity combines its child shapes. `shape3_union_add` uses a non-fragmenting parent link, so adding
  differently targeted children does not create a table per parent.
- A scale node is also a separate output entity. Its `Shape3Scale` is the per-axis factor and `Shape3InputLink` points
  to its input. Nothing is copied onto the input or mutated in place.
- A model fill or hollow node references its outer shape by its "shape" input, a hollow its inner by its "cutout"
  input (node pins, [models.md](models.md) "Node architecture"): the input's `ValueLink`, or a graph variable or a
  create shape node's output it's wired to.

```text
outer union ── owns ── box A, box B, ...
    │                    │
    │                    └──── leaf position + size
    │
    ├─ input to Fill Shape model node
    └─ input to Scale node ── output entity ── "cutout" input to Hollow model node
         (Shape3InputLink)

Fill Shape and Hollow both reference the outer union by their "shape" input. Hollow writes that outer volume to MaskOctree
and removes only the scaled output from VoxelNode.
```

## Construction and evaluation

Use `spawn_shape3_box`, `spawn_shape3_union`, `shape3_union_add`, and `spawn_shape3_scale`.
`spawn_shape3_inset(input, thickness)` builds a centred scale node from the input's combined bounds, reducing each axis
by twice the requested thickness where there is room.

`shape3_bounds` computes a union's bounds. `shape3_visit_boxes` evaluates a shape and calls its visitor once per output
box. It handles unions and scale outputs recursively; model filling supplies the visitor that transforms the result to
the model's depth and writes its octree.

Scaling is centred on the input's combined bounds, not performed independently around each member. Positions and ends
are rounded to the byte-voxel grid. An output with zero extent on any axis emits no box.

## Ownership

Parent links own shapes; input links do not. A union owns its member shapes. `spawn_node_model_fill_shape` takes
ownership of its outer shape. `spawn_node_model_hollow_shape` takes ownership of its cutout, while sharing the outer
shape by link. Deleting the model blueprint therefore deletes both outputs without double deletion.

## Current boundaries

- Unions currently visit box leaves; ellipsoid, cylinder, rotation, intersection, and subtraction shape nodes are not
  implemented.
- Shape output currently feeds model Fill Shape and Hollow. Paint, sprinkle, and older operations still use their own
  position/size directly.
- Scaling is axis-aligned and quantised to bytes. Nested transforms compose, but there is no general matrix transform.
- The old single-box hollow path remains for unconverted shorts and shoes. It fills `MaskOctree` and cuts its interior
  immediately using `NodeThickness`.
- There is no serialized shape asset or visual graph editor yet. Graph construction is C data and entity construction.

## Tests

`bash bsh/tst.sh all --module shapes` builds Shapes without Models and runs `shape_scale`: union bounds, centred inset
outputs, and deletion of a blueprint's shape outputs. `model_nodes` covers model operations; `clothes` exercises the
shirt's linked outer/inner shapes, visible body, mask, and bone assignment in the real generation flow.

## Shapes2

The same architecture in 2D, for texture graphs' fill shape2 nodes ([texture_nodes.md](../plans/texture_nodes.md)):
- A leaf: `Shape2`, `Shape2Position` (its lower corner), `Shape2Size`, as fractions of what it's drawn on (one graph
  draws every texture size). `Shape2Circle` (its `Shape2Radius` of the texture's height, about its box's centre) and
  `Shape2Triangle` (its point at its top centre) draw a box leaf as those.
- `Shape2Union` combines its children (`shape2_union_add`, non-fragmenting parents, it owns them); `spawn_shape2_scale`
  is an output entity scaling its input (`Shape2InputLink`, not owned) about its bounds' centre.
- `shape2_depth(world, shape, size, corner, depth)` draws it: each pixel's depth in from its edge (0 its edge, negative
  outside), a union its children's deepest, its boxes' corners cut by corner pixels (a frame's, per texture: a pin on
  its node, as a texture's size and corner aren't the graph's). Nodes use depth for insets, rings and bevels.
- Tested by `shape2_depth` (`bash bsh/tst.sh all --module shapes`).
