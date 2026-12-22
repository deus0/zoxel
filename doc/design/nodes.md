# Nodes

A node in a [graph](graphs.md) is one function:
- in: the node before it links to it
- pins: its inputs, a set number per node, each its own value, a graph variable or another node
- its function: what it makes or changes
- out: its link to the next node

## Pins

- pin tags are generic (`PinA`, `PinB`, `PinC`): each node knows what its pins mean (decided 2026-12-22)
- pin names are not generic: a pin is named for its meaning ("voxel", "chance")
- the editor gives each node's pins their descriptions and tooltips
- a pin links to a variable, which the editor edits by name, or to a node

## Simple nodes

Nodes stay simple and are combined for power, not one node per use:
- repeat: runs its target node a count of times, then goes on (pins: count, target)
- scatter: sets a voxel in a model's cells by a chance (pins: voxel, chance)
