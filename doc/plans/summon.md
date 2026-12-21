# /summon: characters spawned on demand

Why: profiling the Quest needs bodies built on demand (their combines, 65-127ms a body there), and play testing wants
npcs near. A terminal command, so the control pipe runs it too.

## Goal 1: the command
Pattern: doc/patterns/events.md
src/ai/eve/summon.c: /summon <kind> [count, 1 to 8]. kind is a realm character's name (villager, slime: its
CharacterLinks metas, any case, _ for a space, found as give finds names in src/actions/eve/give.c), spawned with
spawn_character3_npc (src/ai/ins/character.c) a step apart, 2m ahead of the player's character. Reply
"Summoned [n] [kind]" or why not. Registered the way give registers its arg.
Build: bash bsh/devops/headers.sh. Test: bash bsh/tst.sh give (still passes). Commit 'ai: summon' and stop.

## Goal 2: its test
Pattern: doc/patterns/tests.md
src/ai/tst/summon.c, as src/actions/tst/give.c does: /summon villager 2 through the arg, then checks 2 more villagers
near the player. Test: bash bsh/tst.sh summon. Commit 'ai: summon tested' and stop.

## Goal 3: its docs
src/debug/ins/control.c's header comment lists /summon under /<command>; doc/engine/commands.md gets a line.
Commit 'doc: summon' and stop.
