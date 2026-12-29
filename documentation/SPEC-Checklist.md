# SPEC Checklist

This checklist translates `documentation/PROJECT-SCOPE.md` into implementation
work. Items remain unchecked until they are present in the project and verified
by the smallest relevant Unreal Editor or gameplay check.

Status legend: `[ ]` not started, `[~]` in progress, `[x]` complete.

## Phase 0 - Pre-production and technical validation

The active milestone is **Phase 0**. Work proceeds in the order below unless
profiling or a prototype disproves that priority.

### 0.1 Core design and technical architecture

Status: `[x]`

- [x] Document modular ownership boundaries for world, entity, gameplay,
  AI, presentation, and persistence systems.
- [x] Agree the minimum foundation package for the first prototype.
- [x] Define stable asset and package paths for new gameplay folders.
- [x] Define Gameplay Tag namespaces and initial state/capability taxonomy.
- [x] Define data-asset and data-table ownership for tunable values.
- [x] Define save ownership and versioned serialization boundaries.
- [x] Confirm C++/Blueprint responsibility boundaries before adding systems.

Implementation direction:

- Keep simulation state separate from presentation and UI.
- Use Blueprints for orchestration and tuning; use C++ only when a
  content-only project needs stable, performance-sensitive foundations.
- Add data assets or tables for item, NPC, weather, and balance definitions.
- Give persisted entities stable IDs and explicit save ownership.
- Preserve `/Game/ThirdPerson/...` and `/Game/Variant_Combat/...` separation
  unless a system is genuinely shared.

Minimum foundation package:

- One shared movement baseline in `BP_ThirdPersonCharacter`, with
  first-person and third-person presentation layered above it.
- One shared condition-component pattern for the first survival prototype.
- One data-asset or data-table pattern for tunable gameplay values.
- One stable-ID and versioned-save schema for persistent prototype state.
- One lightweight NPC state and utility-decision prototype.
- One weather state profile that can affect lighting and a survival condition.
- One representative environment scenario used by the first performance
  baseline.

Asset paths:

- Shared gameplay foundations use `/Game/DayZ/` unless a system belongs to one
  of the existing gameplay variants.
- Third-person prototype assets use `/Game/ThirdPerson/Survival/`.
- Combat prototype assets use `/Game/Variant_Combat/Survival/`.
- Shared Blueprint interfaces use `/Game/DayZ/Blueprints/Interfaces/`.
- Shared data assets and tables use `/Game/DayZ/Data/`.
- Debug and development-only assets use `/Game/DayZ/Debug/`.

Gameplay Tag namespaces:

- `DayZ.State.*` for transient or persisted condition states.
- `DayZ.Capability.*` for interactions and gameplay abilities.
- `DayZ.Item.*` for item categories and inventory compatibility.
- `DayZ.Damage.*` for damage and injury categories.
- `DayZ.World.*` for weather, time, region, and environmental states.
- `DayZ.NPC.*` for disposition, needs, and perceptual states.

Data ownership:

- Gameplay tuning values belong in data assets or tables rather than copied
  across Blueprints.
- Assets define immutable identities and defaults; actors own runtime state.
- Blueprints may orchestrate systems and tune curves or presentation values.
- C++ is not required to create a prototype unless profiling or stable APIs
  demonstrate a need.

Persistence boundaries:

- Each saveable entity owns only its runtime state and stable ID.
- The world save owns region-level state and entity references.
- Schema versions are explicit and migrations are required before release.
- UI, presentation, navigation caches, and derived values are not persisted.

### 0.2 Target hardware and performance budgets

Status: `[~]`

- [~] Set target minimum and recommended PC specifications.
- [~] Define frame-rate, frame-time, loading, and memory budgets.
- [ ] Record render scalability and streaming performance budgets.
- [ ] Create a representative benchmark scene and baseline capture.
- [ ] Set the high-end reference target to an RTX 5080 / Ryzen 9 7950X3D-class
  PC 32GB DDR5 Ram (or equivalent), and define benchmark resolution and quality settings.
- [ ] Pursue sustained 120 FPS at the reference target while retaining high or
  very-high visual quality.
