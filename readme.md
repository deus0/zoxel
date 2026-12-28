# ZOXEL

**A procedural voxel RPG about exploration, discovery, and the strange things beyond the known world.**

[![Play on itch.io](https://img.shields.io/badge/Play_on-itch.io-FA5C5C?style=flat-square&logo=itchdotio&logoColor=white)](https://deus0.itch.io/zoxel)
![Language: C](https://img.shields.io/badge/Language-C-555555?style=flat-square&logo=c&logoColor=white)
[![Engine: Zox](https://img.shields.io/badge/Engine-Zox-7B2CBF?style=flat-square)](https://github.com/deus0/zox)
[![ECS: Flecs](https://img.shields.io/badge/ECS-Flecs-168AAD?style=flat-square)](https://github.com/SanderMertens/flecs)
[![License: GPL](https://img.shields.io/badge/License-GPL-6A994E?style=flat-square)](license)
[![Platforms: Windows, Linux, Android, XR, Web](https://img.shields.io/badge/Platforms-Windows_%7C_Linux_%7C_Android_%7C_XR_%7C_Web-345995?style=flat-square)](#platforms)

[![Build](https://img.shields.io/github/actions/workflow/status/deus0/zoxel/build.yml?branch=master&style=flat-square&label=build&logo=github)](https://github.com/deus0/zoxel/actions/workflows/build.yml)

[**Play**](#play) · [Platforms](#platforms) · [Explore](#the-world) · [Features](#features) · [Build](#build-from-source) · [Layout](#layout) · [Development](#development)

![A view from a town wall overlooking the town, flowers, and surrounding wilderness](img/wall.jpg)

*The world is waiting.*

## The World

Mountains rise from ancient forests. Roads lead to walled towns. Dungeons lie beneath the earth, and strange creatures wander through the night.

You begin with very little. Beyond the horizon lies a procedurally generated world waiting to be explored, altered, and understood.

**The world is not a collection of levels. It is a place.**

### Features

| | |
| :--- | :--- |
| 🌍 **Procedural worlds** | Explore mountains, forests, lakes, caves, ruins, and vast wilderness. |
| 🧱 **Voxel terrain** | Shape the world around you. Gather resources and build something of your own. |
| 🏘️ **Towns & settlements** | Discover walled towns, homes, roads, and the characters who inhabit them. |
| ⚔️ **Combat & equipment** | Fight creatures, discover items, and equip your character. |
| ✨ **Character progression** | Develop skills, improve your stats, and shape your journey. |
| 📜 **Quests & dialogue** | Meet strange characters, take on quests, and discover what the world has hidden away. |
| 🎮 **Local co-op** | Explore together with split-screen multiplayer. |

## Play

Download the latest playable builds on itch.io.

[![Download Zoxel](https://img.shields.io/badge/Download_Zoxel-itch.io-FA5C5C?style=for-the-badge&logo=itchdotio&logoColor=white)](https://deus0.itch.io/zoxel)

Zoxel is in active development. The world is still growing.

## Platforms

Built for each of these from the same code. Vulkan is the flagship, OpenGL the fallback for
older graphics cards.

| Platform | Arch | Graphics | Get it |
| :--- | :--- | :--- | :--- |
| 🪟 **Windows** | x64 | Vulkan, OpenGL | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🐧 **Linux, SteamOS** | x64, arm64 | Vulkan, OpenGL | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🤖 **Android** | arm64 | Vulkan, OpenGL ES | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🥽 **Android XR** (OpenXR headsets) | arm64 | Vulkan, OpenGL ES | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🌐 **Web** | wasm | WebGL 2 | [play in your browser](https://deus.codeberg.page) |

The nightly builds are also on [GitHub](https://github.com/deus0/zoxel/releases/tag/nightly).
Smaller games made with the same engine: [zeland](https://github.com/deus0/zeland) (smooth terrain), [zixel](https://github.com/deus0/zixel) (2D, side view), [zwarm](https://github.com/deus0/zwarm) (2D, from above) and [zedit](https://github.com/deus0/zedit) (the editor).

## Build from Source

Zoxel is free and open source software, released under the GPL and written in **C**, on its own engine, [zox](https://github.com/deus0/zox).

```bash
git clone https://codeberg.org/deus/zoxel
cd zoxel
make run
```

- Linux needs git, make, gcc, cmake and what `bash zox/bsh/deps.sh` lists (apt's names); on Windows git for Windows and make, from any shell
- The first run gets the engine, its [submodule](https://git-scm.com/docs/git-submodule), and what that builds with

| Command | Does |
| :--- | :--- |
| `make run` | builds it and starts it |
| `make dev` | builds it for debugging |
| `make test` | runs its tests |
| `make package` | makes a zip in `zox/zip/` |

## Layout

| Folder | Holds |
| :--- | :--- |
| `src/` | the game: its realm's blocks, items, characters, quests and music, its menu, its tests |
| `src/res/` | its textures and models |
| `doc/` | [what it is](doc/overview.md), [what it's inspired by](doc/inspirations.md), [its menu](doc/menu.md), [its tools](doc/tools.md) |
| `bsh/` | pictures of it |
| `zox/` | the engine, at the commit zoxel was tested with |

How each feature works is in the engine's [documentation](https://github.com/deus0/zox/blob/master/doc/_.md).

## Development

Follow the development of Zoxel, explore the source, and see how the world evolves.

[Codeberg](https://codeberg.org/deus/zoxel) · [GitHub](https://github.com/deus0/zoxel) · [Mastodon](https://mastodon.gamedev.place/@deus) · [Twitter / X](https://x.com/deusxyz) · [itch.io](https://deus0.itch.io/zoxel)

---

*The world is larger than the horizon.*

**Go find out what is beyond it.**
