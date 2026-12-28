# zoxel, the voxel rpg. Its code is src/, the engine is zox/ (zox/doc/howto/game.md)
#   make run, dev, rund, gdb, package ..: any goal not here is the engine's
#   make test: its own tests
game := zoxel
.DEFAULT_GOAL := run
.PHONY: link test

# src is where the engine looks for a game
link:
	@ $(if $(wildcard zox/makefile),,git submodule update --init zox)
	@ $(MAKE) -C zox game=$(game) link

test: link
	@ $(MAKE) -C zox game=$(game) test_game

# or the rule under it would make it
makefile: ;

%: link
	@ $(MAKE) -C zox game=$(game) $@
