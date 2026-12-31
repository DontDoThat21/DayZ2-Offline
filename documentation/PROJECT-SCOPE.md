# PROJECT SCOPE --- \[Working Title\]

> **Project type:** Single-player, 3D first-person / third-person
> survival simulation\
> **Engine target:** Unreal Engine 5.9\
> **Platforms:** PC first; console feasibility assessed after the core
> experience is validated\
> **Document status:** Initial project scope and product vision\
> **Design pillars:** Consequence, physicality, systemic survival, human
> stories, atmosphere, and long-term replayability

------------------------------------------------------------------------

## 1. Product Vision

Create a highly immersive, visually exceptional survival game in which
the player is a vulnerable person in a dangerous, persistent world---not
an action hero with a health bar. The game combines the systemic tension
and emergent storytelling of *Project Zomboid*, the grounded weapon
handling and tactical lethality associated with *Arma*, and the
environmental immersion of a high-fidelity Unreal Engine world.

Exceptional visual quality and realism are core product requirements,
not optional polish. The presentation should feel convincingly grounded
and photorealistic, with believable environments, materials, lighting,
characters, animation, and physical interactions.

The player must learn to survive through observation, preparation,
restraint, practical skill, and difficult decisions. Every expedition
should have a purpose and a cost. Every injury, wasted resource, broken
relationship, gunshot, and exposed camp can create consequences that
persist.

The world contains infected, wildlife, weather, environmental hazards,
abandoned infrastructure, and human survivors. Humans are not
interchangeable enemies: they have needs, fears, loyalties,
capabilities, histories, and competing objectives. They may become
trusted companions, temporary allies, indifferent strangers, or
persistent threats.

The experience should create the recurring question:

**"I survived today. What will I risk tomorrow?"**

### 1.1 Core experience

-   Explore a detailed, grounded, dangerous open world.
-   Establish shelter, secure supplies, and build a sustainable routine.
-   Manage physical condition, nutrition, hydration, fatigue,
    temperature, illness, and injury.
-   Use firearms and melee weapons with deliberate, weighty,
    skill-dependent handling.
-   Read situations before committing to violence.
-   Encounter humans whose behavior is driven by personality, needs,
    relationships, memory, and perceived risk.
-   Develop companions and community relationships through actions
    rather than menu-based affinity alone.
-   Adapt to dynamic weather, seasons, wildlife, infection, and changing
    world conditions.
-   Die permanently as the current survivor, then continue the world
    through a new survivor at a chosen valid starting location.
-   Create a long-running personal story from systemic interactions
    rather than relying only on scripted missions.

### 1.2 What the game is not

-   Not a power fantasy in which the player can casually defeat groups
    of armed enemies.
-   Not a loot treadmill where equipment rarity replaces practical
    preparation.
-   Not a conventional wave-based zombie shooter.
-   Not a survival game in which meters exist only to force repetitive
    maintenance.
-   Not a morality system that reduces complex human behavior to a
    single good/evil score.
-   Not a simulation that hides essential information behind arbitrary
    randomness.
-   Not a multiplayer-first project. The initial product is designed and
    balanced for one player.

### 1.3 Game-start modes

At the start of a new game, the player chooses between two distinct
experiences:

-   **Survival mode:** Begin with only basic clothing and a rag that can
    be used to bandage wounds. The survivor and world state can be saved
    and resumed across sessions. Saving must preserve the intended
    permanent-death rules; loading a session must not provide ordinary
    resurrection or rollback after the survivor dies. The Survival menu
    lets players choose among maps, start a session, and browse or resume
    saved sessions. The system supports multiple maps, with one map
    available initially; each save remains associated with its map.
-   **City mode:** Start in an urban environment with a weapon and loadout chosen by
    the player. Populate the area with a much larger infected population
    and make loot substantially more common than in Survival mode. This
    is an explicitly higher-action alternative, not the baseline
    survival balance.

Mode selection establishes the starting loadout and relevant world
population and loot settings. Shared controls and core combat rules
should remain consistent unless a mode-specific difference is
intentional.

------------------------------------------------------------------------

## 2. Design Pillars

### 2.1 Consequence over convenience

Actions have physical, social, and environmental consequences. Firing a
weapon may solve an immediate threat while attracting infected, alerting
a hostile group, revealing a position, or damaging a relationship.
Injuries should change how the player moves and fights. Death should
matter without deleting the entire world.

### 2.2 Physical, readable combat

Weapons have mass, inertia, recoil, mechanical behavior, handling
requirements, and meaningful limitations. Melee is a dangerous contest
of distance, timing, stamina, leverage, commitment, and recovery. Combat
should be learnable and skill-based, not dependent on hidden dice rolls.

### 2.3 Survival as a connected system

Survival mechanics interact. Cold affects stamina and dexterity;
dehydration degrades concentration and endurance; poor sleep impairs
performance; wounds can become infected; noise changes local threat
conditions. Systems should reinforce one another without producing an
unmanageable stack of chores.

### 2.4 Humans are the heart of the world

NPCs remember meaningful events, assess danger, form relationships,
learn skills, and make decisions based on their own goals. A companion
is a person with limitations and agency, not an inventory slot or an
obedient turret.

### 2.5 A world worth inhabiting

Weather, lighting, sound, wildlife, architecture, vegetation, and
distant activity create a convincing place even when the player is doing
nothing. Quiet moments are a deliberate part of pacing.

### 2.6 Replayability through systemic variation

The world should produce different stories through survivor traits,
starting conditions, faction states, NPC personalities, resource
distribution, weather, infection pressure, and player decisions.
Randomness must remain coherent and explainable.

------------------------------------------------------------------------

## 3. Player Perspective and Controls

### 3.1 First-person and third-person modes

Both perspectives are supported as first-class gameplay modes.

**First person** - Primary mode for precise firearm handling, close
inspection, immersive interaction, and high-tension interiors. - Weapon
sights, hands, reloads, and interaction animations must be physically
convincing. - Camera movement communicates body mass and movement
without causing unnecessary motion sickness. - Field of view, head bob,
camera shake, and motion effects are configurable.

**Third person** - Supports traversal, situational awareness, character
presentation, and selected combat situations. - Character locomotion,
weapon posture, cover interaction, and collision must remain credible. -
Camera collision and occlusion must be robust indoors and around
vegetation. - Perspective changes must not grant unfair information or
exploitable combat advantages.

### 3.2 Perspective parity

-   Core movement, inventory, survival, interaction, and progression
    rules remain consistent.
-   Animations and aiming behavior may differ to suit the camera.
-   The player may select a preferred perspective and configure
    context-sensitive switching.
-   Multiplayer parity is not a requirement.

### 3.3 Accessibility and input

-   Full keyboard/mouse support, controller support, configurable
    sensitivity, and independent aim sensitivity.
-   On PC, support raw keyboard/mouse input where the platform input API
    permits it. Do not apply game-imposed mouse acceleration or smoothing
    by default; keep sensitivity and any optional filtering user
    configurable.
-   Provide a highly customizable keyboard binding system: rebind every
    gameplay action, allow primary and alternate bindings, identify
    conflicts and let players resolve them, save bindings in a user
    profile, and provide a reset-to-defaults option.
-   Adjustable interaction, hold, toggle, and accessibility options
    where appropriate.
-   Subtitles and configurable audio cues.
-   Optional reduced camera motion, reduced flashes, and adjustable
    visual effects.
-   Difficulty options should preserve the design intent while allowing
    players to tune selected survival pressures.

------------------------------------------------------------------------

## 4. World and Setting

### 4.1 World structure

Build a contiguous, explorable region with a strong sense of geography
and believable travel distances. The setting should support rural,
suburban, industrial, forest, and small-town environments.

The initial region should feel like a lived-in part of the United States:
survival-scale houses and interiors, residential streets, towns and cities,
roadside businesses, utilities, and recognizable local infrastructure.
Buildings and neighborhoods should contain plausible household furnishings
and searchable supplies rather than serving as empty scenery.

