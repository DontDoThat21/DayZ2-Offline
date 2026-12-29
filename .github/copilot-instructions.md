# Project tracking

Consult this file before responding to every prompt about this repository,
even when the prompt does not explicitly mention it.

- [`PROJECT-SCOPE.md`](../documentation/PROJECT-SCOPE.md) is the source of truth
  for the product vision and what still needs to be added or worked on. Update
  it when requirements or priorities change; do not use it as a completion log.
- [`SPEC-Checklist.md`](../documentation/SPEC-Checklist.md) tracks implementation
  progress against the scope. Check it before choosing the next task. Mark an
  item complete only after it is implemented or documented as required and
  verified; leave unfinished or unverified work unchecked or in progress.

# Repository context

This is a content-only Unreal Engine 5.9 project. Its primary implementation is in
`.uasset`/`.umap` Blueprint content; there is no `Source/` directory, C++ module, package
manifest, test runner, or lint configuration in the repository.

Open `DayZ2Offline.uproject` with Unreal Engine 5.9. Do not edit `.uasset`, `.umap`, or
binary-cached files with text tools. Make asset and Blueprint changes in the Unreal Editor
and keep the external/unmanaged asset folders below.

## Build and run

Launch the project directly from the repository root:

```powershell
& "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" `
  "$PWD\DayZ2Offline.uproject"
```

If the engine is installed in a custom location, use that installation's
`UnrealEditor.exe`. The editor executable can also open a specific map:

```powershell
& "<UE_ROOT>\Engine\Binaries\Win64\UnrealEditor.exe" `
  "$PWD\DayZ2Offline.uproject" `
  "/Game/ThirdPerson/Lvl_ThirdPerson"
```

There is no checked-in build script. For a local Windows development package, use the
engine's `RunUAT.bat`:

```powershell
& "<UE_ROOT>\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
  -project="$PWD\DayZ2Offline.uproject" `
  -platform=Win64 `
  -clientconfig=Development `
  -build -cook -stage -pak -package
```

No repository test or lint command is defined. Automation tests, if added later, can be
run through the editor commandlet. The editor supports filtered Automation tests, for
example:

```powershell
& "<UE_ROOT>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "$PWD\DayZ2Offline.uproject" `
  -run=Automation `
  -Unattended -NullRHI -NoSound `
  -TestFilter="<TestName>"
```

Use the exact Automation filter shown by **Tools > Test Automation** in the Editor. Remove
`-TestFilter` to run the full Automation suite when that suite is available.

## Architecture

- `DayZ2Offline.uproject` identifies Unreal Engine 5.9 and enables
  `ModelingToolsEditorMode`, `GameplayStateTree`, `ControlRig`, and `FullBodyIK`.
- `Content/ThirdPerson/` is the default game area. `DefaultEngine.ini` starts both the editor
  and game with `Content/ThirdPerson/Lvl_ThirdPerson.umap` and
  `BP_ThirdPersonGameMode`.
- `Content/Variant_Combat/` is a separate combat variant: it contains its own level,
  character/controller/game-mode Blueprints, AI State Trees and Environment Queries,
  combat input actions, UI, materials, and effects.
- `Content/Characters/Mannequins/` provides shared skeletal meshes, animation, rigs,
  materials, and textures for the template characters.
- `Content/Input/` contains the base Enhanced Input actions and mapping contexts. The combat
  variant has equivalent assets under `Content/Variant_Combat/Input/`.
- `Content/LevelPrototyping/` contains reusable prototype meshes, materials, and interactive
  Blueprint examples such as doors, jump pads, and targets.
- `Config/` is the source of project-level engine, input, game, and editor behavior.
  Windows settings select DirectX 12 and shader model 6; renderer settings enable Lumen,
  Virtual Shadow Maps, and ray tracing. Do not duplicate these settings in Blueprints or
  per-level assets unless the change is intentionally local.
- `Content/__ExternalActors__/` is Unreal Editor one-file-per-actor world partition data.
  It is generated as part of map storage and should not be renamed or edited outside the
  Editor.

## Asset conventions

- Keep asset names and the existing prefixes: `BP_` for Blueprints, `IA_` for Enhanced Input
  actions, `IMC_` for mapping contexts, `ABP_` for animation Blueprints, `AN/AM` for notify,
  montage, and animation assets, `BPI_` for interfaces, `SM_/SK_/SKM_` for mesh assets,
  `MI_/M_` for materials and instances, and `ST_` for State Trees.
- Keep new assets grouped with the gameplay variant or feature they belong to. The third-person
  template and combat variant already use separate `/Game/ThirdPerson/...` and
  `/Game/Variant_Combat/...` trees.
- Use `/Game/...` paths consistently; the project currently has stale third-person template
  references in some editor-only settings, but `DefaultEngine.ini` is the runtime source of
  truth for startup map and game mode.
- Enhanced Input is enabled by `DefaultInput.ini`. Character or combat actions should be
  implemented through the existing action/mapping-context pattern rather than adding legacy
  bindings unless explicitly required.
- Gameplay State Tree is enabled for the combat AI. Keep combat decisions in State Trees,
  tasks, conditions, Environment Queries, and their supporting Blueprints under
  `Content/Variant_Combat/`.
- Preserve related assets together when renaming or moving them in the Editor. Check redirectors
  and references before deleting Blueprints, maps, animation assets, or input actions.
- Two-player split-screen is enabled in `DefaultEngine.ini`; avoid assumptions of a single
  local viewport when changing player controllers or cameras.

## Generated and local state

Do not commit `Binaries/`, `DerivedDataCache/`, `Intermediate/`, or `Saved/`; these are excluded
by `.gitignore`. In particular, `Saved/Crashes/`, `Saved/Logs/`, editor autosaves, shader
caches, and per-machine editor settings are generated state, not source files.
