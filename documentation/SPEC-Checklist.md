# SPEC Checklist

This checklist translates `documentation/PROJECT-SCOPE.md` into implementation
work. Items remain unchecked until they are present in the project and verified
by the smallest relevant Unreal Editor or gameplay check.

Status legend: `[ ]` not started, `[~]` in progress, `[x]` complete.

## Phase 0 - Pre-production and technical validation

The active milestone is **Phase 0**. Section numbers identify work, not
priority. The current playable target is **open-ended survival on Breakwater
Coast** in 0.14, not a mandatory relay mission. Prioritize credible models,
weapons, audio, environments and survival gameplay. Implement dependencies as
needed; do not wait for hardware decisions.

**Deferred: 0.2, 0.10 and performance captures in 0.8.** Before selecting
these, verify the playable route meets `PROJECT-SCOPE.md` section 22.5 and
record the map, route and active systems here. Until then, skip benchmark
runs, tooling and optimization unless explicitly requested. Targeted
diagnosis of a reproducible gameplay blocker is not a benchmark task.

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

### 0.2 Target hardware and performance budgets (deferred)

Status: `[~]`

- [~] Set target minimum and recommended PC specifications.
- [~] Define frame-rate, frame-time, loading, and memory budgets.
- [x] Record render scalability and streaming performance budgets.
- [x] Automate and verify the existing combat arena comparison baseline.
- [ ] Capture a baseline on the representative Survival route once ready.
- [x] Set the high-end reference target to an RTX 5080 / Ryzen 9 7950X3D-class
  PC with 32 GB DDR5 (or equivalent), and define benchmark resolution and quality settings.
- [ ] Pursue sustained 120 FPS at the reference target while retaining high or
  very-high visual quality.
- [ ] Maintain a stable 60 FPS minimum in demanding representative benchmark
  scenes, with acceptable frame pacing.

Budget rules after benchmark readiness:

- Capture the representative route before performance tuning, not before
  building the environment.
- Treat sustained 120 FPS as the desired goal and stable 60 FPS as the minimum
  performance floor for demanding representative scenes.
- Record both average frame time and 1%/0.1% low frame time.
- Record map load time, streaming stalls, CPU frame time, GPU frame time,
  texture memory, and process memory.
- Compare performance at the Low, Medium, and High scalability presets.
- Do not declare an item complete until the benchmark scenario and capture
  settings are reproducible.

**Historical arena control only.** Not a development prerequisite or a
required check. If explicitly requested, run from the repository root with Python 3.11
and UE 5.9, substituting the local editor path. Leave the game window visible
and do not supply player input. Use the same background load for comparisons.

```powershell
python Tools\benchmark.py --editor "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" --check
```

The runner launches one standalone Development `-game` process per preset.
Use `--preset High` for one pass. Each run prints its `Saved\Benchmarks`
directory. `--analyze <run-directory>` replaces `--editor <path>` to rebuild
the per-preset `report.json` from `game.log` and `frames.csv`. Keep raw files
local: they include machine identifiers and paths. Invalid captures fail;
`--check` also returns nonzero for budget misses after all requested passes.

Reference: 2560 x 1440 windowed, 100% screen percentage, DX12 SM6, TSR,
dynamic resolution and VSync off, uncapped, no frame generation. All eleven
non-resolution scalability groups are set and read back as 0/1/2, not left
to editor defaults. The project renderer and startup map are unchanged.

| Arena regression limit | Low | Medium | High (reference) |
| --- | ---: | ---: | ---: |
| Streamed mip ceiling (MiB) | 400 | 600 | 800 |
| Lumen GI / reflections allowed | no / no | yes / no | yes / yes |
| Shadow quality (`r.ShadowQuality`) | 0 | 3 | 5 |

For **each view** at each preset, target mean <= 8.33 ms, slowest 1% mean
<= 11.11 ms, slowest 0.1% mean <= 16.67 ms and no frame over 33.33 ms
(exact 120/90/60/30 FPS intervals). Limit peak process physical usage to
4096 MiB, streamed wanted + cached mips to the effective pool, and game-thread
render-asset waits and async loading flushes to 2 ms each. Allow 2 s for
`LoadMap` with warm caches, excluding engine startup. These are regression
limits for this small map, not production memory or open-world loading limits.