The initial Survival map is one very large, contiguous coast-to-inland
world. New survivors spawn along the shoreline, with routes leading
inward to progressively better loot, gear, vehicles, and other
opportunities. The Survival menu supports selecting from multiple maps
and their sessions/saves, but initially offers this one map. A saved
session must retain its map identity and resume in that map.

The first map begins on the day the infection emerges. The outbreak spreads
through the region over time while an initially active military response
gradually loses control. The world should reflect that unfolding collapse:
civilian activity, emergency response and ordinary services may still be
present early, with changing danger, disruptions and infrastructure failures
as events progress. Do not start the world as if the outbreak had already
ended or society had long since collapsed.

Survival-mode loot is scarce and difficult to find across the world.
Higher-value inland locations improve the chance of finding useful gear
and supplies, but do not guarantee a stocked location. City mode is the
deliberate exception, with substantially more common loot.

Potential points of interest: - Small towns and residential
neighborhoods. - Farms, barns, livestock enclosures, and rural
compounds. - Forest roads, trails, rivers, lakes, and marshland. -
Industrial yards, warehouses, factories, and utility sites. - Clinics,
pharmacies, emergency facilities, and research locations. - Police,
fire, military, and civil-defense facilities. - Campsites, roadside
stops, hunting cabins, and isolated homesteads. - Power, water,
communications, and transport infrastructure.

The map should have meaningful routes, bottlenecks, sightlines,
landmarks, and alternate approaches. Avoid a world made of disconnected
loot rooms.

#### Initial map design plan

**Immediate playable target: open-ended survival on Breakwater Coast.**
The player explores, scavenges, manages needs, avoids or fights infected,
and survives for as long as possible. There is no required radio delivery
or victory objective. Prioritize a credible environment, player and infected
models, weapon presentation, footsteps and other survival audio alongside
the basic survival loop. The current station start, basic inventory and
small population are temporary prototype constraints, not the finished game.
Validate the slice in a packaged Windows game.

Design the first Survival map as one continuous, very large region with a
clear coast-to-interior progression. The exact geographic inspiration,
climate, dimensions, and traversal-time targets remain pre-production
decisions; use the following layout as the blockout and content-planning
baseline:

1. **Shoreline arrival belt:** Provide several separated, valid coastal
   spawn areas rather than one predictable point. Give each a readable
   route inland and nearby basic scavenging opportunities, but do not
   guarantee useful loot or place a new survivor directly into an
   unavoidable threat.
2. **Coastal settlements and working shore:** Connect small settlements,
   farms, ports, fishing or utility sites, and rural roads. Make this a
   place to orient, scavenge basic supplies, and choose a route, not a
   guaranteed safe zone or a source of high-end equipment.
3. **Rural and wilderness interior:** Use forests, fields, waterways,
   hills, isolated homes, camps, and service roads to create quieter
   routes between populated areas. Include natural resources and shelter
   opportunities alongside exposure, weather, wildlife, and infected
   risks.
4. **Regional towns and transport hubs:** Place larger settlements,
   road/rail junctions, industrial areas, clinics, and utilities along
   multiple approach routes. Give each location a distinct purpose and
   plausible, scarce supplies rather than identical loot inventories.
5. **High-value inland locations:** Concentrate the best chances for
   advanced gear, vehicles, and major opportunities at harder-to-reach
   or more dangerous interior sites, such as dense urban, industrial,
   medical, research, or security facilities. Higher value increases
   the risk/reward choice; it never guarantees a particular item.

Treat these as overlapping geographic bands, not concentric difficulty
rings or mandatory linear stages. Build several traversable corridors
from coast to interior, with road, trail, rail, and water crossings,
chokepoints, alternate paths, and landmarks that let players make and
learn routes. Vehicle infrastructure should fit the geography:
service roads, repair/refueling opportunities, and plausible airstrips
or helicopter landing areas where supported by the setting.

Distribute towns, facilities, shelter, resources, infected, wildlife,
and human groups to make travel and route choice meaningful. Use
environmental landmarks, signage, maps, and other in-world clues to
support navigation without requiring a constant waypoint overlay. Time
of day, seasons, weather, and visibility should change the safety and
practicality of routes without making any region permanently
unreachable.

Build the map in stages: first block out the shoreline, regional bands,
major landmarks, routes, and crossings; then test shoreline starts,
coast-to-inland progression, and alternate routes before detailed art.
Validate map scale against target travel times, survival pacing, loot
scarcity, vehicle availability and functional streaming as these systems
come online. Apply section 22.5 before measuring performance. The final
blockout must remain one connected play space; use world streaming
rather than treating regions as separate
mission maps.

### 4.2 World persistence

The world persists across survivor deaths: - Loot depletion and item
movement. - Opened, locked, damaged, or barricaded structures. - Fire,
destruction, and selected environmental changes. - NPC locations,
relationships, injuries, deaths, and faction state. - Infected migration
and population changes. - Player-built shelters and infrastructure. -
Time, weather, and seasonal progression.

Persistence must be bounded by performance and save-size budgets. Use a
deliberate simulation strategy for distant and unloaded areas rather
than ticking every entity continuously.

### 4.3 Time

-   A continuous, true-to-life daily cycle that clearly moves through
    dawn, morning, daytime, evening, dusk, and night.
-   Sun position, sky and ambient light, shadow direction, and daylight
    duration should change plausibly with time, location, and season.
-   Seasonal progression, including changes in temperature, daylight,
    vegetation, and wildlife behavior.
-   Time affects NPC schedules, visibility, travel risk, and resource
    availability.
-   Rest and sleep advance time through a controlled simulation step.
-   The world should not pause indefinitely merely because the player
    opens an inventory.

### 4.4 World events

Examples include: - A distant fire or smoke plume. - A storm front
moving across the region. - A settlement evacuation or collapse. - A
migrating infected group. - A wildlife disturbance. - A radio distress
call. - A faction patrol or supply movement. - A temporary resource
opportunity.

Events should emerge from world conditions where possible. Avoid
excessive random events that feel authored solely to interrupt the
player.

------------------------------------------------------------------------

## 5. Survival Simulation

Survival is the central gameplay loop. Each mechanic must provide
actionable information, understandable feedback, and meaningful choices.

### 5.1 Core physiological needs

  -----------------------------------------------------------------------
  System                  Player-facing effects   Design requirements
  ----------------------- ----------------------- -----------------------
  Hydration               Endurance,              Water sources vary in
                          concentration, heat     safety; treatment and
                          tolerance, general      storage matter
                          condition               

  Nutrition               Energy, recovery,       Food has nutritional
                          long-term health, body  value, spoilage,
                          condition               preparation, and
                                                  contamination

  Fatigue                 Reaction, stamina       Sleep quality depends
                          recovery, coordination, on safety, comfort,
                          perception              temperature, and
                                                  interruption

  Body temperature        Dexterity, stamina,     Clothing, wind,
                          health risk             wetness, exertion,
                                                  shelter, and weather
                                                  interact

  Physical condition      Overall functional      Recovery is gradual and
                          capacity                influenced by care and
                                                  rest

  Stress                  Sleep, focus, social    Caused by threats,
                          behavior, decision      isolation, trauma,
                          quality                 uncertainty, and
                                                  conflict

  Hygiene                 Illness risk, comfort,  Relevant but not a
                          social response         constant
                                                  micromanagement burden
  -----------------------------------------------------------------------

Avoid presenting every internal variable as a separate meter. Group
related information into clear condition states and explain what is
causing deterioration.

Needs should deplete at a plausible, unhurried pace rather than forcing
constant eating or drinking during a short trip. Stamina should be consumed
only while running, not while walking or standing still.

### 5.2 Nutrition and food

-   Food types have calories and broad nutritional properties.
-   Hunger is distinct from nutritional deficiency.
-   Food can be raw, cooked, spoiled, contaminated, preserved, or
    stored.
-   Homes and businesses can contain refrigerators and freezers with
    perishable food. Cold storage slows spoilage only while powered; food
    left without power warms and spoils over time.
-   Cooking requires suitable tools, fuel, time, and a safe-enough
    location.
