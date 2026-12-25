# Body and Equipment

How a character's body is built from parts, and how gear (hats, shirts, shorts, shoes) is worn on it.

- Parts: [src/parts](../../src/parts), including `parts/equipment` as code within the same ECS module
- Attachment definitions and dynamic slot ownership: [parts.md](../modules/parts.md)
- Slots: [src/slots](../../src/slots)
- The realm's parts and gear: [gam/zoxel/characters/sys/body_parts.c](../../gam/zoxel/characters/sys/body_parts.c) and
  [gam/zoxel/characters/sys/equipment.c](../../gam/zoxel/characters/sys/equipment.c)

## The idea

A body is a tree of **slots**. Each slot holds an **item** (a part or gear) through `DataLink`.

Every item has a vox model. The body merges all of their voxels into one vox, then gives that vox a bone per part.
To change how a character looks, change what is in its slots and set `BodyDirty`.

```text
character
└─ chest slot (Body, anchor core) ── DataLink → chest item
   ├─ shirt slot (EquipSlot, ShirtSlot, anchor over) → shirt item
   ├─ armour slot (EquipSlot, ArmourSlot, anchor over, after the shirt so drawn over it) → a cuirass
   ├─ head slot (anchor top) → head
   │  └─ hat slot (EquipSlot, HatSlot, anchor top) → hat item
   ├─ hips slot (anchor bottom) → hips
   │  ├─ shorts slot (EquipSlot, ShortsSlot, anchor over, PartOffset down zox_shorts_leg) → shorts item
   │  └─ thighs → calves → feet
   │              │        └─ shoe slot (EquipSlot, ShoeSlot, anchor over), one a foot → shoes or sabatons
   │              └─ leg guard slot (EquipSlot, LegGuardSlot, anchor over), one a calf → a greave
   └─ shoulder slots (anchor left / right) → shoulders
      ├─ shoulder guard slot (EquipSlot, ShoulderGuardSlot, anchor over), one a shoulder → a pauldron
      └─ biceps → forearms → hands
                             └─ gloves slot (EquipSlot, GloveSlot, anchor over), one a hand → a gauntlet
```

## Entities

| Entity | What it is | Made in |
|---|---|---|
| Realm part item | A body part kind (Chest, Head...), `BodyPart`, `SlotType`, attachment data, child slot definitions, a model and icon | `bodys_realm_spawn_system`, from blueprints |
| Realm gear item | A gear kind, `EquipItem`, a `Hat`, `Shirt`, `Shorts` or `Shoes` tag | `equips_realm_spawn_system` (hats from vox files, clothes from blueprints) |
| User item | One character's copy of a realm item (an instance of it) | `spawn_user_item` |
| Slot | Where an item attaches. Item-owned `PartSlot` children supply its type, anchor and offset; the runtime slot owns `PartPosition` and `PartSize` once built | `spawn_part_slot`, from a part item's definitions |
| Body vox | The character's merged voxels (`VoxLink`), `CombineList` of the parts' voxes | the character |
| Bones | One a part slot, sized and placed from the slot | `character_bone_spawn_system` |

## Making the realm's parts

- The **chest** (`spawn_blueprint_chest`) is three ellipsoid blobs, a v like a person's: a narrow belly, wider ribs,
  and a full width yoke where the shoulders join (`get_chest_blobs`, shared with the shirt). It's flatter front to back
  than across (`player_chest_scale`). The shoulders sit level with its top (`body_shoulder_offset_y`) and dig into its
  sides (`body_shoulder_dig`, scaled with Block Res so a finer body keeps its shape).
- **Blueprints** are node graphs: a colours node, fill nodes (ellipsoids around a centre), box nodes (a box from a
  corner, voxel 0 cuts air), paint nodes
  (a corner box, they recolour voxels already there), and an end node.
  - They are made at the fixed nodegraph depth (`nodegraph_max_depth`, 32 voxels), and shifted to the model's depth.
  - See `src/parts/ins/chest.c` and `head.c`.
- `spawn_realm_blueprint_item`: a model group, its generated model, an icon texture and the realm item.
  - Body parts tag it `BodyPart` (`spawn_realm_body_part`).
  - Gear made from a blueprint tags it `EquipItem` (`spawn_realm_item_equip_blueprint`).
- A model's size is the bounds of its voxels (`ChunkSize`, set when its node graph ends).

## Plate armour

`spawn_blueprint_plate` (`src/parts/ins/plate.c`) is one shape for every piece: a hollow metal box of a size, its
edges bevelled, trim rims at its bottom or top and a ridge down its front. The game fits it to each part
(`spawn_realm_plate_set`, `gam/zoxel/characters/sys/equipment.c`): the part's blueprint scale (`player_head_scale`..) and a
margin, the metal's colour an ore's `Color` (the realm's commonest, its basest coin's), its trim darker. A helm is a
hat (`zox_slot_hat`), sabatons shoes (`zox_slot_shoes`), the others take the new slots. Nobody wears it yet.