Required hardware decisions before the budget can be finalized:

- Minimum GPU, CPU, RAM, and storage class.
- Recommended GPU, CPU, RAM, and storage class.
- Supported operating system and DirectX configuration.
- Shipping monitor targets and acceptable open-world load/streaming thresholds.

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
- [ ] Give each melee weapon type a distinct, recognizable animation and
  handling style.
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

- [x] Group hydration and fatigue in one survival panel with condition
  warnings and contextual recovery prompts.
- [x] Prototype hydration and fatigue on the existing Breakwater Coast route.
  Walking drains hydration and builds fatigue; both can reduce travel pace.
- [x] Surface travel exertion and actionable recovery at Tide Station. Use
  **E** / **D-pad Up** to drink from the test tank and **T** / **D-pad Down**
  to start an eight-second sheltered rest. Moving interrupts rest.
- [x] Save with **K** / **D-pad Left** and load with **L** / **D-pad Right**.
  The existing SaveGame prototype restores hydration, fatigue, wetness, and
  optional nutrition, not player position.
- [x] Prototype food energy and a lootable ration, including keyboard and
  controller consumption and a hunger warning.
- [ ] Prototype temperature and injury. Full sleep and water quality are
  also outside this playable slice.
- [x] Implement and verify stamina that drains only while running, with a
  readable UI and recovery when not running.

Travel balance: `BP_SurvivalConditions` now defaults to 2 hydration lost
and 4 fatigue gained per kilometer, before the existing exposure multiplier.
The new `TravelHydrationPerKilometer` and `TravelFatiguePerKilometer`
variables control these rates; the older per-meter variables are retained
for compatibility but no longer drive travel. Direct Blueprint function
checks covered a stationary update, one kilometer, and value clamping. In
Coast PIE, holding forward traveled about 23 m and decreased hydration by
0.047; fatigue increased by 0.163 with exposure active. An end-to-end Coast
playtest of this balance is still needed.

**Sprint stamina:** Hold **Left Shift / L3** while moving on the ground to
run at 1.4 times the current travel pace. Stamina drains at 5 points per
second while running and recovers at up to 10 per second otherwise. It is separate
from long-term fatigue and is not included in the condition-only save.
Standing, walking, and crouched movement do not drain it. On exhaustion, the
player must release the run control before sprinting again; the survival panel
shows the current value and that instruction.

**PIE verification:** Standing with run held, walking, and crouched movement
left stamina unchanged; keyboard and gamepad sprint drained it, and stopping
recovered it. A forced exhaustion check confirmed sprint remains locked while
the control is held and unlocks after release. The stamina readout and
exhaustion instruction were visible, and sprint also worked in first person.
The six related assets validated without warnings or errors.

**Nutrition prototype:** Food energy starts at 85/100 and falls by 2.16
points per hour at normal game speed. Supply cases award rations, consumed
with **3 / Back** for up to 25 points. Food energy is included in condition
saves; older saves without it retain the current value, and out-of-range values
are rejected. Below 30 food energy or hydration, stamina recovery gradually
decreases to half speed at zero. Only the worse penalty applies, and stamina
still drains only while sprinting. The condition warnings explain the effects.
Headless checks verified decay, clamping, save/load, old-save compatibility,
invalid-value rejection, and loading the Coast map after a normal editor
rebuild. Positioned, slowed PIE checks verified two case
pickups, eating with each binding, the food-energy display and hunger warning,
and preserving a ration at exactly full energy before consuming it later.
The exact-full check temporarily disabled condition ticking. Further PIE
checks measured recovery of 10 points/second at normal food and hydration,
about 7.5 at 15 food or hydration, and 5 when both were zero; idle and walking
both recovered stamina. Drinking at Tide Station restored hydration from 0
to 34 and recovery to 10 points/second. The two changed Blueprints validated
without warnings or errors.
Rations and bottled water are retained whenever their rounded HUD value is
100, with a full-condition message. A slowed PIE check with condition ticking
disabled verified retention at 99.7 and 99.5, the two HUD messages, and
consumption at 99.488. This C++ change was tested with Live Coding and still
needs a normal project editor build after the current editor session closes.
Ration inventory is not persisted, and this prototype does not implement full
nutrition.