-   Food preparation can create noise, light, smoke, and scent.
-   Hunting, fishing, trapping, gathering, farming, scavenging, and
    trade provide different risk/reward profiles.
-   Long-term dietary quality influences recovery and health rather than
    punishing the player with constant invisible debuffs.

### 5.3 Water

-   Water sources include taps, wells, rivers, lakes, rain collection,
    and stored supplies.
-   Water quality varies by source and contamination.
-   Treatment methods include boiling, filtration, and suitable
    purification supplies.
-   Containers have capacity, weight, condition, and contamination
    state.
-   Water availability may change with weather, infrastructure failure,
    and season.

### 5.4 Sleep and fatigue

-   Sleep is a meaningful commitment of time and location.
-   Sleep quality depends on comfort, temperature, noise, threat
    proximity, injury, and stress.
-   Interrupted sleep has consequences.
-   Short rests can provide partial recovery but do not replace proper
    sleep.
-   Companions may take watch shifts if trained and trusted.
-   Sleep scheduling creates vulnerability and should require a
    defensible location.

### 5.5 Temperature, clothing, and exposure

-   Clothing provides insulation, weather protection, concealment, and
    equipment capacity.
-   Wet clothing, wind, exertion, and ambient temperature interact.
-   Clothing layers should be understandable and practical, not an
    excessive equipment puzzle.
-   Heat stress and cold exposure have escalating, readable symptoms.
-   Shelter, fire, shade, movement, and clothing provide
    countermeasures.

### 5.6 Injury, illness, and medical care

Injury is persistent and localized where appropriate.

Potential conditions: - Cuts, punctures, abrasions, bruising, and
lacerations. - Fractures, sprains, and joint injuries. - Burns and
environmental exposure. - Bleeding and shock. - Infection and wound
complications. - Respiratory and gastrointestinal illness. -
Fatigue-related impairment.

Medical gameplay: - Assess injury before treatment. - Stop bleeding,
clean wounds, dress injuries, immobilize fractures, and manage pain. -
Supplies have uses, quantities, quality, and possible contamination. -
Treatment quality depends on knowledge, equipment, and conditions. -
Some injuries require extended recovery and materially restrict
activity. - Medical actions consume time and can expose the player to
danger. - The interface must communicate urgency and likely consequences
without pretending to be a complete real-world medical simulator.

### 5.7 Encumbrance and physical effort

-   Carry weight and bulk both matter.
-   Load placement affects movement and stamina.
-   Heavy equipment increases fatigue and slows recovery.
-   Containers, backpacks, rigs, belts, and clothing have practical
    capacity and access trade-offs.
-   Carrying a long weapon, medical bag, or large pack should change
    posture and movement where appropriate.
-   Avoid arbitrary inventory limits that contradict visible equipment.

### 5.8 Crafting, repair, and maintenance

-   Crafting uses recipes, knowledge, tools, work surfaces, and time.
-   Repair restores function according to component condition and
    available materials.
-   Weapons and equipment degrade through use, exposure, neglect, and
    damage.
-   Improvised solutions are possible but should carry trade-offs.
-   High-quality repairs require appropriate tools and skill.
-   Crafting at a secure base should be more efficient than crafting
    under pressure.

### 5.9 Shelter and base survival

-   Secure an existing structure or establish a defensible camp.
-   Barricades, doors, windows, lighting, storage, cooking, water, and
    sleeping arrangements matter.
-   Grid power can remain on early in a new world and later fail. Working
    lights and refrigeration require grid power or a local generator with
    fuel; generator operation should create appropriate noise and risk.
-   Structures have vulnerabilities and maintenance needs.
-   Noise, light, smoke, traffic, and visible activity can reveal a
    base.
-   Bases are not invulnerable safe zones.
-   Companions can be assigned sensible duties based on ability and
    trust.
-   The player should be able to abandon, relocate, or reclaim a base.

------------------------------------------------------------------------

## 6. Combat Philosophy

Combat is expensive, dangerous, and often avoidable. The player should
feel the difference between being prepared and being surprised.

### 6.1 Lethality and feedback

-   Firearms are dangerous to the player and NPCs.
-   Protection reduces or changes injury; it does not create
    invulnerability.
-   Wounds affect movement, aiming, stamina, and combat capability.
-   Suppression, fear, pain, and confusion can influence combatants.
-   Audio and animation communicate impacts, weapon state, and threat
    direction.
-   Avoid exaggerated hit reactions that obscure actual damage or turn
    combat into spectacle.

### 6.2 Firearms

The intended handling standard is grounded and tactical, with credible
weapon behavior rather than arcade shooting.

The firearm catalog should be based on identifiable real-world models and
variants, with visual and mechanical fidelity to each chosen reference.
Its eventual breadth should be comparable to the familiar firearm range in
*DayZ Standalone* and the *DayZ Arma 2 mod*, developed in phases rather than
treated as a requirement to reproduce either game's assets or complete
catalog at launch. Representative references include the AK-47, AK-74,
AKS-74U, FAL, M16, M4A1, and M4A3, alongside real-world counterparts for
other firearm categories represented in those games. Do not add fictional
firearms; gameplay tuning may simplify real behavior but must preserve each
weapon's recognizable identity and meaningful limitations.

Weapon characteristics: - Distinct handling, weight, balance, and sight
picture. - Recoil impulse and recovery. - Mechanical state and weapon
condition. - Magazine capacity and ammunition compatibility. - Reload
state and chamber state where appropriate. - Optics and attachments with
meaningful trade-offs. - Environmental effects on handling and
maintenance. - Different levels of familiarity and proficiency.

Weapon use should reward: - Stable shooting positions. - Deliberate
target identification. - Appropriate distance and ammunition
selection. - Weapon maintenance. - Controlled movement and breath
management. - Understanding of weapon limitations.

**Scope boundary:** The game may model ballistic outcomes and weapon
handling at a high level of fidelity, but this document does not define
real-world weapon construction, modification, or tactical instruction.
Implementation details should be handled as game systems and validated
for entertainment, safety, and platform requirements.

### 6.3 Ballistics model

The gameplay model should support: - Projectile travel and travel
time. - Gravity and distance-dependent trajectory. - Material
interaction and penetration as game-defined properties. - Impact energy
and hit location. - Armor and protective equipment interaction. -
Environmental influences where they materially improve gameplay. -
Consistent server-independent single-player simulation and reproducible
debugging.

Prioritize readable, stable gameplay over computationally expensive
simulation that players cannot perceive. Use simplified models when the
perceptual difference is negligible.

### 6.4 Ammunition and logistics

-   Ammunition is a finite resource with weight and storage
    requirements.
-   Different ammunition types have distinct gameplay roles.
-   Compatibility must be clear in the inventory.
-   Magazines and loose ammunition are separate inventory concepts where
    useful.
-   Reloading consumes time and requires a valid weapon state.
-   Ammunition condition and storage may matter in selected
    circumstances.
-   Avoid excessive ammunition taxonomy unless it creates meaningful
    decisions.

### 6.5 Weapon maintenance

-   Dirt, moisture, wear, and damage affect reliability.
-   Maintenance requires time, knowledge, and suitable supplies.
-   A neglected weapon can become less dependable.
-   Condition feedback should be visible and diagnosable.
-   Maintenance should be meaningful without becoming repetitive
    busywork.

------------------------------------------------------------------------

## 7. Melee Combat --- High-Skill, High-Consequence

Melee combat is a defining feature and must not become a simple sequence
of attack animations.

### 7.1 Design intent

A melee encounter should feel like a desperate physical struggle. The
player must manage distance, timing, balance, stamina, weapon reach,
commitment, and escape routes. A mistake can result in severe injury or
death.

### 7.2 Core mechanics

-   Reach and effective range.
-   Wind-up, commitment, impact, and recovery phases.
-   Attack direction and target selection.
-   Stamina and physical condition.
-   Balance, footing, and terrain.
-   Weapon mass, leverage, sharpness, durability, and grip.
-   Melee weapons should use identifiable real-world designs and handling,
    including options such as brass knuckles, knives, hatchets, axes, and
    blunt tools; do not introduce fantasy weapons.
