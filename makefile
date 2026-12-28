# zoxel, the voxel rpg. Its code is src/, the engine is zox/ (zox/doc/howto/game.md)
#   make run, dev, rund, gdb, package ..: any goal not here is the engine's
#   make test: its own tests
.DEFAULT_GOAL := run
.PHONY: link test

# src is where the engine looks for a game
link:
	@ [ -f zox/makefile ] || git submodule update --init zox
	@ bash -c 'source zox/bsh/devops/host.sh && link_folder ../../src zox/gam/zoxel'

test: link
	@ cd zox && bash bsh/tst.sh all --game zoxel --game-suite

# or the rule under it would make it
makefile: ;

%: link
	@ $(MAKE) -C zox game=zoxel $@