**Earlier PIE verification (before the travel rebalance):** Walking from Drift Beach to Tide Station lowered
hydration from 65 to about 58, raised fatigue from 41 to about 51, and slowed
walking from 600 to about 583 cm/s. The HUD showed both warnings at arrival.
Drinking added 34 hydration; movement canceled rest without a reward, and
uninterrupted rest removed 32 fatigue. After walking out of recovery range,
loading restored both saved values and causes exactly. A fresh PIE session
restored the same save, and an out-of-range fatigue value was rejected without
changing either condition.

### 0.7 Basic NPC perception and decision prototype

Status: `[x]` (prototype only)

- [x] Add one nearby NPC with distance-tiered simulation.
- [x] Prototype sight, sound, danger, and basic need evaluation.
- [x] Verify decisions are explainable and debuggable.
- [x] Verify unloaded or distant behavior is reduced rather than disabled
  inconsistently.

**Survivor prototype:** "Mara" (`/Game/ThirdPerson/Survival/NPC/BP_CoastSurvivorNPC`)
lives at Tide Station on `Lvl_SurvivalCoast`. She picks the highest-scoring of
Patrol, Drink, Rest, Investigate, Watch and Flee.

- **Sight:** 30 m, 70 degrees either side of forward, shorter against a crouched
  player; a clear line within 3 m is always noticed.
- **Hearing:** footstep range grows with speed and crouching shortens it;
  gunshots carry 150 m. Blocked line of sight reduces both.
- **Danger:** an aimed weapon, a gunshot or a close rush raises alarm, which decays.
- **Needs:** thirst and fatigue; rain sends her under the station roof.
- **Tiers:** Near (under 40 m) thinks every 0.2 s, Mid every 1 s, and Far
  (beyond 120 m) every 4 s with straight-line abstract movement.
- **Debugging:** within 45 m the prototype diagnostic HUD (**F9** on the
  Coast) shows tier, action, reason, needs, alarm and all scores. Action and
  tier changes are logged with the `[NPC]` prefix.

**PIE verification (UE 5.9):** patrol, rain shelter, drinking, resting, frontal
sight, being unnoticed from behind, fleeing an aimed weapon and a gunshot,
standing footsteps versus crouch-walking, and pathing around the station wall.
Far-tier needs kept updating while the terrain under her was unloaded, and she
returned to walking on the ground when the player came back.

**Limitations:** NPC state is not saved. There is one NPC, with no dialogue,
combat or damage. Navigation only covers about 120 x 100 m around the station.
Far movement ignores obstacles. Performance has not been measured.

### 0.8 Weather and lighting visual test

- [ ] Create one clear weather transition.
- [ ] Validate a true-to-life dawn, morning, daytime, evening, dusk, and night
  cycle, including plausible sun, sky, lighting, shadows, and seasonal daylight.
- [ ] Verify lighting, sky, shadow, and audio respond coherently.
- [x] Verify weather changes an observable survival choice. On Breakwater
  Coast, waiting under the Tide Station roof avoids wet-and-cold fatigue that
  pressing on toward the relay incurs.
- [ ] Verify the visual transition in gameplay.
- [ ] Capture performance only after section 22.5 readiness.

**Rain-and-wind prototype:** A squall starts 12 seconds into each session and
lasts 90 seconds. Overhead collision counts as cover and dries the player. At
35 wetness or more, travel fatigue is multiplied by 1.75, or by 2.5 on the
exposed ridge (currently any uncovered position at X 20000 or beyond) during
the squall. The prototype diagnostic HUD shows the countdown, exposure,
wetness, and multiplier.
Tunables are under **Exposure|Tuning** on `BP_SurvivalConditions`. Wetness is
saved; the squall clock is not. Temperature is not simulated.

The Coast run now fades in a darker, desaturated post-process grade during the
squall and fades it out afterward. An accelerated PIE check verified the
transition at the beginning and end, including a four-second tuned squall;
viewport captures showed the graded and clear views. This is a visual cue,
not actual rainfall: precipitation, changing sky and physical lighting,
and weather audio are still missing. The C++ change was checked with Live
Coding and an isolated Development editor build; the project itself still
requires an editor build after the current session closes.

