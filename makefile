# zoxel, the voxel rpg. Its code is src/, the engine is zox/ (zox/doc/howto/game.md)
#   make run, dev, rund, gdb, package ..: any goal not here is the engine's
#   it has no tests: an engine rule is tested in the engine
game := zoxel
.DEFAULT_GOAL := run
.PHONY: link

# the engine this commit is made for: brought when it isn't there, or is from before a pull. One on a branch, or further on, is being worked on
engine := $(shell git rev-parse --verify --quiet :zox)

# src is where the engine looks for a game
link:
	@ if [ -n "$(engine)" ] && ! { [ -e zox/.git ] && { git -C zox symbolic-ref --quiet HEAD || git -C zox merge-base --is-ancestor $(engine) HEAD; }; } > /dev/null 2>&1; then \
		echo "-> The engine at [$(engine)]"; git submodule update --init zox; fi
	@ $(MAKE) -C zox game=$(game) link

# or the rule under it would make it
makefile: ;

%: link
	@ $(MAKE) -C zox game=$(game) $@
