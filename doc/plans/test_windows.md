# Render tests' windows: each the smallest its checks need

Why: a test's window is 1280x720 unless it says otherwise, and its screenshots fill tst/ (0.73 GB; block_vox_graphs,
font_glyphs_fill, hdr_bloom, hdr_target, xr_eyes and the post processing toggles most). A smaller window means less
io and faster tests (doc/howto/tests.md, "The smallest window its checks need"). A test's checks decide its window:
one that reads layout or text keeps the size it needs.

Each goal: one or two tests, its window set with `zox_tst_set_args("<name>", "--window WxH")` beside its
`zox_tst_add`. Checks that use fixed pixel coordinates stay as they are: that test is left at its size and said so.

## Goal 1: block_vox_graphs and font_glyphs_fill
Pattern: doc/howto/tests.md
Read each test's checks (src/models/tst/_.c, src/ui/glyphs/tst/_.c): what they read from the screen or textures.
Find the smallest window they still pass at (try 256x256, then 128x128). Set it beside each zox_tst_add.
Build: bash bsh/devops/headers.sh. Test: bash bsh/tst.sh block_vox_graphs, bash bsh/tst.sh font_glyphs_fill.
Commit 'tst: block_vox_graphs and font_glyphs_fill in small windows' and stop. Report each window and the PASSED lines.

## Goal 2: hdr_target and hdr_bloom
Pattern: doc/howto/tests.md
src/ui/render_textures/tst/hdr.c: the same as goal 1, for hdr_target and hdr_bloom (bloom's spread is in pixels:
a window too small may change what its check reads; keep the smallest that passes both runs).
Build: bash bsh/devops/headers.sh. Test: bash bsh/tst.sh hdr_target, bash bsh/tst.sh hdr_bloom.
Commit 'tst: the hdr tests in small windows' and stop. Report each window and the PASSED lines.

## Goal 3: the post processing toggles
Pattern: doc/howto/tests.md
Find the post processing toggle tests (grep zox_tst_add in src/rendering and src/ui/render_textures for post).
List them with the window each uses, then the same as goal 1 for each. Test each one by name with bash bsh/tst.sh.
Commit 'tst: post processing toggles in small windows' and stop.

## Goal 4: xr_eyes
Pattern: doc/howto/tests.md
xr_eyes renders both eyes: its eye size comes from the window or the xr simulator; read how (grep xr_eyes) before
changing it. If its size is fixed by the simulator, report that and change nothing.