- [ ] Maintain a stable 60 FPS minimum in demanding representative benchmark
  scenes, with acceptable frame pacing.

Working budget rules until hardware decisions are validated:

- Capture the project before rendering changes; this is the comparison
  baseline, not a quality target.
- Treat sustained 120 FPS as the desired goal and stable 60 FPS as the minimum
  performance floor for demanding representative scenes.
- Record both average frame time and 1%/0.1% low frame time.
- Record map load time, streaming stalls, CPU frame time, GPU frame time,
  texture memory, and process memory.
- Compare performance at the Low, Medium, and High scalability presets.
- Do not declare an item complete until the benchmark scenario and capture
  settings are reproducible.

Required hardware decisions before the budget can be finalized:

- Minimum GPU, CPU, RAM, and storage class.
- Recommended GPU, CPU, RAM, and storage class.
- High-end reference PC class and the resolution/quality settings used to
  validate its performance target.
- Supported operating system and DirectX configuration.
- Target monitor resolution and refresh rate.
- Acceptable loading and streaming thresholds.

### 0.3 First-person and third-person movement

- [x] Validate the existing third-person character as a movement baseline.
- [x] Implement or verify a first-person camera and movement mode.
- [x] Verify context-switching or perspective selection behavior.
- [x] Test basic movement and jumping in both perspectives.
- [x] Test crouching, character collision, and camera collision in both perspectives.
- [ ] Ensure perspective parity for survival and inventory rules.

The prototype starts in third-person. Press **V** or click the **right stick**
to switch perspectives without replacing `BP_ThirdPersonCharacter`. Verified in
Play-in-Editor on `Lvl_ThirdPerson`: default camera, both switch bindings,
first-person look, movement and jumping in both views, and restoration of the
third-person camera.

Crouch prototype: Hold **C** to crouch and release it to stand when there is
headroom. `BP_ThirdPersonCharacter` uses the same movement component in both
views, with a 300 uu/s crouched speed and a 40 uu crouched capsule half-height
(90 uu standing). The first-person camera follows the character's eye height
when crouch starts or ends.

Verified in PIE on `Lvl_ThirdPerson` with a temporary overhang providing 94 uu
of clearance: standing movement was blocked, crouched movement passed beneath
it, and releasing C kept the character crouched until clear in both views.
Also verified third-person spring-arm retraction against a wall, first-person
wall blocking and eye clearance under the overhang, switching views while
crouched, and jumping in both views after standing. No test geometry was saved.

### 0.4 Weapon handling prototype

Status: `[~]`

- [~] Add one readable, distinct firearm handling baseline.
- [~] Prototype recoil, recovery, aim, reload state, and mechanical feedback.
- [x] Expose tunable handling values through data or accessible variables.
- [~] Verify handling is deliberate and clearly diagnosable.

Prototype direction:

- `BP_ThirdPersonCharacter` owns the shared firearm state: magazine size,
  ammunition in the magazine, reserve ammunition, aim/reload state, fire rate,
  reload time, and recoil tuning.
- The prototype uses `IA_Fire`, `IA_Aim`, and `IA_Reload` in
  `Content/ThirdPerson/Input/Actions/`, mapped to mouse/controller inputs by
  `IMC_Default`.
- Fire consumes one round and applies pitch/yaw recoil. Aim and reload are
  distinct input states, and reload transfers only the available rounds needed
  to fill the magazine.
- PIE validation also confirmed the recoil and ammunition variables are exposed
  on the character CDO. Added a tunable `FireInterval` and `IsFireCooldown`
  state to prevent the firearm prototype from accepting fire inputs faster than
  its mechanical cadence.
- Asset validation checked the character, map, and fire/aim/reload input assets:
  5/5 valid, with no warnings or errors. PIE also started the default map and
  reached its warmup state successfully.
- PIE verification reached the Blueprint handlers for fire, aim, and reload.
  The latest Blueprint pass added `LastFireStatus` and `DryFireCount`,
  plus explicit reload/full/magazine-empty status values and a recoil recovery
  step. The Blueprint compiled with warnings treated as errors, and PIE started
  the default map with the revised asset warmup state successfully.