-   Give each melee weapon type its own recognizable animation style and
    handling; attacks, ready poses, and recovery should reflect its grip,
    reach, weight, and balance rather than reuse one generic style.
-   Defensive posture, evasion, interruption, and disengagement.
-   Grappling or close-contact struggle where feasible.
-   Multiple attackers create rapidly escalating danger.

### 7.3 Skill expression

Player skill should come from: - Reading enemy intent and animation
cues. - Maintaining useful distance. - Timing defensive actions. -
Choosing when not to attack. - Managing stamina and recovery windows. -
Using terrain and obstacles. - Selecting an appropriate tool for the
threat. - Recognizing when to retreat.

### 7.4 Brutality without unfairness

-   Telegraphs must be readable, even when reaction windows are short.
-   Hit detection must be consistent and testable.
-   Avoid unavoidable damage caused by camera or animation bugs.
-   Failure should be severe because the player made a consequential
    mistake, not because the game concealed its rules.
-   Accessibility options may adjust reaction windows and selected
    damage parameters without eliminating the system.

### 7.5 Melee progression

Skills can improve: - Handling and control. - Stamina efficiency. -
Defensive timing tolerance. - Recovery and balance. - Weapon
familiarity. - Performance under stress.

Progression should improve competence, not grant supernatural abilities.
A highly skilled survivor can still lose a fight against a dangerous
opponent or multiple attackers.

------------------------------------------------------------------------

## 8. Infected and Zombies

Infected should be threatening through sensory behavior, persistence,
and numbers---not simply inflated health.

### 8.1 Behavior model

Infected respond to: - Sound, including intensity, distance, and
propagation. - Sight and movement. - Light and environmental
visibility. - Scent or other sensory cues if supported by the final
design. - Nearby infected and disturbance propagation. - Environmental
barriers and navigation constraints.

### 8.2 Archetypes

Use a restrained set of behaviorally distinct archetypes rather than a
large roster of cosmetic variants.

Possible archetypes: - **Drifter:** Slow, persistent, individually
manageable under favorable conditions. - **Runner:** Fast and dangerous,
with high stamina demand and pursuit pressure. - **Stalker:** Less
visible or less predictable in specific environments. - **Heavy:**
Difficult to displace and dangerous at close range. - **Fresh
infected:** More mobile or reactive, with distinct presentation. -
**Environmental variant:** Behavior adapted to weather, terrain, or
time.

Archetypes must remain grounded in the setting and readable to the
player.

### 8.3 Group behavior

-   Noise can attract nearby infected and cause disturbances to spread.
-   Groups migrate through the world.
-   Infected may gather around persistent sound sources or locations of
    interest.
-   Dense populations create route-planning problems.
-   Population simulation must support distant, unloaded regions
    efficiently.
-   Infected should not magically know the player's location.

### 8.4 Infection and bites

-   Bites and certain injuries can create a serious infection risk.
-   Infection rules must be communicated clearly enough for players to
    make informed decisions.
-   Avoid arbitrary hidden timers.
-   Treatment and prevention should be consistent with the fictional
    infection model.
-   The design must decide whether infection is always fatal,
    conditionally survivable, or variable before balance implementation.

------------------------------------------------------------------------

## 9. Wildlife and Ecology

Wildlife makes the world feel alive and creates both opportunities and
threats.

### 9.1 Wildlife behaviors

-   Animals seek food, water, shelter, and territory.
-   They react to weather, noise, human presence, and predators.
-   Some animals flee; others defend themselves or their young.
-   Wildlife populations and activity vary by biome, season, and time.
-   Animal behavior should be systemic rather than purely scripted.

### 9.2 Gameplay roles

-   Hunting and tracking.
-   Fishing and trapping.
-   Food and material gathering.
-   Threats from territorial or dangerous animals.
-   Signs of nearby animals through sound, tracks, disturbed vegetation,
    and environmental clues.
-   Wildlife can reveal changes in the surrounding environment.

### 9.3 Ecology and balance

-   Avoid infinite, instantly respawning wildlife.
-   Harvesting should have local consequences.
-   Do not make every animal a combat encounter.
-   Ensure hunting remains an option rather than a mandatory daily
    chore.

------------------------------------------------------------------------

## 10. Human NPC Simulation

Human NPCs are a major differentiator. They should operate as
individuals within a social and survival simulation.

### 10.1 NPC identity

Each significant NPC may have: - Name, age range, background, and
appearance. - Personality traits and behavioral tendencies. - Needs,
goals, fears, and priorities. - Skills, experience, and current
condition. - Affiliations and relationship history. - Knowledge,
beliefs, and information reliability. - Equipment, resources, and
possessions. - Memories of important player and world events.

Not every background detail needs to be exposed to the player. The
simulation should create believable behavior, not require a large
biography screen.

### 10.2 Dispositions

Humans can be: - **Goodwill-oriented:** Willing to cooperate, help,
trade, or protect others. - **Neutral:** Primarily self-interested,
cautious, or indifferent. - **Hostile:** Predatory, coercive,
territorial, or actively dangerous.

These are situational dispositions, not permanent alignment classes. A
neutral NPC may help in one circumstance and refuse in another. A
hostile NPC may negotiate when incentives change.

### 10.3 Needs and decision-making

NPC decisions can consider: - Hunger, thirst, fatigue, injury, and
safety. - Supplies and equipment. - Personal goals and risk tolerance. -
Group orders and leadership. - Trust, fear, loyalty, and resentment. -
Recent events and remembered behavior. - Perceived strength and
credibility of the player. - Environmental conditions and available
routes.

Use layered AI: high-level goals, utility or decision scoring, and
tactical execution. Keep decisions explainable and debuggable.

### 10.4 Social interaction

-   Conversation and negotiation.
-   Trading and bartering.
-   Requests, favors, and information exchange.
-   Recruitment and companionship.
-   Conflict resolution, intimidation, deception, and betrayal.
-   Reputation and local knowledge.
-   Group membership and leadership.

Dialogue should reflect context and known events. Avoid endless generic
dialogue trees that ignore the simulation.

### 10.5 Memory and reputation

NPCs and groups may remember: - Help received or refused. - Theft,
assault, murder, and threats. - Trade fairness and broken agreements. -
Rescue, abandonment, or betrayal. - Shared danger and demonstrated
competence. - Treatment of companions and vulnerable survivors.

Memory should have scope and decay rules. A witnessed event, a rumor,
and a verified fact must not be treated identically. NPCs should not
know events they could not plausibly learn about.

------------------------------------------------------------------------

## 11. Honor, Morality, and Social Consequence

Do not reduce morality to a single universal good/evil meter.

### 11.1 Multi-dimensional reputation

Track relevant dimensions such as: - Trustworthiness. - Compassion and
willingness to help. - Violence and perceived threat. - Reliability and
promise-keeping. - Fairness in trade. - Loyalty to a group. - Respect
for boundaries and property.

Reputation is contextual. A settlement may value protection while
another fears armed outsiders.

### 11.2 Honor and conduct

-   The player can make and keep or break agreements.
-   Theft and violence have witnesses, evidence, and social
    consequences.
-   Helping someone may create obligation, gratitude, or dependency.
-   Mercy is not always rewarded.
-   Violence may be justified by one group and condemned by another.
-   The player can develop a reputation without being assigned a fixed
    moral identity.

### 11.3 Consequence design

Consequences may include: - Access to settlements and services. - Better
or worse trade terms. - Recruitment opportunities. - Warnings, rumors,
and misinformation. - Retaliation or protection. - Companion approval,
fear, or departure. - Faction conflict and changes in local control.

Do not make every action trigger an immediate reputation notification.
Let consequences emerge naturally.

------------------------------------------------------------------------

## 12. Companions and Survivor Groups

Companions should add capability, vulnerability, and emotional
investment.

### 12.1 Recruitment

Recruitment depends on context, trust, shared goals, available
resources, and the NPC's own priorities. Some NPCs may refuse, demand
proof, require help, or leave later.

### 12.2 Companion behavior