## Building a character's body

Each step sets the next by the character's `BodyDirty` and `GenerateCharacter`.

1. `character_body_spawn_system` (`src/parts/sys/character.c`), when the character generates:
   - It finds the realm's part items by `SlotType` and links the chest to the chest slot.
   - It instantiates the item-owned slot definitions and links a user item in each. Attaching or removing a part later
     creates or removes its supplied child-slot subtree.
   - The definitions include empty gear slots: the shirt and armour over the chest, shorts over the hips, a shoe over
     each foot, a leg guard over each calf, a shoulder guard over each shoulder, gloves over each hand, the hat on the
     head. Other anatomies can supply different slots, such as hips with a tail.
   - Gear slots are the game's data (`zoxel_gear_slot`, `gam/zoxel/characters/sys/body_parts.c`): a definition with
     `EquipSlot`, its kind's tag and its `SlotType`. `part_slot_spawn_gear` spawns a part's gear definitions on the
     slot it's attached to, for its side, so a new gear slot needs no engine code.
2. Equipment systems run when generation ends:
   - `character_player_equips_system` (`src/parts/equipment/sys/character.c`) puts the realm's first `Hat`, `Shirt`, `Shorts`
     and `Shoes` in every player slot with the matching tag (a shoe in each `ShoeSlot`).
   - `character_npc_equips_system` (`gam/zoxel/characters/sys/equipment.c`) gives each town villager a shirt and shorts variant
     selected from its own `Seed`, independently of spawn order and the global random stream.
   - Both set `BodyDirty` again. Other npc kinds keep their gear slots empty.
3. `body_combine_system` (`src/parts/sys/combine.c`): `build_body_parts` walks the slots from the chest, depth first.
   - It places each part from its parent slot by its anchor.
   - A part below 0 shifts everything placed before it, and the body's size grows to fit.
   - It fills the body vox's `CombineList`, then `combine_vox_system` merges them.
   - **Later parts overwrite earlier ones**, so a slot's children are drawn over it, and clothes (anchor over) last.
4. `character_bone_spawn_system` (`src/parts/sys/bones.c`): a bone a part slot.
   - Each bone gets the slot's position and size, and is tagged by the part's tags (`Head`, `Shoulder`, `Hand`...).
   - Every mesh face takes its voxel's bone: the merge writes each voxel's part into `BoneNode`, and each part maps to
     its bone (`CombineBones`); vertices at a joint blend with the joined bone (`generate_weights`,
     [skeletons.md](skeletons.md)).
   - Gear gets a bone too, as any slot holding an item does: a hat's bone is a child of the head's, so it moves
     with it. Clothes (anchor over) get none: their voxels take the bone of the part under them.

## Anchors

`SlotAnchor`, in `src/parts/_.c`. Every anchor adds `PartOffset` to where it would be.

| Anchor | Where a part goes |
|---|---|
| core | The body's root (the chest) |
| top | On top of the parent, centred |
| bottom | Under the parent, centred |
| left, right | Beside the parent, centred |
| forward, back | In front of or behind the parent, centred |
| over | **Covers the parent** (clothes): centred on x and z, from its bottom up. Bigger than its parent, it sticks out. No bone of its own: it moves with its parent. |

## Gear

- **Gear slots** are attach slots tagged `EquipSlot`, plus what they hold (`HatSlot`, `ShirtSlot`, `ShortsSlot`,
  `ShoeSlot`).
- The equipment menu (`spawn_player_menu_equipment`) lists every `EquipSlot` on the body.
  - Dropping an item there only checks it is an `EquipItem`.
  - A change sets `BodyDirty`, and the body rebuilds.