- Live PIE input probes reached the fire, aim, and reload Blueprint handlers.
  Asset validation found 5/5 valid assets with no warnings or errors, and the
  character Blueprint exposes its ammunition, recoil, reload, cooldown,
  recovery, last-fire-status, and dry-fire variables.
- Final live ammo-state, recovery, dry-fire, reload, and diagnostic feedback
  checks remain before this prototype can be marked verified.

### 0.5 Melee timing and hit-detection prototype

Status: `[~]`

- [ ] Prototype wind-up, impact, recovery, and disengagement phases.
- [ ] Validate consistent hit detection and readable attack telegraphs.
- [ ] Verify stamina, foot positioning, and recovery are consequential.
- [ ] Test accessibility-adjusted reaction and damage settings.

Prototype direction:

- The combat variant provides an initial combo/charged melee baseline with
  `BP_CombatCharacter`, `IA_ComboAttack`, `IA_ChargedAttack`,
  `AM_ComboAttack`, `AM_ChargedAttack`, and attack damage notifies.
- Asset validation checked the combat map, character, dummy, both attack
  animations, and both input actions: 7/7 valid, with no warnings or errors.
- Live PIE input probes reached handlers for both combo and charged attacks.
  Wind-up, impact, recovery, disengagement, stamina, hit consistency,
  foot-positioning consequences, and accessibility tuning remain to be
  verified before this prototype can be marked complete.
- Unreal asset validation passed 7/7 combat melee assets with 0 warnings and
  0 errors: the combat character, combat dummy, combat map, both attack
  montages, and both attack input actions.
- Live PIE reached the default combat warmup state, and the character Blueprint
  exposes `Melee Trace Distance`, `Melee Trace Radius`, `Melee Damage`,
  `Melee Knockback Impulse`, `Melee Launch Impulse`, combo timing and section
  variables, charged-loop variables, and attack-state flags.
- The active character graph contains separate combo and charged attack events,
  montage notifies for impact checks, cached-input timing for combo strings,
  a configurable sphere trace for hit detection, damage interface delivery,
  knockback/launch feedback, and camera-shake feedback.
- Added exposed, tunable combat tuning variables for maximum/current stamina,
  combo/charged stamina costs, stamina regeneration, and melee accessibility
  damage scaling. The combat character Blueprint compiled successfully after
  the variables were added and all six variables are present in the asset
  graph.
- Stamina gating, live stamina consumption/regeneration, foot-locking, and
  accessibility reaction scaling still require graph wiring and PIE validation
  before 0.5 can be marked complete.

### 0.6 Survival condition prototype

- [ ] Define grouped condition states rather than an excessive meter stack.
- [ ] Prototype hydration, nutrition, fatigue, temperature, and injury.
- [ ] Surface understandable causes and actionable recovery choices.
- [ ] Persist and restore a representative condition state.

### 0.7 Basic NPC perception and decision prototype

- [ ] Add one nearby NPC with distance-tiered simulation.
- [ ] Prototype sight, sound, danger, and basic need evaluation.
- [ ] Verify decisions are explainable and debuggable.
- [ ] Verify unloaded or distant behavior is reduced rather than disabled
  inconsistently.

### 0.8 Weather and lighting visual test

- [ ] Create one clear weather transition.
- [ ] Verify lighting, sky, shadow, and audio respond coherently.
- [ ] Verify weather changes an observable survival choice.
- [ ] Capture visual and performance baselines.

### 0.9 Save/load architecture spike

Status: `[x]`

- [x] Assign stable IDs to persistent entities.
- [x] Version the serialized prototype schema.
- [x] Save and restore actor state, player conditions, and weather state.
- [x] Test save/load during active AI and world transitions.
- [x] Detect and reject corrupt or unsupported save data safely.

Implemented `/Game/DayZ/Blueprints/BP_DayZSaveGame_Prototype`
as a versioned `SaveGame` Blueprint with a stable player ID, player transform,
map path, world time, weather profile, grouped condition values and causes,
generic actor records, UTC save metadata, and an integrity checksum field.
The prototype CDO uses schema version `1`, Clear weather, the default
third-person map, and neutral grouped condition defaults.