Companions can: - Follow, wait, hold a position, or return to a base. -
Carry assigned equipment within their capacity. - Assist with basic
survival tasks. - Provide medical assistance according to skill. - Scout
or observe when appropriate. - Participate in combat based on orders,
personality, and training. - Warn the player of visible or audible
threats. - React to danger, injury, stress, and group events.

### 12.3 Trust and autonomy

-   Companions have independent needs and limits.
-   They may refuse reckless orders.
-   They can become frightened, injured, exhausted, or overwhelmed.
-   They remember how the player treats them.
-   They may disagree with the player's conduct.
-   They can leave, desert, or betray the player where supported by
    personality and circumstances.
-   Loyalty is earned through consistent behavior, not a simple progress
    bar.

### 12.4 Group management

-   Assign roles based on capability and preference.
-   Manage shared supplies and equipment.
-   Establish basic rules and priorities.
-   Coordinate watches and base duties.
-   Maintain morale and resolve conflict.
-   Keep group size constrained by performance, AI quality, and the
    intended intimate survival experience.

------------------------------------------------------------------------

## 13. NPC Skill Development

NPCs have different starting competence and improve through relevant
experience.

### 13.1 Skill categories

Potential skills: - Firearm familiarity and accuracy. - Weapon handling
and reload competence. - Melee proficiency. - Stealth and observation. -
Medical treatment. - Hunting, tracking, and fishing. - Cooking and food
preservation. - Crafting and repair. - Construction and fortification. -
Scavenging and navigation. - Leadership and negotiation.

### 13.2 Progression rules

-   Skills improve through relevant actions, practice, and instruction.
-   Improvement is gradual and bounded.
-   Natural aptitude and background influence learning rate.
-   Fatigue, stress, injury, and equipment affect performance.
-   Skill progression should be observable through behavior.
-   NPCs should not become experts after a few trivial actions.
-   Some skills require tools, instruction, or suitable practice
    conditions.

### 13.3 Accuracy and combat learning

Accuracy should emerge from several factors: - Baseline competence. -
Weapon familiarity. - Stress and fear. - Fatigue and injury. - Shooting
position and movement. - Visibility and target distance. - Weapon
condition and suitability.

Skill improves consistency and decision quality, but does not eliminate
uncertainty. NPCs should also learn when not to shoot.

------------------------------------------------------------------------

## 14. Factions and Settlements

Settlements create social structure, trade, conflict, and long-term
objectives.

### 14.1 Faction properties

Each faction may have: - Leadership and internal structure. - Territory
and controlled facilities. - Resource needs and supply capacity. -
Ideology, rules, and social expectations. - Relationships with other
groups. - Security capability and patrol behavior. - Internal disputes
and succession risks.

### 14.2 Emergent faction behavior

-   Groups compete or cooperate over resources and territory.
-   Leadership and membership can change.
-   A settlement may prosper, decline, fragment, or be abandoned.
-   Player actions can alter local balance.
-   Factions should act on available information rather than omniscient
    world state.

### 14.3 Settlement services

Where supported by the settlement: - Trade and barter. - Medical care. -
Repairs and crafting. - Information and rumors. - Recruitment. - Shelter
and storage. - Work, favors, or contracts.

Services depend on trust, resources, safety, and faction policy.

------------------------------------------------------------------------

## 15. Weather and Environmental Simulation

Weather is a major visual feature and a gameplay system. It must be
beautiful, spatially coherent, and consequential.

### 15.1 Weather states

-   Clear, partly cloudy, overcast, and changing cloud cover.
-   Light rain, heavy rain, and thunderstorms.
-   Fog, mist, and low visibility.
-   Wind and gusts.
-   Heat waves and cold snaps.
-   Snow or freezing precipitation if appropriate to the chosen region.
-   Seasonal transitions.

### 15.2 Visual targets

-   Volumetric cloud formations and believable sky lighting.
-   Natural cloud shadows and changing ambient illumination.
-   Physically convincing rain interaction with surfaces.
-   Wetness accumulation and drying.
-   Puddles and runoff where supported by terrain.
-   Wind-driven foliage, grass, trees, and debris.
-   Fog layers with depth and spatial variation.
-   Lightning illumination and thunder propagation.
-   Strong dawn, dusk, night, and storm lighting.
-   Lighting and sky changes that remain coherent throughout the full
    dawn-to-night cycle and under changing weather.
-   Weather transitions that feel gradual and geographically plausible.

### 15.3 Gameplay impact

Weather affects: - Temperature and exposure. - Visibility and
detection. - Footing and traversal. - Sound propagation and masking. -
Fire and cooking conditions. - Clothing wetness and shelter value. -
Wildlife behavior. - NPC schedules, travel, and risk tolerance. -
Selected equipment reliability and maintenance needs.

Weather should create opportunities as well as hazards. Rain may mask
movement sounds while making travel colder and more difficult.

### 15.4 Weather architecture

-   Use a world-level weather controller with localized conditions where
    feasible.
-   Separate visual weather from gameplay state while keeping them
    synchronized.
-   Support deterministic or seedable weather sequences for debugging
    and save/load.
-   Avoid expensive per-actor weather calculations when shared
    environmental state is sufficient.
-   Provide quality scalability for precipitation, volumetrics, wetness,
    and effects.

------------------------------------------------------------------------

## 16. Audio and Environmental Storytelling

Audio is essential to threat assessment and immersion.

### 16.1 Audio priorities

-   Directional environmental sound.
-   Weather and surface-specific movement.
-   Interior/exterior acoustic differences.
-   Weapon reports, echoes, and distant propagation.
-   Infected and wildlife cues.
-   NPC conversation, movement, and activity.
-   Mechanical sounds from doors, tools, equipment, and structures.
-   Silence and low-level ambience.

### 16.2 Gameplay information

Sound should communicate useful but imperfect information. Players may
estimate direction, distance, material, and activity without receiving
exact enemy markers.

### 16.3 Music

-   Use restrained adaptive music.
-   Let ambience carry exploration and routine.
-   Use music selectively for major tension, discovery, and emotional
    moments.
-   Avoid constant combat music that removes uncertainty.

------------------------------------------------------------------------

## 17. Progression and Long-Term Motivation

Progression should be grounded in capability, relationships, knowledge,
and world development.

### 17.1 Survivor progression

-   Practical skills improve through use.
-   Knowledge can unlock recipes, treatment options, and better
    decisions.
-   Traits influence strengths and weaknesses.
-   Physical condition is maintained through care and behavior.
-   Equipment and infrastructure provide capability, not arbitrary
    character levels.

### 17.2 Knowledge progression

The player learns: - Routes and landmarks. - Resource locations and
seasonal patterns. - NPC and faction behavior. - Crafting and
maintenance procedures. - Threat patterns. - Local history and
environmental clues.

Knowledge should persist at the world/player campaign level where
appropriate, while the new survivor's personal knowledge may differ.

### 17.3 Goals and motivation

Provide optional, layered objectives: - Secure a reliable water
source. - Establish a defensible shelter. - Locate medical supplies. -
Find or repair transport. - Build a trusted survivor group. - Restore a
useful facility. - Investigate a distress signal. - Resolve a settlement
conflict. - Reach a distant region. - Understand the outbreak and local
collapse.

Avoid requiring a single linear campaign path. The player's
self-generated goals should be viable.

### 17.4 World mysteries and authored content

Use authored storylines, locations, documents, radio messages, and NPC
arcs to give the world meaning. These should coexist with systemic
simulation rather than interrupt it. Important content should remain
discoverable through multiple routes where practical.

------------------------------------------------------------------------

## 18. Death, Legacy, and New Survivors

Death is permanent for the current playable survivor. The world
continues.

### 18.1 Death rules

-   Death ends the current survivor's playable life.
-   No ordinary reload-based resurrection is part of the intended
    experience.
-   The player returns to a survivor creation or selection flow.
-   The player chooses a valid new starting location, subject to world
    state and narrative logic.
-   The world continues with the consequences of the previous survivor's
    actions.

### 18.2 Persistent world state

