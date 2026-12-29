# SPEC Checklist

This checklist translates `documentation/PROJECT-SCOPE.md` into implementation
work. Items remain unchecked until they are present in the project and verified
by the smallest relevant Unreal Editor or gameplay check.

Status legend: `[ ]` not started, `[~]` in progress, `[x]` complete.

## Phase 0 - Pre-production and technical validation

The active milestone is **Phase 0**. Work proceeds in the order below unless
profiling or a prototype disproves that priority.

### 0.1 Core design and technical architecture

Status: `[~]`

- [~] Document modular ownership boundaries for world, entity, gameplay,
  AI, presentation, and persistence systems.
- [ ] Agree the minimum foundation package for the first prototype.
- [ ] Define stable asset and package paths for new gameplay folders.
- [ ] Define Gameplay Tag namespaces and initial state/capability taxonomy.
- [ ] Define data-asset and data-table ownership for tunable values.
- [ ] Define save ownership and versioned serialization boundaries.
- [ ] Confirm C++/Blueprint responsibility boundaries before adding systems.

Implementation direction:

- Keep simulation state separate from presentation and UI.
- Use Blueprints for orchestration and tuning; use C++ only when a
  content-only project needs stable, performance-sensitive foundations.
- Add data assets or tables for item, NPC, weather, and balance definitions.
- Give persisted entities stable IDs and explicit save ownership.
- Preserve `/Game/ThirdPerson/...` and `/Game/Variant_Combat/...` separation
  unless a system is genuinely shared.

### 0.2 Target hardware and performance budgets

- [ ] Set target minimum and recommended PC specifications.
- [ ] Define frame-rate, frame-time, loading, and memory budgets.
- [ ] Record render scalability and streaming performance budgets.
- [ ] Create a representative benchmark scene and baseline capture.

### 0.3 First-person and third-person movement

- [ ] Validate the existing third-person character as a movement baseline.
- [ ] Implement or verify a first-person camera and movement mode.
- [ ] Verify context-switching or perspective selection behavior.
- [ ] Test movement, jumping, crouching, collision, and camera collision.
- [ ] Ensure perspective parity for survival and inventory rules.

### 0.4 Weapon handling prototype

- [ ] Add one readable, distinct firearm handling baseline.
- [ ] Prototype recoil, recovery, aim, reload state, and mechanical feedback.
- [ ] Expose tunable handling values through data or accessible variables.
- [ ] Verify handling is deliberate and clearly diagnosable.

### 0.5 Melee timing and hit-detection prototype

- [ ] Prototype wind-up, impact, recovery, and disengagement phases.
- [ ] Validate consistent hit detection and readable attack telegraphs.
- [ ] Verify stamina, foot positioning, and recovery are consequential.
- [ ] Test accessibility-adjusted reaction and damage settings.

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

- [ ] Assign stable IDs to persistent entities.
- [ ] Version the serialized prototype schema.
- [ ] Save and restore actor state, player conditions, and weather state.
- [ ] Test save/load during active AI and world transitions.
- [ ] Detect and reject corrupt or unsupported save data safely.

### 0.10 Representative environment benchmark

- [ ] Define benchmark route and scenario.
- [ ] Capture CPU, GPU, frame-time, memory, and loading baselines.
- [ ] Evaluate Nanite, Lumen, virtual shadows, and streaming against the target
  budget.
- [ ] Record findings before content expansion.

## Phase 0 exit criteria

- [ ] Both perspectives are viable.
- [ ] Combat feels deliberate and readable.
- [ ] Core simulation can be saved and restored.
- [ ] Performance risks are understood.
- [ ] The intended visual direction is validated.

## Minimum Viable Product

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
