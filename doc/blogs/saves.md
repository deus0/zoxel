# The day my character remembered its cookies

*A Zoxel engine dev log: building a save engine on an ECS, then teaching a game to use it.*

For most of Zoxel's life, leaving a realm meant losing almost everything you'd done in it. The terrain stayed,
because chunks had their own files, and so did your place in the world: `player.dat`, a 24-byte struct holding
three floats of position and three of rotation. The game hashed it every frame and rewrote it whenever the hash
changed. Your sword, your coins, the quest you were halfway through and the level you'd ground out all went when
you went to the menu.

This post covers how that changed: first an engine, then the harder part of getting a game to trust it.

## Part one: a save engine that thinks in entities

Zoxel is C on Flecs, and everything is an entity: a character, each of its stats, each item in a slot, and the
slot too. The usual save system has a function per thing: `write_inventory`, `write_stats`, `write_quests`. Each
one is a parallel copy of the game's data model, and each goes out of date the day someone adds a component.

We wanted the reverse. **A module says what persists, and Saves works out how.** Opting in looks like this:

```c
zox_add(zox_id(Quantity), Saved);       // an item's count
zox_add(zox_id(DataLink), Saved);       // which item a slot holds...
zox_add(zox_id(DataLink), SavedLink);   // ...saved as a link, by the item's persistent ID
```

Those lines are the whole inventory save format. Saves reads each component's size and type from Flecs reflection
and writes portable, typed, little-endian values. If a later build drops a component, its old records are skipped
by their length. If one changes width, that value is skipped and the prefab's default takes over.

### Trees, not files

A save is a **tree** of identified entities under a root that owns a `Saver`. Each member carries Core's 64-bit
`ID`, so a saved link points at an ID rather than at a Flecs handle that dies with the process. The first write is
a snapshot, parents first. After that, every write is a **patch**.

The best idea in the format: an entity records only how it differs from its prefab. A sword made from the realm's
`Sword` definition stores its path (`realm_5139.Sword`), its ID and whatever is actually its own, maybe a quantity
or a durability. Values equal to the prefab's defaults aren't written. Rebalance the sword later and old saves pick
up the new numbers.

### A journal you can pull the plug on

The file is a journal of checksummed frames. Each one has a 20-byte header: a marker, the payload length and its
complement, and a 64-bit checksum. The reader verifies a frame completely before trusting any of it. If the power
dies halfway through a write, the next load sees a torn final frame, cuts it at its start offset and continues
from the last committed transaction. A corrupt frame in the middle is an error, never silently skipped.

Journals grow, so they compact. When a fresh snapshot would be half the size of the log or smaller, the load
replays the log into a scratch tree, writes a replacement, syncs it and renames it over the original. If any step
fails, the original stays as it was.

### Letting the ECS tell us what changed

This is the part I'm proudest of. Saves never polls. It listens to Flecs: a `set`, a `remove` or a relationship
change on a saved component queues work on the tree's journal. In the save phase, dirty roots are written by
parallel workers, up to 8 ms of save work a frame. Before writing, each change is compared with the committed
stream, so a value changed and then changed back writes nothing. **An unchanged world writes zero bytes.** We
measure that, not just claim it.

The stress test: 100,000 saved entities on 4 cores.

| What | Time | Disk |
|---|---|---|
| first snapshot | 1.5 s | 4.6 MB |
| nothing changed | 2.2 ms | **0 bytes** |
| 1% changed | 19 ms | 38 KB |
| 10% changed | 101 ms | 371 KB |
| everything changed | 1.0 s | 3.7 MB |
| load and verify all 100k | 5.8 s | peak memory 22.6 MB |

### Prefabs that grow children

There was one hard problem in the engine. Prefabs make children: a character prefab comes with its actionbar,
inventory, skillbook and craftspace, and each comes with its slots. When you load a character, the prefab builds
fresh slots. Then the save restores its slots. Now you have two of everything.

The answer is `SavePrefabSource`, a self-link that marks a prefab's child as a structural slot with a durable key
(its scoped path). On load, Saves finds exactly one matching generated child, gives it the saved ID and applies
the saved differences. It never spawns a second copy. Removals are recorded too, so a slot you deleted stays
deleted. Ambiguous matches and identity collisions fail the load, loudly.

## Part two: the game has opinions

With the engine done and 20 isolated tests green, I opened the game, played, quit and continued. I woke up in a
fresh body at the spawn point.

Integration is where an engine learns what it actually promised.

### Names are a promise

The first load failed with no explanation. A save names its prefabs by path, and the realm's definitions were
named the old way, with the entity's handle appended for uniqueness: `cookie_4294976164`. Handles change every
session, so the realm the save was written against never exists again.

So realm definitions now get **persistent names**: `zox_set_persistent_name` sanitises the key, checks its siblings
and suffixes collisions (`Sword_2`). The realm is named after its seed (`realm_5139`), so the same seed gives the
same paths.

It took three rounds. Every time the cookie loaded, the dirt didn't, and when the dirt loaded, the hat didn't. Each
time, a `zox_set_unique_name` a few lines after the persistent name was renaming the definition with its handle
again: in the block item, the consumable, and once in game code that dresses the hat. We found them by making Saves
say why a load failed (`saves, no prefab [.realm_5139.hatty_10020] (renamed?)`). A load that fails without a reason
is a load that will fail again.

