# Nodegraph files

A `.graph` file is a line-oriented description of one ECS graph. Entity
numbers are zero-based file ordinals. Entity 0 is the root. Later entities
represent its nodes, variables, pins, and owned content such as shapes.

| Record | Meaning |
| --- | --- |
| `entity N` | Starts the next entity's records |
| `parent N` | Assigns lifetime ownership to an earlier entity |
| `name TEXT` | Stores its `ZoxName` to the end of the line |
| `is PREFAB` | Names a prefab without its runtime spawn suffix |
| `add QUALIFIED.TAG` | Adds a named ECS tag |
| `set QUALIFIED.COMPONENT HEX` | Stores a plain component as two hexadecimal digits per byte |
| `link QUALIFIED.RELATION N` | Links to a graph entity, including forward references |

The hierarchy controls ownership. `NodeLink` defines execution edges and
`VariableLink` connects input pins to graph variables or node outputs. A
`ValueLink` can point to an owned shape or another graph entity. External
targets are omitted. The CLI records `--bind NAME=FILE` in `settings.txt`;
supply those bindings when replaying a resolved graph.

The editor displays entity 0 as **Start**. Its outgoing execution sockets
edit the root's `NodeLink` entries. Model and stacked texture graphs have one
entry. Process graphs can have several. The Start panel is part of the view
and has no separate record in the file.

Runtime processes, compiled stacks, generation events, and snapshot children
are transient. The editor derives automatic positions and routing when it
opens the graph. The optional `nodes.NodegraphPlace` component preserves an
authored position for a node, including nodes attached to execution. Viewport pan,
zoom, selection, and export dimensions belong to the current view.
The loader also accepts the earlier `editor.NodegraphPlace` name.

Component bytes follow the writing build's C representation. Component
names, layouts, endianness, and prefab names must remain compatible. The
format has no version header, name escaping, portable numeric encoding, or
embedded external asset paths. Names occupy one line and use the engine's 63-byte ZoxName limit. Components requiring
ownership hooks are omitted. The loader can skip IDs or prefabs from modules
that are absent, so opening a graph in a smaller build may omit some data.
The file can hold more than the stack executor can run in one chain. A compiled
stack currently supports 64 steps and eight inputs per step.

Model graphs can have a `size` variable of type `Byte3Value`. Generation reads
it by name before the first step, even if the editor shows no wire. A zero
size leaves shapes unscaled. A size node can override the run's initial size.