- **Hats** are vox files (`hatty`, `cavalier_hat`, `top_hat`), cloned into the realm (`spawn_realm_model_item_filename`).
- **Clothes** are the cubey gear, made from blueprints of box nodes (`src/parts/ins/clothes.c`), realm items in
  `gam/zoxel/characters/sys/equipment.c`:
  - Each box covers a part's bounds, `margin` more each side. For now one model fits every character (later, one a
    character from the blueprint, fitted to its chest). Body parts are ellipsoids, so a box their size already
    hides them: the shirt, shorts and shoes use margin 0 (1 in all for shoes, so they centre on the foot).
  - Sizes are in blueprint voxels, a body voxel each at Block Res 4 (a finer Block Res doubles the body, and the gear's
    model with it). Offsets from the body (made from `block_depth`) convert with `body_to_gear_blueprint` and
    `gear_blueprint_to_body`, or at Block Res 5 they come out twice too big (a negative byte froze loading, 2026-11-13).
  - Sizes are worked out from the parts' blueprint scales (`body_part_voxels`). The limbs' are half
    their blueprint, and the rounding can be a voxel off.
  - At the chest's depth, so the voxels line up. Their colours come from the realm's seed (a cloth and a trim colour).
  - **Shirt** (`spawn_blueprint_shirt`), cubey but shaped like the chest: a box round each of the chest's blobs
    (`get_chest_blobs`), so it steps out from the belly to the ribs to the shoulders, a neck hole. Each sleeve is a
    cap over the shoulder, from its tip in to the ribs, and a tube hanging from it round the top of the upper arm, its
    cuff facing down (a sleeve straight out read as a t-pose). Edges are bevelled (`spawn_blueprint_bevel`, voxel 0
    cuts). Trim: hem, collar, cuffs, and marks (`cloth_buttons`, `cloth_stripes`, `cloth_pocket`), each a node or two
    added to its graph: stripes are a model node of their own (`ModelStripesNode`). The realm has fitted and loose **Shirts** and sleeveless **Vests**;
    players wear the first shirt and keep the first vest as an inventory spare.
  - **Shorts** (`spawn_blueprint_shorts`): a waist box over the hips, a leg over each thigh, `zox_shorts_leg` long.
    Their slot's `PartOffset` drops them that far, so the waist lines up with the hips. Trim: waistband, hems,
    and marks: a drawstring, a stripe down each side, or a seam and pockets. Three fitted or loose variants share
    these proportions, with different realm-seeded colours.
  - **Shoes** (`spawn_blueprint_shoe`): one shoe, worn in both feet's slots, up all but the foot's top voxel. Its
    upright, toe and heel edges are bevelled.
    Trim: sole, collar, laces.
  - They sit over their part (anchor over). Clothes merge after their sibling slots, so they cover them.
  - The shirt fills one `Shape3Union` through a Fill Shape node. Its Hollow node writes that outer union to `MaskOctree`
    and cuts a centred scaled output, preserving the visible shell on bodies and world-item drops without independent
    overlapping cuts. Shorts and shoes retain the legacy single-box hollow path. The mask includes shell and enclosed
    empty space; it is not rendered. See [Shapes](../modules/shapes.md).
  - Ordinary shirts check that their front has no exposed skin in `clothes`; models with intentional tears or holes
    opt out with the `RippedCloth` tag. The fifth villager shirt variant, Ripped Shirt, adds three small cutout tears
    through its blueprint; `npc_clothes` proves seeded selection and removed voxels.
  - A cloth voxel past a body part follows the closest part reachable through cells inside its mask. The hollow inside
    therefore guides the torso and sleeves, while a forearm outside the shirt cannot claim its hem by touching it.
    Empty fitting cells never receive final `BoneNode` weights. Hats use their own top-anchor placement, not this path.

## Adding gear

1. Make its model.
   - A blueprint like `spawn_blueprint_shirt`, then `spawn_realm_gear` (`spawn_realm_item_equip_blueprint`).
   - Or a vox file, then `spawn_realm_model_item_filename`.
2. Tag what it is (`Shirt`).
3. Add its slot definition to the part item that provides it, with its accepted item, anchor, offset and slot tag.
   - Clothes use `body_anchor_over`.
4. To give it to players, call `equip_realm_item` with the slot and item tags. Town villagers use `equip_item` with
   their seeded variant; add to `zoxel_shirt_variants` or `zoxel_shorts_variants` when adding one of those.
5. Name its `SlotType` in `slot_names` (tooltips).
6. Test it in `tst clothes`, and look at the body it logs.

## Tests

- `parts`: every realm part item's model has voxels, and its icon has pixels.
- `clothes` (in game):
  - the player wears a shirt over the chest, shorts over the hips and a shoe on each foot, as wide as their parts or wider
  - their colours are in the body, and none have a bone of their own
  - every apparel model has a nonempty `MaskOctree` with hollow interior cells; no empty fitting cell receives a weight
  - no shirt voxels follow a forearm or hand; `body_poses` and `body_weights` inspect the fit in 12 poses and four views
  - logs every part's place and size, the body from the front and side, and a slice through each piece from above
    (S shirt, P shorts, B shoes, o skin)
- `npc_skeletons`: npc bodies and bones.
- `npc_clothes`: every town villager wears the shirt and shorts variant selected by its seed, multiple variants appear,
  a repeated seed repeats its outfit, and a non-villager humanoid keeps its gear slots empty.

## Problems found

Logged in [refactors.md](../todo/refactors.md). Fixed: the second hat never reached the inventory (an inverted check),
`slot_names` was out of order, and calves had the thighs' slot types.

- Realm parts are found by `SlotType` ids (`find_slot_type`), against
  [Entities, Not Ids](../engine/coding_standards.md#entities-not-ids).
  - Gear is found by tag now (`Hat`, `Shirt`).
  - Parts could be too, or the realm could link each part kind.
- `character_body_spawn_system` still selects the ordinary humanoid's starting parts. Their attachment data and child slot
  definitions now live on the part items; further anatomy-specific selection can move to definitions too.
- Body positions are bytes, and the body is capped at 256 a side (`max_model_length`).
