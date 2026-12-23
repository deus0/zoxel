# Clothes fitted to their wearer: one garment, its fits cached (parked 2026-12-21)

Decided 2026-12-24, for next week: a shirt fits any chest and adapts to each body. Its fits are cached by the chest item
they were made for (a shirt and a chest: one model), so everyone with that chest shares it. This replaces the cache by
rounded build below.

Parked: five build models (61b63b663) serve for now. Two ways when it's picked up: graph variables (new union and inset
nodes on run shapes, bevels too: 300-400 lines, editable in the graph editor), or a fit function a garment registers,
run on first wear and cached under its item (about 100 lines).

Today (61b63b663) a shirt has a model per game build, five made with the realm. The plan: one garment whose graph
takes its fit as variables, a model made for a wearer's fit when it's first worn and cached under its item.

## Shape
- The garment's graph (spawn_blueprint_shirt) takes its fit as graph variables, as a part's lobes do
  (spawn_blueprint_build_lobes: "at0", "lobe0" set by model_run_set): each box's corner and size ("box0" ... the
  chest boxes, the caps, the tubes), worked out from a build by the game's fit function (chest_fit_boxes alone).
  Its union and inset shape nodes read them, so one graph makes any fit.
- The item's model group holds its fits: each a model linked to the chest item it fits, the first the realm's average
  (as now). A chest's own build models (part_builds_spawn) each count as a chest.
- Every fit has the item's seed, so its colours are the item's: gear_builds_spawn gives each build another now.
- A body wearing it (parts' body combine, where part_build_model picks a part's model): the group's model for its chest,
  else a new model run from the graph with that chest's variables, Generating until done; the body waits as it waits for
  a part's builds (part_builds_generating).
- The fit's variables from a build: a function a garment kind registers (the shirt's from chest_fit_boxes and the
  shoulders), engine side in parts; the game gives its data (margins, sleeves) as today.

## What changes
- parts: gear fits (find or make a fit model, its variables from the build), replacing gear_builds_spawn
- the shirt blueprint: shapes from variables (its boxes as create shape nodes fed by variables, unioned)
- chunks3: combine_fitted stays (fits are placed at their own size)
- tests: clothes over builds (lean to heavy, each fitted: its torso within a margin of its chest's sides), at every
  Block Res; build_views to look at

## Open
- Shorts and other clothes the same way once the shirt's in.
- Cache size: a fit for each chest item a shirt is worn over, a realm's few in practice. Whether they go when nobody wears
  them.
- A chest that isn't made from lobes (an imported vox): its shape read from its voxels, not its build.