Persist: - NPC and companion outcomes. - Faction and settlement
changes. - Built or modified structures. - Loot movement and
depletion. - Infected population changes. - Fires, destruction, and
other supported world changes. - Time, weather progression, and relevant
world events.

### 18.3 Legacy and continuity

The new survivor may discover: - The previous survivor's abandoned
shelter. - Stored supplies and equipment. - Notes, maps, journals, or
messages. - Their body or grave, if the world state and location
permit. - Companions who survived and remember them. - People who know
the previous survivor's reputation. - Consequences of their decisions.

Legacy should be grounded in world simulation. Do not guarantee that
every previous-survivor asset or relationship survives.

### 18.4 New survivor selection

Starting locations should have different risk profiles, resources,
nearby settlements, and environmental conditions. Selection must account
for current world state and avoid spawning the player directly into an
unavoidable death.

### 18.5 Save integrity

-   Use robust, versioned save data.
-   Associate each Survival save with its map and show the map when
    players browse saved sessions; loading a save restores the matching
    map and its world and survivor state.
-   Save world state and survivor state separately where appropriate.
-   Use atomic writes and recovery handling.
-   Support backup/rollback protection against corruption, not gameplay
    resurrection.
-   Clearly distinguish player-requested saves from automatic
    persistence.
-   Define the exact save policy before implementation; permanent death
    must not depend on unreliable autosave timing.

------------------------------------------------------------------------

## 19. Inventory, Equipment, and Interaction

### 19.1 Inventory model

-   Physical inventory with weight, volume, and container organization.
-   Equipment slots for worn and carried gear.
-   Quick-access slots for practical items.
-   Item condition, quantity, compatibility, and ownership where
    relevant.
-   Clear distinction between equipped, carried, stored, and nearby
    items.
-   Contextual item interaction and transfer.

### 19.2 Item categories

-   Food and drink.
-   Medical supplies.
-   Clothing and protective equipment.
-   Firearms, melee weapons, ammunition, and accessories.
-   Tools and repair supplies.
-   Crafting materials.
-   Containers and storage.
-   Navigation and communication equipment.
-   Documents, keys, and quest/story objects.

### 19.3 Interaction

-   Context-sensitive interaction with clear feedback.
-   Physical doors, containers, switches, furniture, and world objects.
-   Search actions take time where appropriate.
-   Search noise and visibility can expose the player.
-   Items should be discoverable through credible placement and
    environmental clues.

------------------------------------------------------------------------

## 20. Vehicles and Transportation

Vehicles are part of the world and are required for the full survival
experience. The roster includes bicycles, cars, planes, helicopters,
trucks, motorcycles, dirt bikes, and other region-appropriate types.
Vehicle operation and systems may be introduced in phases, but each
listed class should ultimately be represented and usable in gameplay.

Vehicles should be rare throughout the world. Most found vehicles
should need work, such as repairs, fuel, parts, or recovery, while some
should be serviceable without major repairs. Model condition, fuel,
storage, doors and access, noise, terrain and weather effects, battery
and mechanical failures, and maintenance where appropriate to the
vehicle type.

Vehicles should be powerful logistical tools with real costs, not
effortless fast travel. Introduce core land vehicles after the initial
survival foundations, then expand the roster and vehicle-specific
systems in later phases. Do not require large-scale ambient traffic
simulation.

------------------------------------------------------------------------

## 21. User Interface and Information Design

The interface should preserve immersion while giving players enough
information to make informed decisions.

### 21.1 HUD

-   Minimal default HUD.
-   Contextual condition indicators.
-   Clear injury and status information.
-   Weapon state and ammunition information.
-   Navigation aids that can be configured.
-   No omniscient enemy indicators by default.

### 21.2 Inventory and status screens

-   Fast, readable inventory management.
-   Clear equipment and container hierarchy.
-   Condition explanations and cause/effect information.
-   Medical assessment and treatment interface.
-   Character skills and relevant progression.
-   Companion status and group management.
-   Faction and relationship information based on what the player knows.

### 21.3 Diegetic information

Use physical maps, watches, radios, notes, compasses, and observed
landmarks where appropriate. Diegetic systems must remain usable and
should not become an excuse for poor interface design.

------------------------------------------------------------------------

## 22. Technical Direction --- Unreal Engine 5.9

### 22.1 General architecture

Use modular, data-driven gameplay systems with clear ownership and
boundaries.

Recommended conceptual layers: 1. **World simulation:** time, weather,
regions, persistence, world events. 2. **Entity simulation:** player,
NPCs, infected, wildlife, vehicles. 3. **Gameplay systems:** survival,
inventory, combat, interaction, crafting, relationships. 4. **AI
decision layer:** goals, needs, perception, memory, tactical behavior.
5. **Presentation layer:** animation, audio, UI, VFX, camera, lighting.
6. **Persistence layer:** serialization, save migration, recovery, and
world-state reconciliation.

Avoid a monolithic player character or game mode that owns unrelated
systems.

### 22.2 Unreal implementation principles

-   Prefer C++ for foundational systems, performance-sensitive
    simulation, and stable interfaces.
-   Use Blueprints for orchestration, tuning, content authoring, and
    iteration where appropriate.
-   Use data assets/tables for item definitions, NPC archetypes, skill
    parameters, weather profiles, and balance values.
-   Use Gameplay Tags or an equivalent consistent tagging strategy for
    states and capabilities.
-   Use Unreal's AI framework selectively; build custom decision layers
    only where the game's needs justify them.
-   Use animation systems that support first-person and third-person
    consistency.
-   Use World Partition and level streaming if the final world scale
    requires them.
-   Use asynchronous loading and background processing for expensive
    non-critical simulation.
-   Keep simulation deterministic where practical, especially for
    save/load and reproducible testing.

### 22.3 AI performance

-   Use different simulation fidelity tiers based on distance,
    relevance, and visibility.
-   Full behavior for nearby and important NPCs.
-   Reduced-frequency decision updates for distant entities.
-   Abstract simulation for unloaded regions.
-   Avoid per-frame decision logic for every NPC.
-   Pool or reuse transient entities where appropriate.
-   Profile perception, navigation, animation and crowd behavior on the
    populated route once it meets section 22.5.

### 22.4 Save architecture

-   Stable IDs for persistent entities.
-   Versioned serialization schemas.
-   Explicit ownership of persisted state.
-   Safe handling of destroyed, moved, or unloaded actors.
-   Incremental or region-based persistence where appropriate.
-   Migration tests between save versions.
-   Corruption detection and recovery.
-   Test save/load during active AI, combat, weather changes, and world
    transitions.

### 22.5 Rendering and performance

**Benchmark readiness:** Build playable content first. Defer formal
benchmarks, performance tuning and hardware qualification until a player
can travel from a shoreline spawn through streamed terrain into a populated
settlement with representative buildings, vegetation, materials, lighting,
weather, survival simulation and active AI (wildlife, infected and human
NPCs). A representative route is enough; the entire map need not be finished.
An empty blockout or template arena does not qualify. Until then, verify
gameplay and streaming correctness and investigate only concrete performance
problems that block play, unless the user explicitly requests benchmarking.

The game must pair its high-fidelity visual target with consistently
smooth performance. The high-end PC reference is an NVIDIA GeForce RTX
5080 paired with an AMD Ryzen 9 7950X3D, or comparable hardware. This is
a performance target, not the minimum supported specification. On this
class of system, a sustained 120 FPS in representative gameplay is the
desired goal while retaining high or very-high visual quality. A stable
60 FPS is the minimum performance floor for demanding benchmark scenes;
optimize for consistent frame pacing, not just average frame rate.

For Phase 0 comparisons, use 32 GB DDR5 on the reference PC and target
2560 x 1440 at High, 100% screen percentage, DX12/SM6, without dynamic
resolution, frame generation, VSync, or a frame cap. Compare Low and
Medium at the same resolution. Record hardware deviations, effective
quality settings, and rendering features with every result. Final
shipping settings require representative gameplay measurements. Do not
accept a favorable empty-scene result as proof of performance in dense
urban, weather, combat, or infected-population scenarios.