**PIE verification (scripted movement input):** Waiting under the roof until
the squall ended, then walking the ridge, added about 14 fatigue from X 20000
to 34900 with wetness at 0. Pressing on reached 100 wetness and added about 30
fatigue from X 20000 to 32500 (about 12 over that distance after waiting), and
travel pace fell to about 407 cm/s. Saved wetness restored, an out-of-range
value was rejected, and a save without wetness loaded as dry.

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

### 0.10 Representative environment benchmark (deferred)

The completed arena checks below are historical controls, not progress
toward validating Survival performance. Do not repeat them by default.

- [x] Define the repeatable combat arena control route and scenario.
- [x] Capture CPU, GPU, frame-time, memory, and loading baselines for the control.
- [ ] Repeat in a representative environment with traversal, weather and AI.
- [ ] Evaluate Nanite, Lumen, virtual shadows, and streaming against the target
  budget.
- [x] Record control findings before content expansion.

`Tools\benchmark.py` visits the approach, west crates, overhead view and
east reverse view of `/Game/Variant_Combat/Lvl_Combat` in ghost mode.
It warms all four views, then measures CSV frames 1200-5999 inclusive
(1200 per view, including cuts). It checks scheduled events and actual pawn
positions. Frame counts, not wall-clock durations, are fixed. FPS is the
reciprocal of mean frame time; lows invert the mean of the slowest 48 and
5 frames respectively, rounding sample counts up.

2026-12-29: two complete passes, UE 5.9.0 CL 61469031, Windows 11,
RTX 5080 driver 621.14, Ryzen 9 7950X3D, **64 GiB** DDR5-6000 rather than
the 32 GB target, project on SATA SSD. Second pass below; CPU columns are
game/render/RHI thread means in ms and overlap, not additive.

| Preset | FPS | Mean ms | 1% / 0.1% ms | CPU ms | GPU ms | Load s | Process peak MiB | Streamed / non-streamed mip peaks MiB | Max stream wait ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Low | 390.2 | 2.56 | 3.79 / 4.93 | 1.08 / 2.56 / 1.03 | 1.96 | 0.967 | 3180 | 9.58 / 54.16 | 0.129 |
| Medium | 243.5 | 4.11 | 5.60 / 6.33 | 1.31 / 4.10 / 1.81 | 3.28 | 0.963 | 3298 | 16.22 / 60.91 | 0.063 |
| High | 191.7 | 5.22 | 7.07 / 8.04 | 1.40 / 5.21 / 1.98 | 4.62 | 0.957 | 3371 | 16.22 / 54.16 | 0.064 |

First pass: 352.5 / 230.1 / 192.3 FPS. Both passes met all arena limits;
no measured frame exceeded 16.67 ms. Low varied substantially more than
High, so repeat comparisons before attributing small gains to changes.
Map loading precedes quality overrides; load times are not preset effects.
Nanite and virtual shadows were enabled globally, but enablement does not
prove asset usage. The whole preset changes together, so these results
cannot isolate Lumen or shadow costs. The arena does not stress streaming,
crowds, dense settlements or weather and cannot establish the gameplay floor.

### 0.11 Starting-mode and save-flow design

- [ ] Define the new-game choice and the rules shared by Survival and City modes.
- [ ] Define Survival's clothing/rag-only starting loadout and session-resume
  behavior while preserving permanent death.
- [ ] Define the Survival menu flow for map selection and saved sessions,
  supporting multiple maps while initially offering one, and associating each
  save with its map.
- [ ] Define the initial large-map shoreline start and the inland progression
  for better loot, gear, vehicles, and opportunities.
- [ ] Define Survival's scarce, difficult loot baseline, comparable in overall
  challenge to DayZ, while keeping City mode substantially more abundant.
- [ ] Define City mode's weapon selection, increased infected population, and
  higher loot availability.

### 0.12 Raw-input and keyboard-binding design

- [ ] Define raw keyboard/mouse input behavior without forced game-imposed
  acceleration or smoothing by default.
- [ ] Define rebinding for every gameplay action, primary and alternate
  bindings, conflict handling, profile persistence, and reset-to-defaults.

