# Vox and terrain chunks: the small duplicates merged

Why: doc/todo/refactors.md (Terrain and Chunks, 2026-12-21): vox model chunks and terrain chunks do the same jobs
two ways. The big ones wait for doc/plans/model_grids.md; these are small and stand alone. Each goal: one helper or
one fix, the tests named pass, a commit, stop. Lines are the code read's, check them first.

## Goal 1: mesh arrays freed before they're replaced
Pattern: doc/patterns/components.md
build_textured.c:259 frees the old arrays before setting the new (a leak fixed there); the colored copies don't:
src/meshing/meshing3/sys/build_colored.c (about 451-460 and 468-473) and src/meshing/meshing3/sys/vox_lods.c (about
99-104). Check whether they leak (do they replace arrays that hold memory?). If they do: one shared helper for the
(Checked 2026-12-22: no leak, clear_mesh frees them first. Only a shared function for the copies is left.)
four copies, the old arrays freed first. Test: bash bsh/tst.sh body_views, bash bsh/tst.sh lod_mesh (or the vox lod
test grep finds). Commit 'chunks: mesh arrays freed before they're replaced' and stop. If they don't leak, report why.

## Goal 2: the count buffers made in one place
Pattern: doc/patterns/components.md
The guint2 { command reset buffer, count read buffer } block is copied three times: src/meshing/meshing3/sys/vox_gpu.c
(about 241-244), src/lights/lights3/sys/gpu_mesh.c (about 392-396), src/lights/lights3/sys/gpu_restore.c (about
74-77). One inline helper beside gpu_mesher_grow (src/meshing/meshing3/fun/gpu_mesh.c), the three call it. Test:
bash bsh/tst.sh gpu_mesh --vulkan --unity, bash bsh/tst.sh gpu_restore_game --vulkan. Commit and stop.

## Goal 3: one border capture for the tests
Pattern: doc/patterns/tests.md
capture_test_mesh_border (src/meshing/meshing3/sys/build_textured.c, about line 7) and capture_test_gpu_mesh_border
(src/lights/lights3/sys/gpu_mesh.c, about line 266) are the same 6-face border loop: one function both use. Test:
the tests that read them (grep their names). Commit and stop.

## Goal 4: an unused solidity table (a report)
build_textured.c (about 181-192) fills terrain_build_data.voxel_solidity that nothing reads, a copy of
update_light_solidity (src/lights/lights3/fun/solidity.c:6). Confirm nothing reads it (grep every use), and report
with file:line. No code: it goes only once confirmed (duplicates go, unused work in progress stays).