Evaluate: - Nanite and virtualized geometry where suitable. - Lumen or
alternative lighting strategies based on performance targets. - Virtual
Shadow Maps or suitable alternatives. - World Partition and HLOD. -
Temporal upscaling and frame generation options where supported. -
GPU/CPU profiling on representative hardware. - Scalability presets and
clear quality controls.

Do not lock the project to a rendering feature solely because it is
available. Validate each feature against target hardware and scene
complexity.

### 22.6 Animation and physicality

-   High-quality locomotion and transitions.
-   Weapon-ready, aiming, reload, and manipulation states.
-   Contextual interaction animations.
-   Injury-aware locomotion and posture.
-   Convincing melee anticipation, impact, and recovery.
-   IK and procedural adjustments used to improve contact and grounding.
-   Avoid animation systems that make the character slide, snap, or
    ignore collision.

### 22.7 Audio technology

Use spatialized audio and environment-aware processing. Prioritize
consistent distance cues and occlusion over excessive layers of
expensive effects.

------------------------------------------------------------------------

## 23. Content and Art Direction

### 23.1 Visual target

A highly polished, grounded, photorealistic aesthetic is a defining
quality bar. Environments, materials, lighting, weather, characters,
clothing, animation, and effects should be detailed and believable,
with strong material definition, natural lighting, credible scale, and
restrained color grading. Realism should remain coherent across visual
presentation and physical interaction; avoid a visibly stylized
appearance that undermines the intended immersion.

#### Model creation workflow

Use Blender and Tripo MCP for model creation and editing. Prefer Blender's
headless mode for tasks suitable for automated modeling, editing, or export;
use its graphical interface when visual inspection or manual work requires it.
Import and integrate the resulting assets through Unreal Editor, preserving the
project's asset naming and organization conventions.

### 23.2 Environment art

-   Dense but navigable vegetation.
-   Believable road and building wear.
-   Strong material variation and weathering.
-   Interior spaces with functional layouts.
-   Environmental storytelling through object placement.
-   Distinct regional identity.
-   Performance-aware asset density and streaming.

### 23.3 Character art

-   Diverse, believable survivors.
-   Practical clothing and equipment.
-   Layered damage and dirt states.
-   Distinct silhouettes and readable posture.
-   Facial animation used selectively for important interactions.
-   Avoid excessive cosmetic variation that does not support identity or
    gameplay.

### 23.4 Animation quality

Animation quality is a core requirement, not a final polish task. Combat
and movement systems must be designed with animation constraints in mind
from the beginning.

------------------------------------------------------------------------

## 24. Difficulty and Balance

### 24.1 Initial survival

The opening should be difficult, uncertain, and tense. The player begins
with limited resources and incomplete knowledge. Early success should
come from avoiding unnecessary danger and making sound decisions.

Survival-mode loot should be difficult and rare at an overall challenge
level comparable to DayZ's survival looting. Useful supplies and
high-quality equipment are not guaranteed at any location; use original
item distributions and tune them to the map and its risks. City mode
remains an intentional higher-abundance exception.

### 24.2 Difficulty dimensions

Allow tuning of: - Resource abundance. - Infected density and sensory
capability. - Human hostility and combat competence. - Wildlife
threat. - Environmental severity. - Injury consequences and recovery. -
Skill progression rate. - Starting supplies and location risk. -
Information and navigation assistance.

### 24.3 Difficulty integrity

-   Default settings should deliver the intended survival experience.
-   Difficulty settings should be explicit and understandable.
-   Avoid hidden rubber-banding.
-   Avoid spawning threats solely to punish player success.
-   Difficulty should emerge from the world and the player's choices.
-   The game should remain challenging after the player becomes
    competent.

------------------------------------------------------------------------

## 25. Replayability and Retention

The game should encourage return through meaningful unfinished goals,
emergent stories, and evolving world conditions---not manipulative daily
rewards.

Retention drivers: - Persistent world with consequences. - New survivor
starts in different circumstances. - NPCs and factions that evolve. -
Long-term base and community projects. - Skills and knowledge worth
developing. - Seasonal and weather variation. - Rare but plausible world
events. - Multiple approaches to major problems. - Discoverable
locations and stories. - A strong sense that the next expedition may
change the campaign.

Avoid: - Artificial timers designed to force daily logins. - Excessive
grind. - Loot rarity as the primary motivator. - Repetitive procedural
tasks without meaningful outcomes. - Unpredictable punishment that
invalidates careful preparation.

------------------------------------------------------------------------

## 26. Core Gameplay Loops

### 26.1 Minute-to-minute loop

Observe → assess risk → move or prepare → interact, scavenge, or fight →
manage immediate consequences → reassess.

### 26.2 Daily survival loop

Wake and assess condition → plan supplies and route → prepare equipment
→ travel and gather → handle threats and encounters → return or
establish temporary shelter → treat injuries, maintain equipment, eat,
and sleep.

### 26.3 Long-term campaign loop

Establish a foothold → build knowledge and capability → develop
relationships → secure infrastructure → influence local groups → explore
further → adapt to world changes → survive or die → continue through a
new survivor.

------------------------------------------------------------------------

## 27. Scope Priorities and Delivery Phases

The full vision is ambitious. Development must validate the highest-risk
systems before expanding content.

### Phase 0 --- Pre-production and technical validation

**Goal:** Prove the project's technical and design foundations.

Build a playable coast-to-inland route first, then layer survival,
environment and living-world prototypes onto it. Performance targets
guide design but do not block feature development. Benchmark only after
the route meets section 22.5.

Deliverables: - Core design and technical architecture. - Initial Survival
map blockout. - First-person and third-person
movement prototype. - Weapon handling prototype. - Melee timing and
hit-detection prototype. - Survival condition prototype. - Basic NPC
perception and decision prototype. - Weather and lighting visual test. -
Save/load architecture spike. - Starting-mode selection and save-flow
design. - Raw-input and customizable keyboard-binding design. -
Representative environment benchmark and hardware budgets once ready.

Exit criteria: - Both perspectives are viable. - Combat feels deliberate
and readable. - Core simulation can be saved and restored. - Performance
risks are understood. - The team has validated the intended visual
direction.

### Phase 1 --- Vertical slice

**Goal:** Deliver a polished, representative section of the final
experience.

Include: - One very large, contiguous initial Survival map, with
shoreline spawning and increasingly valuable inland areas. The Survival
menu supports multiple map choices and map-associated sessions/saves,
while initially offering this one map. - One safe-ish shelter and
several dangerous locations. - Player movement and perspective
switching. - Basic inventory and equipment. - Hydration, nutrition,
fatigue, temperature, and injury. - A representative set of real-world
firearms and melee weapons, with the broader catalog added in phases. -
Basic infected archetypes and group attraction. - Wildlife presence. - A
small set of human NPCs with distinct dispositions. - Basic trading and
one companion path. - Day/night and a small set of impactful weather
states. - Persistent world save/load. - Permanent death and new survivor
start flow. - A new-game choice between Survival and City modes, with
their distinct starting loadouts, infected populations, and loot
availability. - Raw keyboard/mouse input and a fully customizable
keyboard binding system.

Exit criteria: - A complete short survival campaign is playable. - The
player can die and continue in the same world. - At least one emergent
human interaction is meaningful. - Weather changes player decisions. -
Combat and survival are enjoyable without relying on large content
volume.

### Phase 2 --- Core survival game

**Goal:** Expand the vertical slice into a coherent playable survival
experience.

Include: - Expanded world region and points of interest. - Full core
survival and medical systems. - Food gathering, cooking, water
treatment, and storage. - Crafting, repair, and base security. - More
infected and wildlife behaviors. - NPC skills and progression. -
Companion orders and group needs. - Reputation and memory. - More
weather states and seasonal behavior. - Initial usable land vehicles
with condition, fuel, and repair systems. - Improved world persistence
and distant simulation.

### Phase 3 --- Social world and systemic depth

**Goal:** Make human society and the persistent world major sources of
emergent stories.