### 0.13 Vehicle roster and availability design

- [ ] Plan phased support for bicycles, cars, planes, helicopters, trucks,
  motorcycles, dirt bikes, and other region-appropriate vehicles.
- [ ] Define rare world availability and condition distributions in which most
  vehicles need work, but some are serviceable.

### 0.14 Initial Survival map design

- [x] Build and verify the first playable segment in PIE: spawn on the
  shoreline, walk inland to a landmark, then return across a streaming
  boundary without missing terrain, collision gaps or a level change.
- [ ] Set the map's geographic inspiration, climate, dimensions, and target
  traversal times.
- [ ] Block out the shoreline arrival belt, coastal settlements, rural/
  wilderness interior, regional hubs, and high-value inland locations.
- [ ] Create believable US-style residential streets, houses with furnished
  interiors, towns, cities, businesses and supporting infrastructure.
- [ ] Begin on outbreak day and simulate infection spreading, an initially
  active military response gradually losing control, and corresponding
  changes in civilian activity and public services.
- [ ] Implement early grid power and later outages, plus fueled generators
  that power local lighting and appliances.
- [ ] Add searchable refrigerators and freezers, perishable food, and
  temperature- and power-dependent spoilage.
- [ ] Place major points of interest and tune loot, supplies, infected, wildlife,
  human groups, and shelter opportunities by region.
- [ ] Connect multiple coast-to-interior corridors with roads, trails, crossings,
  landmarks, bottlenecks, and viable alternate routes.
- [ ] Design valid shoreline spawn areas that avoid unavoidable immediate
  threats and do not guarantee stocked starting locations.
- [ ] Fit vehicle routes and infrastructure to the setting, including service
  roads and plausible airstrips or landing areas where appropriate.
- [ ] Validate time/weather effects, route viability, map scale, loot scarcity
  and functional streaming in the blockout. Defer performance to 0.10.

**Playable slice: Breakwater Coast.** Open
`/Game/ThirdPerson/Survival/World/Lvl_SurvivalCoast` and choose **Default
Player Start** for PIE. From Tide Station, follow the gravel service road past
Alder Junction to the Breakwater Relay tower. On the way
back, take the signed Ridge Loop north of the service road; it rejoins the
road near Alder Junction. The relay is about 1 km from the station by road.
The game defaults to the Coast; the editor startup map remains the template.

An original Blender-made wheeled refuse bin is placed near Tide Station as a
non-lootable environment prop. Its editable source and generation script are in
`SourceAssets/Environment/SM_WheelieBin.blend` and
`Tools/Modeling/make_wheelie_bin.py`. Isolated PIE verified its scale, placement
and blocking collision. It is currently spawned at runtime rather than stored
as a World Partition actor; additional environmental detail is still required.