Validated in Unreal Editor 5.9:
- Blueprint asset validation passed `1/1`, with `0` warnings and `0` errors.
- A real local save-slot round trip restored schema `1`, player stable ID,
  map, transform, world time, weather transition, grouped condition values,
  condition causes, and actor/AI records.
- Prototype AI and world-transition records restored during the same round trip.
- An unsupported schema (`999`) was identified and rejected.
- A mismatched prototype integrity checksum was identified and rejected.

### 0.10 Representative environment benchmark

- [ ] Define benchmark route and scenario.
- [ ] Capture CPU, GPU, frame-time, memory, and loading baselines.
- [ ] Evaluate Nanite, Lumen, virtual shadows, and streaming against the target
  budget.
- [ ] Record findings before content expansion.

### 0.11 Starting-mode and save-flow design

- [ ] Define the new-game choice and the rules shared by Survival and City modes.
- [ ] Define Survival's clothing/rag-only starting loadout and session-resume
  behavior while preserving permanent death.
- [ ] Define the Survival menu flow for map selection and saved sessions,
  supporting multiple maps while initially offering one, and associating each
  save with its map.
- [ ] Define the initial large-map shoreline start and the inland progression
  for better loot, gear, vehicles, and opportunities.
- [ ] Define City mode's weapon selection, increased infected population, and
  higher loot availability.

### 0.12 Raw-input and keyboard-binding design

- [ ] Define raw keyboard/mouse input behavior without forced game-imposed
  acceleration or smoothing by default.
- [ ] Define rebinding for every gameplay action, primary and alternate
  bindings, conflict handling, profile persistence, and reset-to-defaults.

## Phase 0 exit criteria

- [ ] Both perspectives are viable.
- [ ] Combat feels deliberate and readable.
- [x] Core simulation can be saved and restored.
- [ ] Starting-mode and save-flow design is validated.
- [ ] Survival map selection and map-specific save/resume behavior are
  validated.
- [ ] Performance risks are understood.
- [ ] A grounded, photorealistic visual quality target is validated.
- [ ] Representative gameplay sustains the target performance on the
  high-end reference PC at documented settings.
- [ ] Raw-input behavior and the customizable keyboard-binding design are
  validated.

## Minimum Viable Product

- [ ] Deliver a highly polished, realistic visual presentation across
  environments, materials, lighting, characters, animation, and effects.
- [ ] Provide raw keyboard/mouse input and fully customizable, persistent
  keyboard bindings for all gameplay actions.
- [ ] New-game flow offers Survival and City modes.
- [ ] Survival starts with only basic clothing and a bandage-use rag; the
  survivor and world can be saved and resumed without enabling resurrection
  after death.
- [ ] Survival's session menu supports multiple maps and map-associated
  saved sessions; initially, one very large map is available.
- [ ] The initial map starts survivors on the shoreline, with better loot,
  gear, vehicles, and opportunities increasingly available inland.
- [ ] City mode starts in an urban environment with a player-chosen weapon,
  substantially more infected, and more common loot than Survival mode.
- [ ] Explorable, contiguous survival region.
- [ ] First-person and third-person gameplay.
- [ ] Hydration, nutrition, fatigue, temperature, and injury.
- [ ] Credible firearm handling and consequential melee combat.
- [ ] Infected with sensory and group behavior.
- [ ] Wildlife with basic ecological behavior.
- [ ] Human NPC needs, dispositions, and meaningful interaction.
- [ ] One usable companion system.
- [ ] Basic reputation and memory consequences.
- [ ] Dynamic day/night and impactful weather.
- [ ] Shelter, storage, scavenging, and basic crafting/repair.
- [ ] Persistent world state.
- [ ] Permanent survivor death and new-survivor selection.
- [ ] Stable save/load and acceptable performance.

## Pre-production decisions required

- [ ] Setting and region.
- [ ] Infection model.
- [ ] World scale.
- [ ] Survivor creation.
- [ ] Death continuity.
- [ ] Save policy.
- [ ] Difficulty model.
- [ ] Narrative structure.
- [ ] Vehicle scope.
- [ ] Target hardware.
- [ ] Content scale.
- [ ] Production constraints.