Include: - Multiple settlements and factions. - Negotiation, contracts,
trade, and conflict. - NPC relationships and social memory. - Group
leadership and internal disputes. - Expanded companion autonomy. -
Faction territory and resource simulation. - More authored narrative
content. - World events and regional state changes.

### Phase 4 --- Content, polish, and optimization

**Goal:** Deliver a stable, content-rich release.

Include: - Expanded environments and points of interest. - Additional
equipment, tools, and clothing. - Expanded wildlife and infected
variety. - Expanded vehicle roster, including aircraft and specialized
vehicle types. - Animation and audio polish. - Accessibility and
difficulty refinement. - Save migration and recovery hardening. -
Performance optimization and scalability. - QA, balancing, localization
readiness, and release preparation.

### Explicitly deferred until justified

-   Multiplayer or co-op.
-   Large-scale ambient traffic simulation.
-   Fully simulated ballistic wind and atmospheric physics.
-   Complex construction at arbitrary world scale.
-   Fully voiced procedural dialogue for every NPC.
-   Large numbers of simultaneously active high-fidelity NPCs.
-   Extensive underground or multi-region streaming systems.
-   Mod support and public scripting APIs.

Deferred does not mean permanently excluded. Each item requires a value,
cost, and technical-risk review.

------------------------------------------------------------------------

## 28. Minimum Viable Product Definition

The first shippable core experience must include:

1.  One compelling, very large, contiguous initial Survival map, with a
    shoreline start and progressively better inland loot, gear, vehicles,
    and opportunities; the Survival menu supports multiple maps and
    map-associated saved sessions.
2.  First-person and third-person gameplay.
3.  A functional survival loop with hydration, nutrition, fatigue,
    temperature, and injury.
4.  Credible firearm handling and consequential melee combat.
5.  Infected with sensory and group behavior.
6.  Wildlife with basic ecological behavior.
7.  Human NPCs with needs, dispositions, and meaningful interaction.
8.  At least one usable companion system.
9.  Basic reputation and memory consequences.
10. True-to-life dawn, morning, daytime, evening, dusk, and night cycles,
    plus complex, impactful weather.
11. Shelter, storage, scavenging, and basic crafting/repair.
12. Persistent world state.
13. Permanent survivor death and new survivor selection.
14. Stable save/load and acceptable performance.
15. Survival-mode loot scarcity that makes useful supplies difficult and
    rare to find.
16. Distinct animation styles for each melee weapon type.
17. Initial usable vehicle support, with the full roster described in
    Section 20 delivered in planned later phases.

Anything not required to validate or deliver these pillars is secondary.

------------------------------------------------------------------------

## 29. Quality Requirements and Acceptance Criteria

### 29.1 Gameplay

-   Every major survival mechanic has clear causes, effects, and
    countermeasures.
-   Combat outcomes are consistent with visible game rules.
-   Melee success rewards timing and positioning.
-   NPC behavior is understandable in retrospect.
-   Companions do not routinely obstruct, teleport, or ignore basic
    orders.
-   Death and new-survivor continuity work reliably.

### 29.2 Visuals and audio

-   Weather changes are visually coherent and synchronized with
    gameplay.
-   Lighting transitions do not produce obvious discontinuities.
-   Character movement is grounded and responsive.
-   Audio provides reliable directional and distance information within
    design limits.
-   Environmental assets meet performance and streaming budgets.

### 29.3 Persistence

-   Save/load preserves all critical campaign state.
-   No duplicate or lost persistent entities after load.
-   Entity identity remains stable across streaming and save operations.
-   Death transition does not corrupt or reset the world.
-   Save migrations are tested.

### 29.4 AI

-   NPCs respect perception and information boundaries.
-   NPCs have goals and can act without constant player direction.
-   Skill development is gradual and observable.
-   NPCs respond to relevant social events.
-   Distant simulation remains performant and coherent.

### 29.5 Performance

Set explicit targets after hardware selection. Initial planning targets
should include: - Stable frame pacing at the chosen target frame rate. -
No routine game-thread spikes from AI or persistence. - Bounded memory
and save growth. - Scalable rendering quality. - Predictable streaming
behavior during travel and combat.

Do not claim a performance target is met until measured in
representative worst-case scenes.

------------------------------------------------------------------------

## 30. Key Risks and Mitigations

  -----------------------------------------------------------------------
  Risk                    Impact                  Mitigation
  ----------------------- ----------------------- -----------------------
  Excessive system        Project never reaches a Phase scope; prioritize
  breadth                 polished playable state vertical slice and MVP

  NPC simulation          Performance and         Tiered simulation,
  complexity              behavior instability    bounded populations,
                                                  profiling

  Persistent world        Save corruption,        Stable IDs, versioned
  complexity              duplication, state      schemas, automated save
                          mismatch                tests

  Melee animation and     Unfair or inconsistent  Prototype early;
  collision               combat                  deterministic test
                                                  cases; readable
                                                  telegraphs

  Ballistics scope creep  High cost with limited  Start with perceptually
                          player value            important model
                                                  fidelity

  Photorealistic          Poor performance and    Hardware targets,
  rendering cost          long content iteration  scalability, benchmark
                                                  scenes

  Survival                Repetitive chores       Consolidate status,
  micromanagement         displace exploration    tune decay rates,
                                                  emphasize decisions

  Companion pathfinding   Frustrating group       Constrained formations,
                          behavior                robust navigation,
                                                  recovery behavior

  Procedural narrative    NPCs feel arbitrary     Ground decisions in
  incoherence                                     memory, needs, and
                                                  information

  Permanent death         Players abandon         Fair rules, clear
  frustration             campaigns               warnings, persistent
                                                  legacy, robust saves

  Feature-driven design   Systems exist without   Tie every system to a
                          improving the           pillar and measurable
                          experience              player decision
  -----------------------------------------------------------------------

------------------------------------------------------------------------

## 31. Design Decisions Still Required

These decisions should be resolved during pre-production rather than
silently assumed:

1.  **Setting and region:** Exact geographic inspiration, climate,
    season, and cultural context.
2.  **Infection model:** Whether infection is always fatal, treatable
    under strict conditions, or variable.
3.  **World scale:** Target traversal time, region size, streaming
    boundaries, and population density.
4.  **Survivor creation:** Traits, background selection, randomized
    attributes, and starting equipment.
5.  **Death continuity:** Exact rules for previous survivor remains,
    equipment, companions, and legacy knowledge.
6.  **Save policy:** Autosave cadence, manual save rules, and treatment
    of crashes or corruption.
7.  **Difficulty model:** Default parameters and which options are
    exposed.
8.  **Narrative structure:** Pure sandbox, authored campaign framework,
    or hybrid.
9.  **Vehicles:** Implementation sequence and simulation depth for the
    required vehicle roster.
10. **Target hardware:** Minimum and recommended PC specifications and
    performance targets.
11. **Content scale:** Expected NPC population, settlement count,
    infected density, and map size.
12. **Production constraints:** Team size, budget, schedule, asset
    strategy, and outsourcing assumptions.

------------------------------------------------------------------------

## 32. Guiding Design Tests

Every major feature should pass at least one of these tests:

-   Does it create a meaningful decision?
-   Does it make the world more believable?
-   Does it deepen a relationship or create a story?
-   Does it reward observation, preparation, or skill?
-   Does it make survival more tense without making it tedious?
-   Does it create a consequence that persists?
-   Does it support the fantasy of being a vulnerable survivor in a
    living world?

If a feature does none of these, it should be reconsidered.

------------------------------------------------------------------------

## 33. Final Product Statement

This project is a high-fidelity, single-player survival simulation about
living in a dangerous world that does not revolve around the player.

The player begins weak, poorly equipped, and uncertain. Survival depends
on practical judgment, physical preparation, skill, and relationships.
Firearms are powerful but consequential. Melee is a desperate and
demanding last resort. Human NPCs are independent actors whose
capabilities and loyalties develop over time. Weather and wildlife are
active parts of the environment. The world persists beyond the death of
any one survivor.

The intended result is not simply a game about collecting supplies and
killing infected. It is a game about building a life under pressure,
making choices that matter, and discovering what remains after that life
ends.
