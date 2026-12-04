# ZOXEL

**A procedural voxel RPG about exploration, discovery, and the strange things beyond the known world.**

[![Play on itch.io](https://img.shields.io/badge/Play_on-itch.io-FA5C5C?style=flat-square&logo=itchdotio&logoColor=white)](https://deus0.itch.io/zoxel)
![Language: C](https://img.shields.io/badge/Language-C-555555?style=flat-square&logo=c&logoColor=white)
[![ECS: Flecs](https://img.shields.io/badge/ECS-Flecs-168AAD?style=flat-square)](https://github.com/SanderMertens/flecs)
![Platform library: SDL](https://img.shields.io/badge/Platform-SDL-345995?style=flat-square)
![License: GPL](https://img.shields.io/badge/License-GPL-6A994E?style=flat-square)
[![Platforms: Windows, Linux, Android, XR, Web](https://img.shields.io/badge/Platforms-Windows_%7C_Linux_%7C_Android_%7C_XR_%7C_Web-345995?style=flat-square)](#platforms)

[![Build](https://img.shields.io/github/actions/workflow/status/deus0/zoxel/build.yml?branch=master&style=flat-square&label=build&logo=github)](https://github.com/deus0/zoxel/actions/workflows/build.yml)
[![Tests](https://img.shields.io/endpoint?url=https%3A%2F%2Fdeus.codeberg.page%2Ftests%2Fbadge.json&style=flat-square)](https://deus.codeberg.page/tests/)
[![Tests over 3s](https://img.shields.io/endpoint?url=https%3A%2F%2Fdeus.codeberg.page%2Ftests%2Fslow.json&style=flat-square)](https://deus.codeberg.page/tests/)

[**Play**](#play) · [Platforms](#platforms) · [Explore](#the-world) · [Features](#features) · [Build](#build-from-source) · [Documentation](#documentation) · [Development](#development)

![A view from a town wall overlooking the town, flowers, and surrounding wilderness](doc/screenshot/wall.jpg)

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

One engine and one codebase, built for each of these every day. Vulkan is the flagship, OpenGL the fallback for
older graphics cards.

| Platform | Arch | Graphics | Get it |
| :--- | :--- | :--- | :--- |
| 🪟 **Windows** | x64 | Vulkan, OpenGL | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🐧 **Linux, SteamOS** | x64, arm64 | Vulkan, OpenGL | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🤖 **Android** | arm64 | Vulkan, OpenGL ES | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🥽 **Android XR** (OpenXR headsets) | arm64 | Vulkan, OpenGL ES | [itch.io](https://deus0.itch.io/zoxel) · [nightly](https://codeberg.org/deus/zoxel/releases/tag/nightly) |
| 🌐 **Web** | wasm | WebGL 2 | [play in your browser](https://deus.codeberg.page) |

Every push runs the [tests](https://deus.codeberg.page/tests/) before anything is built: Linux on OpenGL (in
software) and the web build in Chromium. Windows and Android are built, not yet tested on each push. Nightly builds
are also on [GitHub](https://github.com/deus0/zoxel/releases/tag/nightly).

## Build from Source

Zoxel is free and open source software, released under the GPL and written in **C**, using the [Flecs](https://github.com/SanderMertens/flecs) Entity Component System and SDL.

```bash
git clone https://codeberg.org/deus/zoxel
cd zoxel
./bsh/flecs.sh
./bsh/build.sh --release
```

New to the project? Read the [onboarding guide](doc/onboarding.md) for build instructions, module structure, systems, tests, and picking up a development task.

## Documentation

The [documentation](doc/readme.md) is a living reference for Zoxel's engine, modules, architecture, and development workflow.

| Guide | Contents |
| :--- | :--- |
| [**Onboarding**](doc/onboarding.md) | Start here. Project overview, building, module layout, systems, and tests. |
| [All docs](doc/readme.md) | An index of every doc: work to do, design, engine, modules, plans. |
| [Engine](doc/engine/_.md) | Architecture, systems, spawning, commands, and tools. |
| [Technical documentation](doc/tech/_.md) | Characters, children, blocks, water, UIs, and other modules. |
| [Entity links](doc/engine/links.md) | `zox_link`, single and many links, and reacting to unlinks. |
| [Coding standards](doc/coding_standards.md) | Code style and conventions. |
| [Tests](doc/engine/tests.md) | Writing and running tests. |

## Development

Follow the development of Zoxel, explore the source, and see how the world evolves.

[Codeberg](https://codeberg.org/deus/zoxel) · [Mastodon](https://mastodon.gamedev.place/@deus) · [Twitter / X](https://x.com/deusxyz) · [itch.io](https://deus0.itch.io/zoxel)

---

*The world is larger than the horizon.*

**Go find out what is beyond it.**
