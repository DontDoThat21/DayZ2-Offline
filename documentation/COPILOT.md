# Copilot Project Guide

## Project summary

DayZ2Offline is a content-only Unreal Engine 5.9 project for a single-player
first-person/third-person survival simulation. The implementation is primarily
in Unreal Blueprint, `.uasset`, and `.umap` assets.

Read `PROJECT-SCOPE.md` for product vision and requirements. Read
`SPEC-Checklist.md` for implementation status and the active Phase 0 work.

## Source ownership

- Make gameplay and asset changes in the Unreal Editor.
- Do not edit `.uasset`, `.umap`, or cached binary files with text tools.
- Keep new gameplay assets under `/Game/ThirdPerson/...` or
  `/Game/Variant_Combat/...`, using the existing feature grouping.
- Use existing asset prefixes:
  - `BP_` for Blueprints
  - `IA_` for Enhanced Input actions
  - `IMC_` for input mapping contexts
  - `ABP_` for animation Blueprints
  - `AN_` and `AM_` for animation notifies and montages
  - `BPI_` for interfaces
  - `SM_`, `SK_`, and `SKM_` for meshes
  - `MI_` and `M_` for materials
  - `ST_` for State Trees

## Repository constraints

- There is no `Source/` directory, C++ module, package manifest, test runner,
  or lint configuration.
- Preserve `Config/DefaultEngine.ini` as the runtime source of truth for startup
  maps and the default game mode.
- Enhanced Input is enabled by `Config/DefaultInput.ini`.
- `Content/__ExternalActors__/` is generated world-partition data and must not
  be renamed or edited outside the Unreal Editor.
- Do not commit `Binaries/`, `DerivedDataCache/`, `Intermediate/`, or `Saved/`.
- Preserve split-screen-compatible implementations; the project enables
  two-player split-screen.

## Technical direction

- Keep world, entity, gameplay, AI, presentation, and persistence state in
  separate conceptual layers.
- Prefer data-driven tuning for items, NPCs, weather, and balance values.
- Use Gameplay Tags or an equivalent consistent tagging strategy.
- Use Blueprints for orchestration and content authoring.
- Use C++ for stable, performance-sensitive foundations only when the project
  has a real need and a module can be added safely.
- Give persistent entities stable IDs and explicit save ownership.
- Use versioned serialization schemas and migration-compatible save boundaries.
- Use tiered NPC and simulation updates based on distance and relevance.
- Keep save/load behavior deterministic enough to reproduce and debug.

## Development workflow

1. Read `PROJECT-SCOPE.md` and the relevant section of `SPEC-Checklist.md`.
2. For open-ended requests such as "continue development", follow **Foundation
   priorities** below. Checklist numbers are references, not execution order.
3. Make the smallest implementation that validates a specific foundation
   question.
4. Update `SPEC-Checklist.md` status and validation evidence after meaningful
   progress.
5. Use the Unreal Editor for asset and Blueprint validation.
6. Verify the smallest relevant PIE, render, automation, or save/load behavior
   before marking an item complete.
7. Do not mark implementation complete solely because a file or asset exists.

## Unreal Editor

Open the project from the repository root:

```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" `
  "$PWD\DayZ2Offline.uproject"
```

If needed, open the default map directly:

```powershell
& "<UE_ROOT>\Engine\Binaries\Win64\UnrealEditor.exe" `
  "$PWD\DayZ2Offline.uproject" `
  "/Game/ThirdPerson/Lvl_ThirdPerson"
```

## Foundation priorities

The active milestone is **Phase 0 - Pre-production and technical validation**.
Choose the first unfinished, unblocked playable feature in this order:

1. **World (0.14):** build a playable shoreline spawn and a traversable route
   inland with terrain, landmarks, collision and working world streaming.
2. **Survival (0.6):** implement conditions, recovery and persistence.
3. **Environment (0.8):** implement day/night, weather and exposure.
4. **Living world (0.7):** populate the route with wildlife, infected and human NPCs.

Implement movement, combat, input and save/load dependencies as needed. If
blocked, report the blocker and choose another playable feature, not tooling.
Verify the change in Unreal; for example, spawn on the shore and walk inland
without gaps in collision or missing terrain.

**Defer benchmarking (0.2, 0.10) until the readiness criteria in
`PROJECT-SCOPE.md` section 22.5 are met.** Do not select template captures,
benchmark tooling, hardware budgets or speculative optimization as fallback
work. An explicit user request overrides this default. A reproducible issue
blocking play may be profiled narrowly to fix it. Normal functional checks
remain required.

Do not expand content or add interconnected systems before the relevant prototype
has a clear acceptance check and its risks are understood.