### Random numbers aren't identities

Persistent IDs came from `rand()`. The realm seeds `rand()` from its own seed for world generation. So every
session, the first ID handed out was **the same number**. We caught it with an antithesis test: delete the
continue path, run the continue test, and expect it to fail. It didn't. The "same ID" check passed by accident.

IDs now come from their own splitmix64 stream, seeded from time, the clock and an address, and the antithesis
test fails as it should, with 6 failures: ID, not loaded, position, bed, no stats, currency.

### Gifts are one-time, regeneration is not

When a new character spawns, systems give it a starting kit: a punch on the actionbar, two spare clothes and a
starter quest. A restored character would get them again, on top of the saved ones. Systems that *fill what's
missing* (base stats) can run either way. Systems that *give* can't, so they skip the `Loaded` tag that Saves
publishes on a restored root. One `[none] !saves.Loaded` term in each gift system's query fixed it.

The body is the reverse case. Arms, legs and their gear slots are rebuilt from realm data every time, so body
parts deliberately opt **out** of identification and aren't saved. Saving what you can regenerate only costs disk
space and causes conflicts.

### Physics doesn't call out

Saves listens for notifications, but physics writes positions straight into memory every frame. Notifying every
write would mean a journal record every frame while you walk. The old `player.dat` writer hashed the transform
every frame. We first kept a 1 Hz version of that, rounding to centimetres and hashing. But a standing character
jitters by a few millimetres, and every so often that crossed a centimetre boundary and wrote. The hash is gone
now. The character remembers the place its journal last heard about (`SavedPlace`), and notifies only once it's
10 cm or a turn away from there. A dead band has no boundaries to sit on. Unload writes the exact place anyway.
Stand still and nothing is written, which the test checks: *0 bytes written in 3 idle seconds*.

Stats had the same problem: regeneration ticks health up by fractions every frame. They notify only when the
whole number changes, which is what the UI shows anyway.

### Dressing a body that didn't exist when you left

Equipment showed how gifts and regeneration meet. The hat is a saved item, but the head slot it sat in belongs to
a body that gets regenerated, so a restored hat had nowhere to go. Wearing an item now adds a saved `Equipped`
tag to it, and once a restored body is built, one system puts every `Equipped` item back in the first slot that
takes it.

Gear has a trap: wearing it adds its stats to the wearer, and those stats were saved with the bonus included.
Put the hat back on and you get the bonus twice. So the system takes the gear's saved bonus off first, and the
equip observer adds it back. The test checks the sum of every stat maximum against the one you left with.

Writing that check exposed a test that had been lying to us. The restored character waits, disabled, until its
chunk streams in, and that can take twenty seconds. The test called it "ready" as soon as it existed, then checked
the saved data, which was all correct, and left. It never waited for the body to be built or the gear to go on.
For a moment we thought continued characters had no body at all. Now the test waits until the character is
enabled, its body has been generated and it has settled for two seconds, and only then checks.

### Leaving well

A character's journal has three moments, each an immediate system in the save phase, because assigning and
restoring IDs needs a writable world:

- **Load**: the game start finds `player.journal`. The character comes back disabled and waits for its chunk to
  stream in, so nobody falls through unloaded ground. Then its runtime parts attach like a new character's.
- **Bind**: a new character, or one after a respawn, gets a fresh journal once it has its ID.
- **Unload**: leaving to the menu calls `save_journal_unload`, which flushes and then destroys the character.

What if the flush fails? The rule we chose: **a save that fails keeps the character alive.** The character stays,
retries every save phase, and logs once. Then the test found a hole. Two frames later the game's cleanup deleted
the realm, the item definitions went with it, and so did the character we were keeping. A kept character is no
use without its realm, so the realm now waits until every journal under it has closed.

### Old saves

`player.dat` isn't thrown away. A realm with a `player.dat` and no journal spawns the character at its old place
and bed, then binds a journal. `player.dat` is now only read, never written. The per-frame hash and the writer are
gone.

## The test that tells the story

`player_continue` runs the whole thing as a player would: spawn, move, set coins to 7, put 5 cookies in the bag,
set a bed, quit to the menu and continue through the real menus. Then it checks the ID, the place, the bed, all
21 stats without duplicates and their maxima, the currency, every filled inventory and actionbar slot, the cookie
count and the five pieces of gear it wears. It
does that **three times in a row**, because the second load of something is where hidden state shows up. The
first leave deliberately fails to save, to show nothing is lost. After each continue it stands still for three
seconds and checks the journal didn't grow.

A full leave takes 10–40 ms to save and unload, and a continue about 15 ms to load. The whole character, with its
stats, skills, quests, items and slots, is about 5 KB on disk.

## What's next

- **NPCs.** Villagers with their own journals, named by their ID, saved when they despawn. The engine already
  handles thousands, as the stress test shows. The game side is the work.
- **Save LOD.** Monsters keep their position, bosses keep everything, critters keep nothing.

The biggest lesson: an engine's tests show it keeps its promises, and only the game shows which promises were
needed. Persistent names, separate ID streams, gifts versus regeneration, gear worn twice, a body that never came back
and realms that wait were all found by playing, quitting and continuing, then doing it twice more.

*Now go put a cookie in your bag, quit and come back. It'll be there.*