An early residential shell near Tide Station is generated with
`Tools/Modeling/make_coast_house.py`; its editable Blender file and source
textures are under `SourceAssets/Environment/CoastHouse/`. Siding uses
[WoodSiding009](https://ambientcg.com/view?id=WoodSiding009) and roof shingles
use [RoofingTiles003](https://ambientcg.com/view?id=RoofingTiles003), both
ambientCG CC0 materials. Isolated PIE verified entry by the player and blocking
wall, floor and roof collision. During a squall the player accumulated wetness
outside and dried under the roof, using the existing cover prototype. The
fixed-open door, unglazed windows, cabinets and table are scenery. The
refrigerator can be searched once with **F / Y** for one ration; the searched
state and ration persist in the existing Tide Station checkpoint. Isolated
tests verified that a wall blocks interaction, repeat searches grant nothing,
and an older checkpoint still loads. A warm, shadow-casting ceiling light
brightens the interior; offscreen PIE compared it on and off and confirmed
that refrigerator interaction still works. It is always on as a temporary
outbreak-day approximation, not a grid, switch or generator simulation. The
refrigerator has no door interaction, power, refrigeration or spoilage
simulation. There is no general persistence for the house. It is a single
runtime-spawned prototype, not a finished neighborhood.

To regenerate the house's editable file, FBX, baked base color and preview:

```powershell
& "<BLENDER_ROOT>\blender.exe" --background --disable-autoexec `
  --python "$PWD\Tools\Modeling\make_coast_house.py" -- `
  --siding "$PWD\SourceAssets\Environment\CoastHouse\WoodSiding009_1K-JPG_Color.jpg" `
  --roof "$PWD\SourceAssets\Environment\CoastHouse\RoofingTiles003_1K-JPG_Color.jpg" `
  --output "<EXPORT_DIRECTORY>"
```

**Streetlight asset in progress:** `Tools/Modeling/make_streetlight.py` generates
the editable `SourceAssets/Environment/Streetlight/SM_Streetlight.blend`, FBX
and baked texture. The imported asset under
`/Game/ThirdPerson/Survival/Props/Streetlight` was tested in an isolated
placement with a downward light and player collision, but is not yet placed or
cooked in the playable build. Grid power and outage behavior remain unfinished.

**Prototype rifle presentation:** `/Game/ThirdPerson/Survival/Weapons/AKM/SM_AKM`
is adapted from LonesomeDucky's
[Weathered AKM Rifle](https://opengameart.org/content/weathered-akm-rifle)
(CC0 1.0). The original editable Blender file is
`SourceAssets/Weapons/AKM/akm54.blend`; `Tools/Modeling/prepare_akm.py`
exports a grip-centered FBX and 2K textures. For example:

```powershell
& "<BLENDER_ROOT>\blender.exe" --background --disable-autoexec `
  "$PWD\SourceAssets\Weapons\AKM\akm54.blend" `
  --python "$PWD\Tools\Modeling\prepare_akm.py" -- --output "<EXPORT_DIRECTORY>"
```

The Unreal material uses the exported base-color, normal, roughness, and
metallic textures; the normal texture has its green channel flipped. A
rifle-pose animation Blueprint attaches the model to the survivor's hand in
third person. A separate owner-only model follows the camera in first person.
Isolated PIE checked both views, looking up, firing, reloading and crouching.
An accepted shot gives the first-person model a brief visual kick, which
returns to rest; empty-magazine input does not. This does not change aim or
ballistics. The first-person model has no hands, and physical recoil, firing
and reload animations, aim-down-sights, collision against nearby walls,
handling and full gameplay balance are unfinished. The existing Blueprint
still owns firing and reloads; the model is presentation, not a separate
inventory weapon.

**Breakwater survival prototype** (`Source/DayZ2Offline/RelayRun.cpp`): build the
`DayZ2OfflineEditor` Development target before opening the project. The
runtime module uses the existing survivor, firearm and condition Blueprints.
K/L still save and load conditions only.

The Coast opens on a prototype menu showing the only available map. Use the
mouse or **Enter / Start** for New Game, **C / X** for Continue,
**Delete / Back** for Discard, or **Escape / B** to quit. Use **Q / E**,
**D-pad Left / Right**, or the selector arrows to choose a saved run.
Multiple maps and richer session management remain part of 0.11. Offscreen PIE
verified injected New Game, Continue and two-step Discard actions at the
menu's mouse positions.
An offscreen packaged screenshot confirmed the menu renders; physical mouse
interaction and packaged input still need testing.
Rebuild the Development target after closing the editor.

During a run, **Escape / B** pauses and resumes; **Enter / Start** also
resumes. From pause, **C / X** twice abandons the current run and returns to
the entry screen; resuming cancels that confirmation. Unsaved progress is
lost, so save at the station first. Isolated PIE verified the paused clock,
keyboard and controller resume, confirmation cancellation and return to menu.

**Experimental station checkpoint:** While grounded within 6 m of Tide Station,
press **F5** or hold **Start** for 1.5 seconds to save and exit the run;
the area must finish streaming first.
From the entry screen, **C / X** resumes the selected run, and **Delete / Back**
twice discards it. Each new run has its own checkpoint slot; older single-slot
checkpoints remain selectable. Resume consumes that checkpoint: if the resumed run
crashes or is stopped before saving again, it cannot be resumed again.
Death also prevents resume. Unknown or invalid saves cannot be overwritten
or discarded by this system.

An isolated Development build and checkpoint schema/store automation passed.
Isolated PIE also saved two independent runs, selected and resumed the second,
and discarded only the selected run after confirmation. A checkpoint using the
older single-slot name was resumed and re-saved in an isolated profile.
Isolated PIE verified station saving, refusal away from the station, resume,
re-saving, single-use resume, death and two-step discard. A searched case,
its ammunition and ration, consumed water and hydration, and an active
squall continued across the checkpoint. An infected moved away from its home
retained its position after streaming out and back in, both within a run and
across a checkpoint. Controller checks verified that holding Start saves at the
station, a short press does not, and holding Start to begin a run does not
immediately save it. This is not full-world persistence: infected health and
alert restoration, all inventory/condition combinations, streaming edge cases,
power-loss durability and packaged gameplay still need broader testing.

- [x] Ten infected, sight and sound, pursuit, gunfire, health and death.
- [x] Search orange cases with **F / Y**. Fire with **left mouse / right
  trigger**, reload with **R / X**, use water with **1 / LB** and bandages
  with **2 / RB**.
- [x] Survive without a mandatory relay objective or victory condition.
  **Enter / Start** restarts after death.
- [x] Road depots, barricades and dynamic navigation to the relay.
- [x] Sound, hit feedback, animated infected and packaged Windows gameplay.

Weapon inputs use the survivor's existing firing and reload graph. Isolated
PIE verified mouse and controller fire, keyboard and controller reload, no
shot while paused, and saving and resuming a reloaded magazine above eight
rounds. The checkpoint validator accepts the existing 30-round Blueprint
capacity while still checking available ammunition; existing saves remain
compatible. Physical mouse menu activation and packaged inputs need testing.

The Coast uses a compact condition panel for hydration, food energy, stamina,
fatigue and wetness, with low-supply recovery warnings and nearby station
controls. **F9** toggles the original condition and survivor diagnostic panels.
Isolated offscreen PIE verified the condition display, a forced low-water
warning, the release-to-recover prompt after running to exhaustion, diagnostic
toggle, entry menu and pause menu. This remains a prototype HUD, not the final
survival interface.

**Stealth prototype:** Infected see a standing survivor at up to 31 m or a
crouched survivor at up to 18 m, subject to facing and line of sight. Grounded
movement can be heard at up to 3.5 m crouched, 11.5 m walking, or 22 m
running. A visibility-blocking obstacle halves these footstep ranges; this is
a simple approximation rather than material-aware acoustics. Gunshots retain
their existing longer-range alert. Sight and movement alerts are logged when
an infected first becomes alert.

Player footstep audio uses the gravel recording from TinyWorlds'
[Different steps on wood, stone, leaves, gravel and mud](https://opengameart.org/content/different-steps-on-wood-stone-leaves-gravel-and-mud)
(CC0 1.0), converted to mono PCM and raised by 12 dB without clipping.
Isolated PIE with audio disabled verified walk and sprint playback triggers;
an audible gameplay check is still needed. This is a temporary single-surface
sound; material-specific sounds and animation-synchronized foot placement
remain unfinished.

Infected idle and alert vocalizations randomly use three recordings from EmoPreben's
[Zombie Moans 01](https://opengameart.org/content/zombie-moans-01-by-emopreben)
(CC0 1.0), converted to 44.1 kHz mono PCM with peak levels adjusted to
approximately -3 dB. The sounds are spatialized and fade out over 30 m.
Idle infected near the player vocalize intermittently without changing their
awareness; alerts use a louder vocalization. Isolated, audio-disabled PIE
checks confirmed idle sounds without detection, silence while paused, and an
alert sound on sight. Audible balance and positional playback still need an
in-game listening check; attack vocalizations remain unfinished.

The prototype rifle uses one shot from `C_28P.wav` in
[The Free Firearm Sound Library](https://opengameart.org/content/the-free-firearm-sound-library)
by Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney; the
[original site](https://web.archive.org/web/20141217041948/http://freefirearmsfx.com/)
states CC0. The source recording is retained in `SourceAssets/Audio/Firearms/`.
The imported 0.82-second mono, 48 kHz PCM16 clip starts at 0.59 seconds and
was reduced to 80% amplitude. The previous prototype sound remains a
fallback if the new asset cannot load. Audible balance and playback still
need an in-game listening check. Isolated PIE with audio disabled verified
that eight accepted shots selected the new sound and empty-magazine input did
not trigger it.

Positioned PIE checks confirmed that moving crouched behind an infected at
7 m did not alert it, but walking did; walking behind it at 15 m remained
quiet, while running alerted it. A crouched stationary player in front at
24 m was not seen, but standing at the same position triggered sight. These
are prototype checks, not a full-route balance test.

Additional slowed PIE checks used the actual depot wall: walking at 10 m behind
it did not alert the infected, while walking at 5 m and running at 10 m did.
Unobstructed walking behind an infected at 8 m also triggered an alert.
These checks used Live Coding; an isolated Development editor build succeeded,
but the project itself still needs an editor build after the session closes.

**Historical Win64 Development verification:** Before removal of the relay
objective, automated Enhanced Input drove the
packaged survivor from Tide Station around the road patrols, behind the
relay guards and back with the part. This used accelerated game time and
no teleports. All ten infected spawned; delivery showed Signal Restored,
and Enter started a clean run. This victory behavior is no longer present.
Separate encounter checks used positioned
starts: a shot at 36 m drew an infected from beyond sight range, two hits
killed one, a case supplied rounds, water and a usable dressing, and
repeated strikes produced death and a working restart.

The 1.764 x 1.008 km blockout uses an editable Landscape with a `GravelTrack`
paint layer, 28 spatial Landscape proxies, and a 2D World Partition grid
with 252 m cells and a 325 m loading range. Two built HLOD tiers provide
distant scenery after the full-detail cells stream out. The shoreline,
coastal shelter, wooded interior, and relay yard are in the same map. The sea
is visual only; the slice does not include swimming, vehicles,
weather transitions, additional spawns, or the full Survival menu.

Verified in UE 5.9 PIE at normal movement speed with the existing
third-person pawn and no teleports. The Tide Station and its shore terrain
unloaded by the time the pawn reached the relay; the relay and inland
terrain streamed in. On the return via Ridge Loop, the original shore
proxies reloaded and the relay unloaded. The pawn stayed grounded on the
same map, crossing eight Landscape proxies. Distant HLODs were loaded at
both ends. Separately, 8,598 half-meter collision traces passed across
the main road, Ridge Loop, and proxy seams after reopening the saved map.
A Windows cook of this map completed with no errors or warnings and included
all 64 generated source and HLOD streaming levels. These are functional
checks, not the representative benchmark from section 22.5 of
`PROJECT-SCOPE.md`.

## Phase 0 exit criteria

- [ ] Both perspectives are viable.
- [ ] Combat feels deliberate and readable.
- [x] Core simulation can be saved and restored.
- [ ] Starting-mode and save-flow design is validated.
- [ ] Survival map selection and map-specific save/resume behavior are
  validated.
- [ ] The initial map blockout and coast-to-interior progression plan are
  reviewed and validated.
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
- [ ] Survival-mode loot is difficult and rare to find; City mode is an
  intentional higher-abundance exception.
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
- [ ] A true-to-life dawn, morning, daytime, evening, dusk, and night cycle,
  alongside complex, impactful weather.
- [ ] Distinct animation styles for each melee weapon type.
- [ ] Initial usable vehicle support; vehicles are rare, most need work, and
  some are serviceable without major repairs.
- [ ] Shelter, storage, scavenging, and basic crafting/repair.
- [ ] Persistent world state.
- [ ] Permanent survivor death and new-survivor selection.
- [ ] Stable save/load and acceptable performance.

## Later-phase requirements

- [ ] Expand usable vehicles to include bicycles, cars, planes, helicopters,
  trucks, motorcycles, dirt bikes, and other region-appropriate types.
- [ ] Keep vehicles rare throughout the world, with most needing repairs, fuel,
  parts, or recovery while some remain serviceable.

## Pre-production decisions required

- [ ] Setting and region.
- [ ] Infection model.
- [ ] World scale.
- [ ] Survivor creation.
- [ ] Death continuity.
- [ ] Save policy.
- [ ] Difficulty model.
- [ ] Narrative structure.
- [ ] Vehicle implementation sequence and simulation depth.
- [ ] Target hardware.
- [ ] Content scale.
- [ ] Production constraints.
