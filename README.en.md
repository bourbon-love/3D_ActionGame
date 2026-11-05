# 3D Action RPG — DirectX 11

[日本語](README.md) | **English**

A 3D hack-and-slash action RPG built with C++ and DirectX 11, featuring a flying-sword combat system, multi-phase boss fights, and a quadrant-based arena progression system.

![Gameplay Screenshot](BattleScreen.png)

> **Demo video:** <https://youtu.be/9BKswS41NkY>  
> **Build:** Visual Studio 2022 · DirectX 11 · C++20 · Windows

---

## Gameplay Overview

The player controls a sword-wielding character through four combat quadrants. Each quadrant escalates through a normal enemy wave → elite wave → boss fight before unlocking the next area. Combat revolves around an energy-managed sword system with combo attacks, a parry mechanic, and an ultimate skill.

---

## Key Features

### Combat System
- **Flying sword mechanics** — mouse-aimed blade with directional cursor tracking
- **Combo system** — Thrust, Uppercut, Sweep, Circle Sweep chained from directional inputs
- **Ultimate skill: 万剣斉発** — launches a multi-sword barrage, consuming 50 energy
- **Parry system** — timed defense window with visual indicator and boss defense-break mechanic
- **Hit pause & camera shake** — per-hit feedback tuned per attack type
- **Energy management** — regenerates at 20/sec; attacks (10), shoot (15), dash (20), ultimate (50)

### Enemy & Boss AI
- Three enemy tiers: Normal → Elite → Boss, each with distinct AI state machines (IDLE / PATROL / CHASE / COMBAT / ATTACK / DEATH)
- **Boss system** — 3-phase fight with unique attack patterns per phase, attack warnings (cone and circle AoEs), defense bar, and parry windows
- Guardian enemies that lock areas until defeated

### Animation
- Skeletal animation via Assimp with a **blend controller** for smooth transition between locomotion and combat clips
- Separate animation sets for player, enemies, elite, and boss

### Rendering Pipeline
- Two-pass rendering with 5 draw layers
- Bone-animation vertex shader (HLSL)
- Shadow volume rendering
- Sky dome, terrain with binary preloading, wave simulation shader
- Sword trail and particle effects

### Other Systems
| System | Description |
|---|---|
| Collision | Sphere, Box, Arc colliders with a central manager and debug line renderer |
| Area Management | Quadrant-based zone system with configurable wave spawning delays |
| Five Elements (五行) | Elemental ability switching with element display UI |
| Inventory | Item slots with consumable (葫芦) usage |
| Audio | BGM system with boss-specific music track switching |
| ImGui | In-editor debug tools for parry, collider visualization |

---

## Controls

| Input | Action |
|---|---|
| `W / A / S / D` | Move |
| Double-tap direction | Dash (costs 20 energy) |
| Mouse | Aim sword cursor |
| Left Mouse Button | Attack / Combo |
| Parry timing | Block boss attack window |
| Ultimate key | 万剣斉発 (costs 50 energy) |
| `ESC` | Exit |
| `Enter` | Confirm / Scene transition |

---

## Tech Stack

- **Language:** C++20  
- **Graphics API:** DirectX 11  
- **Shaders:** HLSL (bone animation, terrain, wave, unlit, env-map, filter post-process)  
- **3D Model Loading:** Assimp  
- **Debug UI:** Dear ImGui  
- **Build:** Visual Studio 2022 (v143 toolset), Win32/x64

---

## Build Instructions

**Requirements**
- Windows 10/11
- Visual Studio 2022 with "Desktop development with C++" workload

**Steps**
1. Clone the repository
2. Open `GM31_250423.sln` in Visual Studio 2022
3. Set configuration to **Release x64**
4. Build → Build Solution (`Ctrl+Shift+B`)
5. Run the `.exe` from the project root (must be next to `asset/` and `shader/`)

> Pre-built Assimp and DirectXTex binaries are included in the repository.

---

## Project Structure

```
Source/
├── FrameWork/       Core loop, input, camera, player, renderer
├── Combat/          CombatController, attack/defense systems, hit-pause
├── BossCombat/      Boss attack patterns, AoE warnings, parry indicator
├── Sword/           Flying sword movement, trails, collision, effects
├── Enemy/           Enemy base, Elite, Boss, EnemyManager, animation
├── Animation/       Skeletal blend controller, combat animation manager
├── Collision/       Sphere / Box / Arc colliders, ColliderManager
├── MapFramework/    Terrain, area zones, walls, binary preloader
├── TerrainOBJ/      SkyDome, trees, rocks, shadows, wave objects
├── UI/              Health/energy/boss bars, inventory, score, elements
├── Scene/           Splash, Title, Story, Game, Result scene management
├── imgui/           Dear ImGui (debug)
└── assimp/          Assimp headers
shader/              HLSL source files
asset/               Models (FBX), textures, audio (WAV)
```
