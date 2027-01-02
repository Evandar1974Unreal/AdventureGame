# AdventureGame - Living Game Design Document

## 1. Purpose and status

This document brings the project's existing design information into one place
and provides a starting point for developing the rest of the game together. It
is a **working draft**, not a claim that every system below is final or that
every question has been answered.

**Title under consideration:** "Captive 2027" has been suggested as a project
name, but is not a final title. Choose an original public-facing title and check
its availability before release; the existing Unreal project and target names
remain unchanged.

Throughout this document:

- **Established direction** means a direction recorded in the existing project
  documentation or explicitly agreed for this draft.
- **Current baseline** means behaviour described as implemented in the existing
  documentation. Exact values and balance remain prototypes unless stated otherwise.
- **Open question** means a decision still to discuss. Examples in questions
  identify topics, not approved mechanics.
- **Proposal** means an existing future idea, not an approved commitment.

The baseline is collated from documentation; preparing this draft did not involve
a new source-code audit, playtest, build or test run. Technical details, acceptance
evidence and compatibility rules remain in the source documents linked below.
When the design changes, record the decision and update the relevant technical
documents as implementation follows.

**Reset direction:** The user says there are no saves to preserve and is open to a
major reset for the new design. Plan for a fresh start rather than treating existing
playthrough continuity as a design constraint. This does not itself delete files or
change the current compatibility safeguards; any implementation still needs an
explicit compatibility decision and must not silently overwrite existing saves.

## 2. High concept and direction

**Established direction:** AdventureGame is a Captive-inspired science-fiction
adventure with three gameplay modes: space combat and exploration to find planets
with bases, wilderness searches to find those bases on planets, and raids once
bases are found. Its ground experience is intended as a third-person squad
shooter with cover-based shooting: a four-droid squad explores generated modular
3D bases, combining combat, loot, objectives and progression puzzles. Rather
than moving the group as a single grid-based block, the aim is to expand the
inspiration into a deeper squad-based experience. Bases and art must be original,
not replicas of Captive's maps or artwork. The current playable base experience is
third-person and standalone; the planned cover system is not yet established as
implemented. The protagonist, Trill, discovers a droid control case and activates
the droids aboard a small troop carrier, which can store equipment and droid spares
between missions. The central objective is escape and rescue: Trill escapes in the
first mission group, then each later eleven-part group leads to rescuing one
imprisoned friend. Missions become more difficult and expansive as the player
progresses.

The generated campaign is an opt-in experience and does not replace existing
startup maps or game modes. Multiplayer work is paused; the documented
development-only trusted-LAN experiment is not a supported multiplayer mode.

### Intended player experience

**Established direction:** The journey should inspire **discovery and wonder**.
Moments of horror and dread, including major boss fights, keep the player wary;
they should not overwhelm the sense of adventure. Improving the droids' equipment
should create a growing **power fantasy**, even as the campaign becomes more
challenging. The player should never feel hopeless: there should always appear
to be a way forward.

These are experience goals, not a promise that any particular recovery mechanic,
boss design or progression balance is already implemented. How the game makes a
way forward apparent while preserving tension remains to be designed and playtested.

**Open questions**

- What should make this game distinctive beyond its inspirations?
- How should discovery, dread and growing power be paced across the journey?
- How should the rescue objective develop and resolve over the campaign?
- Which platforms, audiences, session lengths and accessibility goals should
  the eventual release target? The existing Windows development setup alone does
  not establish a release-platform decision.

Sources: [project progress](PROGRESS.md),
[generator documentation](Source/LevelGenerator/README.md).

## 3. Player journey and core loop

### Three gameplay modes

**Established direction:** The wider adventure has three connected modes:

1. **Space combat and exploration:** explore space and find planets with bases;
   space combat is part of this mode.
2. **Wilderness search:** search a planet's wilderness to find its bases.
3. **Base raid:** raid a base once it has been found.

These roles establish a direction of discovery from space to planet to base. They
are not yet a complete specification of how the modes play or transition. Planets
cannot be revisited after departure; other transition details remain open. The
reviewed documentation describes the base-raid prototype; it does not establish
playable space or wilderness modes. Their inclusion here is an agreed design
direction, not a claim that they already exist.

### Space combat and exploration

**Established direction:** The squad is aboard a small troop carrier rather than
a fighter. Its vault has a huge capacity for storing equipment, including droid
spares, between missions. The player transfers items by drag-and-drop, treating it
like a huge chest. Space exploration finds planets with bases. Space combat is
intended as a 3D shooter, with Wing Commander, Elite and No Man's Sky as points of
reference. The carrier starts with lasers, missiles and a shield; these can be
upgraded. Its exact controls, combat mechanics and encounters remain to be designed;
the ship remains a small troop carrier rather than a fighter. Exact vault capacity
and access conditions remain open.

Planet discovery is probe-led. The player starts with a probe leading to the
first base, and probes are also found as loot in bases. Probes are launched in
space to find bases; a probe designates the base type and whether the base is
compulsory or optional. After returning to orbit, the player can launch another
probe to begin a new expedition. Once a probe reaches its destination, navigation
uses a stellar map. The space journey has a 3D space-simulation feel with warp
effects, followed by a
planetary landing section. Space can feature asteroids, and planetary approaches
should offer attractive views. At minimum, landing should have a simple cinematic.
Whether asteroids are scenery or gameplay hazards remains open.

**Idea under consideration:** An interactive tunnel-shooter-style landing,
possibly piloting through squares to land safely. Repeated landings could become
irritating, so this is not an approved requirement; whether it is enjoyable and
how often it would occur need discussion and playtesting. The presentation and
controls for travel remain open; free-flight outside combat and a fully manual
landing are not established.

**Future upgrade stub:** The carrier's starting lasers, missiles and shield are
upgradable. Specific upgrades, acquisition, costs, effects and progression are not
designed yet; other ship upgrades remain a stub. Neither ship upgrades nor carrier
storage are claimed as implemented by the current base prototype.

**Open questions:** What exactly happens between launching a probe, its arrival,
stellar-map navigation, warp and landing? Is each step interactive, and how does
the player control the carrier? How are multiple probes used, identified and
managed? How do the carrier's combat controls, weapons and encounters work, and
when does combat occur? Where and when can the ship vault be accessed, and what can
it hold beyond equipment and droid spares?
What information or preparation carries into a wilderness search? What
does success or failure in space mean for the expedition?

### Wilderness search

**Established direction:** Search planetary wilderness on foot to find bases
at the start of the game. Initially, the base will be quite close; players can
follow landmarks to find their way. Droids start with only basic equipment and
no base-detection scanner. The **Wayfinder** is a specialist plugin that can be
bought in base shops or found as loot; it detects bases and pings their direction
on a compass. Wayfinders will have varying levels of ability. Planetary wilderness
can contain varied wild enemies, and later environments become more dangerous.
Wilderness areas grow as the game progresses, with denser trees and jungles.
The intended approach is to specify the environmental resources used for automatic
generation. Distant visible landmarks, such as radar dishes and aerial towers,
help players navigate. Planets cannot be revisited after departure. The generation
rules, asset selection, creature behaviour and relationship between danger and
progression remain to be designed; wilderness generation is not yet implemented.

The Wayfinder's ability levels, detection range and ping behaviour remain open.
It is one particular plugin, not a name for every plugin or a specification of
other functions. Base detection, its shop/loot availability and compass pings are
planned direction, not a claim that the current enemy/pickup sensor already
detects bases or that the Wayfinder is implemented.

**Scout drones:** A droid can remotely control a drone to explore more dangerous
areas without putting the droid at risk. Scout drones are distinct from probes
launched in space. A base can contain more than one drone. Drone acquisition,
control, range, the drone's own vulnerability and the exact limits of safe scouting
remain open; remote scouting is not currently implemented.

**Idea under consideration:** A rover vehicle could become available as the
player progresses into more dangerous areas. Its acquisition, purpose and
capabilities remain undecided; this is not a committed or implemented feature.

**Open questions:** How does the player control the squad during a search? How
quickly do search areas grow, and how are their resources, landmarks, visibility
and detection rules generated? What other challenges or discoveries exist along
the way, and how should wilderness danger increase? Can the player leave and
re-enter a base before completing its raid, while still on the same planet?

### Base raid

**Established direction:** After a raid, the squad uses explosives in the generator
room to destroy the base and prevent hostile forces from reinhabiting it. Activating
the explosive automatically places it on the floor; it cannot be activated outside
the generator-room zone. The player sets the timer between 30 seconds and two minutes.
Once set, the countdown cannot be changed or cancelled; the squad must escape before
it runs out, taking all the gear they carry. The base entry is the safe boundary.
Saving is unavailable from explosive placement until
the squad is clear at that boundary. Squadmates automatically flee by following the
leader. They return to the ship by the same route they used to reach the base. Once back in orbit, they
can launch a probe and begin the loop again. Scout drones are separate from these
space probes, and a base can contain more than one drone. If the player is caught
in the base explosion, they die and must reload an autosave or player save.
Explosives can be bought from a base shop or found in a cupboard or chest.

**Established consequences:** Gear outside the base is recoverable. Separated
droids are destroyed and must be rebuilt from scratch; their control chips, which
hold their experience and skills, are also lost. A broken droid can be carried by
another droid with sufficient space, providing a possible way to bring it out.
The player may choose to reload rather than accept a loss. Being caught in the
explosion still requires a reload.

The timer's increments remain open, as do the definition of a separated droid,
capacity and repair rules, and gear left inside. How automatic fleeing interacts
with existing programs, hold commands and multiplayer control also needs design.
How explosive availability
is balanced so the player has a way forward
remains open. Multiple discoveries must fit mission progression;
their selection and destination rules are not yet specified. Explosives, automatic
escape behaviour, destruction and the return journey are future design, not current
prototype behaviour. An opt-in version-2 generator prototype identifies and labels
an entrance room and a generator control room. A test-only armed countdown also
prioritizes following the controlled droid over AI hold, rally and chip rules without
altering them. A private test fixture can place an exact charge, advance its timer and
capture the squad roster and entrance presence at expiry. A provisional assessment lists
members outside the entrance and identifies when the controlled droid requires a restore;
it does not decide separation or apply losses. A private preflight checks a complete squad
at the entrance and lift safety. An internal, loss-free test transaction can verify a
checkpoint and advance directly to the next base within the same mission, then restore the
squad after navigation is ready. This is a placeholder, not the return journey; base 11,
losses and recovery are unsupported. Editor tests and separate-process cooked checkpoint
write and restore smokes passed. A private versioned intent marker makes the current build
refuse an ambiguous interrupted evacuation checkpoint; read-only inspection compares the exact
prior and proposed checkpoint identities without choosing either. An internal test can stage and
validate either matching checkpoint without committing recovery. Recovery, older-build protection
and crash durability remain unresolved before player-facing use. A prototype countdown display
is not visually playtested. Charges are not obtainable or usable in ordinary gameplay, and expiry
does not resolve survival or escape. This is dormant groundwork, not a playable escape; it
has no final reactor art, escape boundary or timed raid conclusion.

**Current baseline:** The player enters a generated base with four droids,
directly controls one and can switch between them. The squad explores rooms,
corridors and different elevations, deals with enemies, collects and manages
equipment and supplies, and powers or unlocks the route forward.

A documented base route is:

1. Explore and locate the keycard.
2. Activate the security switch.
3. Route power through source, relay, security and lifts.
4. Complete the objective and use the exit.
5. Continue to the next base with the squad's persistent equipment and resources.

Stairs and lifts connect elevations. Landing lift controls call the platform;
platform controls start travel. Mandatory puzzle progress does not depend on
obtaining random equipment. The world continues while inventory, chest and shop
interfaces are open.

This is the current implemented base route, **not an agreed final raid design**.

### Connecting the modes

**Open questions**

- How do the timed base escape, return through the wilderness, boarding and
  departure play? How is separation determined, and how is outside gear recovered?
- How do droids, carried equipment, resources, discoveries and consequences carry
  between modes? Can the player re-enter a base before its destruction while still
  on the same planet?
- Which activities should occupy most of the player's time, and what should make
  repeating them satisfying across all three modes?
- How should exploration, squad management, combat, puzzles and resource
  management balance against each other?
- What should distinguish a successful expedition from merely reaching the exit?
- How much information should be available before committing to a route or fight?

Sources: [generator documentation](Source/LevelGenerator/README.md),
[itemisation documentation](Source/InventorySystem/README.md).

## 4. World, setting and story

**Established direction:** The game has a science-fiction setting with droids and
modular bases. The protagonist is **Trill**. At the start, Trill finds a droid
control case and activates the droids aboard a small troop carrier. The central
story is **escape and rescue**: Trill escapes in the first mission group, then
each later eleven-part group leads to the rescue of one friend who was also
imprisoned. Missions become more difficult and expansive with progression. This
opening is inspired by Captive; the game's own story, bases and artwork must be
original.

### Rescue structure and names

**Established direction:** Within a rescue set, the first nine missions locate
the shield base using coordinates held in security bases. The tenth destroys the
prison's shield at the shield base, which also holds the prison location; the
eleventh is the prison raid to release the captive. Each mission references a base
in the existing eleven-base group; as the story progresses, a mission can also
involve interlinked bases. Trill's initial escape follows the same structure:
missions 1-9 find the shield base, mission 10 destroys the prison shield and reveals
the prison location, and mission 11 raids the prison to release Trill.

**Idea under consideration:** Generate original science-fiction names using the
same seed. Trill's name is fixed; which other names are generated, the seed's
relationship to world and base identities, and name-generation rules remain open.
No external generator or name list is selected. Seeded names and the rescue
structure are design ideas, not implemented features of the current prototype.

During the first missions, the player gradually discovers that a government captured
and imprisoned thousands of people for thought crimes, locking them away in suspended
animation. Trill's friends were part of a free-thought movement arrested and
incarcerated by the last galactic authority. The galactic empire has fallen, and its
bases are now abandoned and autonomous, filled with mutants and machines. The
narrative explores **rebirth, discovered loss and redemption**.

### Discovering the past

**Established direction:** The player finds news and information by hacking
computers in bases, using technology and passwords dropped by mutated enemies.
Passwords and codes are guaranteed to be obtainable from creatures in the area
or, in some cases, from a chest. A player who kills all the relevant creatures and
opens all the relevant chests will always obtain the code. The intended experience
is to uncover the wider history during the journey rather than know it all at the
start. Exact placement and rules must preserve that guarantee and avoid trapping
required codes behind the locks they open.

**Implementation status:** This history and its narrative-discovery systems are
future design, not documented features of the current playable prototype. Existing
base interactions and enemy drops should not be mistaken for computer hacking,
password drops or authored story delivery.

**Open questions:** Who are Trill's friends, what are the free-thought movement's
history and aims, and who were those responsible for its imprisonment? What happened
to the empire, and how much time has passed? How does the first mission group
accomplish Trill's escape? The friends' number, identities, locations and rescue
order, the details of locating coordinates, shield
destruction and prison raids, and the final outcome remain open. How do hacking
technology and passwords work, which information is required rather than optional,
and how are guaranteed sources placed and preserved? The relationship between
story discovery and procedural missions remains to be designed.

Source for the existing baseline: [project progress](PROGRESS.md). The opening,
carrier and escape-and-rescue story are design direction, not documented implemented
features.

## 5. The squad and droid instructions

**Established direction:** The player has a four-droid, third-person squad and
physical instruction chips. In combat, a droid can follow its internal program,
created by the player as a set of commands, or be controlled by a multiplayer
participant. The player cites Final Fantasy XII's command-set approach as an
inspiration; the game's own instructions and interface remain to be designed.
The current player-controlled droid is also directly controllable in standalone.

Multiplayer droid control is intended future design, not currently supported
campaign gameplay. Multiplayer implementation remains paused. Detailed command
rules, cover behaviour and how control is assigned or handed back remain open.

**Instruction progression:** Instructions start with basic behaviours such as
following the leader and targeting the nearest enemy. Later options expand to
percentage-based rules, healing, energy conservation, using cover and protecting
other droids. Exactly how and when instructions unlock, their conditions and
behaviour, and how they interact with repair tools, nanites and power remain to
be designed. These are intended capabilities, not a claim that the full progression
or advanced behaviours are implemented.

**Processor capacity proposal:** Processors would provide five instruction slots
per processor level. This counts program rows, not CPU bandwidth for modules or
physical frame module slots. How processor levels relate to the prototype's marks
and to the CPU and control chip remains open, as does migration of existing
programs. This is a proposed future change, not the current capacity rule.

**Current baseline**

- The player switches direct control with F1-F4; each droid retains its own
  health, equipment, inventory and power stores. H toggles squad hold/follow and
  G rallies squadmates.
- Processor items carry editable instruction programs on the exact physical item.
  Their engineering mark, independently of rarity, limits the number of stored
  rows:

  | Processor mark | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  | --- | --- | --- | --- | --- | --- | --- | --- | --- |
  | Stored rows | 2 | 3 | 4 | 6 | 8 | 10 | 12 | 16 |

- Each row has an enabled state, condition, target, action and threshold.
  Conditions include enemy visibility/range, health, energy, empty magazine and
  distance from the leader. Health and energy thresholds already use percentages.
  Actions include attack, reload, supply, follow and hold. Disabled rows still
  occupy space; existing thresholds do not establish the planned instruction
  progression, healing or energy-conservation behaviour.
- Rows are considered in priority order: the first matching actionable row wins.
  If none applies, the squad adapter falls back to following the leader. Human
  control and disabled state suspend autonomous selection.
- P opens the real-time chip editor. Edits remain a draft until applied.

**Established direction:** The intended squad HUD includes a live readout of
what each droid's program is currently doing, so the player can judge whether
the squad is functioning or a droid may be repeating an action. Seeking cover
and covering fire are examples of possible future readouts, not actions supported
by the current chip program. The readout is not a commitment to automatic loop
detection.

**Established recovery direction:** A broken droid can be picked up and carried
by another droid if the carrier has sufficient space. Repair kits or nanites can
repair damaged parts; droids can also have repair tools. Nanite units are intended
as later healing-like upgrades. Whether and how these methods restore a completely
broken droid, carry capacity, costs, availability and detailed repair mechanics
remain open. These are future design directions, not features claimed for the
current prototype.

**Open questions**

- How distinct should individual droids become in role, identity and capabilities?
- How and when are advanced instructions unlocked, and how do percentage rules,
  healing, energy conservation, cover and protecting other droids work?
- How do proposed processor levels map to current marks, and how are existing
  programs preserved if instruction capacities change?
- Which additional conditions and commands should players be able to program,
  including supporting fire, and how are priorities communicated?
- How should multiplayer participants claim droids, and what happens to their
  programs when participants take or release control or disconnect?
- What degree of autonomy and programming complexity should the finished game
  expect from players?
- What are the intended consequences of a droid being disabled, and what recovery
  choices should the player have?

Source: [itemisation documentation: physical instruction chips](Source/InventorySystem/README.md#physical-instruction-chips).

## 6. Character progression

**Current baseline:** Droids improve through their equipment and available
resources. Weapons have strength and dexterity requirements; internal devices
and equipment can change attributes, armour, sensor range and other evaluated
effects. Better physical batteries, generators, backpacks and Processor chips
change capacity, output, storage or available instruction rows. Equipment can
also become unusable when supporting requirements are no longer met.

**Established direction:** Future droid progression includes skeleton upgrades
alongside armour, power cells, batteries, control chips and other equipment. A
skeleton upgrade replaces the droid's whole frame and can only be performed aboard
the ship because of the nature of the process. The initial frame classes are
light, medium and heavy; they have distinct niches, speeds, weapon weight limits
and armour weight limits. From light to heavy, frame strength rises and agility
falls. Frame and armour-piece stats determine speed, strength, agility and
individual limb damage capacity. Each frame has a limited number of slots for
upgrades or modules. Type 1 frames in each class are envisaged with one or two
slots; legendary variants might have eight. Modules in those slots use CPU
connections, each requiring processor bandwidth. Starting CPU capacity is proposed
at 10 to allow experimentation; higher-level modules require more bandwidth, while
high-end CPUs have 100 or more CPU slots of capacity. These CPU capacity units are
separate from physical frame module slots. The player manages CPU bandwidth;
unsupported modules are disabled. A CPU can be upgraded aboard the ship by copying
the droid over to the replacement
CPU. Exact slot counts, module requirements, scaling, how disabled modules are
selected and the replacement procedure remain open; these systems are not yet
implemented.

### Intended power curve

**Established direction:** Droid power should progress broadly linearly, with
noticeable jumps when the player finds new levels of equipment. Moving from a
knuckle-duster to swords is an example of a meaningful weapon milestone. New
armour and power-plant levels should likewise create jumps in capability and
support greater equipment use. The precise effects and dependencies of these
upgrades still need design.

The curve is a future balance goal, not a claim that the current item ladder
already provides those jumps. It should support the power fantasy while keeping
later missions challenging and a way forward apparent. Exact values, timing,
loot availability and the interaction of armour, power plants and equipment
requirements remain open for discussion and playtesting.

**Established direction:** Droids earn experience from damage and kills. Players
spend that experience on skills used to meet equipment-use requirements. A droid's
control chip holds its experience and skills. Losing the chip when a separated
droid is destroyed loses that progression; a new droid must be built from scratch,
unless the player chooses to reload.

When a droid levels up, the player can choose a skill to level. Reaching level 5
in a skill can unlock a more complex skill in the same tree. As the droid's skills
reach certain thresholds, further skill trees unlock; unarmed, blades and guns are
an example of the intended progression. Weapon skill trees include unarmed, daggers,
swords, pistols, rifles, lasers, energy weapons and heavy weapons, with weapon types
unlocking further down the trees. Some weapons require skill levels in multiple
trees: an energy sword, for example, requires both sword and energy-weapon skills
at specified levels. Exact branches, thresholds, costs and unlock rules remain open.
This skill progression is future design, not an implemented system.

A shipboard CPU upgrade copies the droid over to the replacement CPU, allowing
the droid's progression to carry forward. The exact data copied, transfer process
and treatment of the old CPU remain open; this does not establish a backup or
recovery system for a CPU lost with a destroyed droid.

Which damage counts, how experience is attributed or shared, any further skill
categories, costs and requirements, and how the CPU, control chip and existing
Processor relate to one another remain open for design.

**Current baseline:** Item tier, engineering mark and rarity are separate. A
higher-mark Processor has room for more instruction rows; rarity is not the
capacity measure. The existing prototype's Processor stores instruction programs;
it is not documented as storing experience or skills. A final character-level,
experience curve, skill system, class or permanent-upgrade design is not established.

**Open questions**

- Should improvement belong to the individual droid, its equipment, the squad
  as a whole, or some combination?
- What choices should create distinctive droid roles? Should those choices be
  reversible, and at what cost?
- What, if anything, should persist independently of an item when it is replaced?
- What are the exact frame slot counts, CPU capacities and module bandwidth
  requirements, and how should they scale? How are unsupported modules selected
  for disabling, especially if a replacement frame or CPU cannot support a loadout?
- What are the skills and weapon-type unlocks within each tree, their level-5
  unlocks and thresholds for opening further trees? How does experience translate
  into droid levels and skill choices, and what levels do hybrid weapons require?
- What is copied during a CPU upgrade, and what happens to the original CPU?
- How should attributes, Processor programs, equipment requirements and physical
  power interact as the campaign progresses?
- How should new players understand improvement without obscuring meaningful
  trade-offs?

Sources: [itemisation documentation](Source/InventorySystem/README.md),
[project progress](PROGRESS.md).

## 7. Base, mission and level progression

**Established direction:** Planets and wilderness searches form part of finding
bases to raid. The player begins with a probe leading to the first base and can
find more probes in base loot. Planets are to be part of the seeded generation
system. The first mission group leads to Trill's escape; each later eleven-part
group leads to rescuing one imprisoned friend. In each rescue set, missions 1-9
locate the shield base, mission 10 destroys the shield and reveals the prison
location, and mission 11 raids the prison to release the captive. Missions grow
more difficult and expansive through a mix of larger bases and more complex
objectives and routes.

Probes designate base type and whether a base is compulsory or optional. Optional
bases are challenging, loot-rich diversions intended to help players strengthen
their squad; they are not required for campaign progression. The intended base
types are:

| Base type | Role |
| --- | --- |
| Security | Holds coordinates for the shield base. |
| Shield | Controls the prison force field and holds the prison location. |
| Prison | Heavily fortified rescue mission with bonus probes. |
| Museum and storage | Contains a good quantity of equipment for restocking and repairs. |
| Vault | Holds the best equipment under heavy guard. |

Storage and vault bases are optional: they are not needed for the story and are
found using extra probes. Whether museum bases have the same classification, and
whether museum and storage are distinct types, remain open. Probe presentation,
difficulty and reward balancing, and their relationship to mission-group numbering
also remain to be designed. These are future design directions, not implemented
probe or base-type systems.

Each of the eleven story missions references a base in the existing eleven-base
group. As the story progresses, a mission can include interlinked bases under the
same mission. The prototype calls the entire eleven-base group a mission; this GDD
uses **story mission** for an individual step and **mission group** for the set to
make that distinction clear.

Trill's first mission group follows the same nine-mission shield search, shield and
prison structure as the later rescues. How extra linked bases connect and participate
in objectives, destruction and progression remains open. Planet/probe mapping,
generation identity, save compatibility and exact scaling also require design.
Do not assume extra bases fit the current numbering
formula or alter existing recipes without a compatibility decision. Linked bases
and the story structure are future direction, not implemented behaviour.

**Current baseline**

- A mission has eleven bases. Base eleven leads to the next mission after the
  next complete mission has been validated. Inventory, equipment, ammunition
  and health carry forward. The prototype advances directly between bases; how
  those transitions will work with space and wilderness is an open design question.
- Each new base has its own generated layout, encounter and loot identity,
  entrance shop and, where suitable wall space exists, generated chests. Chest
  storage and shop buyback belong to that base and do not travel. The exit warns
  and requires confirmation if chest items will be left behind.
- The documented numbering is `Seed = ((Mission - 1) * 11) + Base`, with
  mission starting at 1 and base ranging from 1 to 11. The complete layout
  identity also includes generator version, catalog fingerprint, settings and
  accepted retry; the seed by itself is not a compatibility guarantee.
- Layouts use connected rooms and corridors, branches, optional loops, multiple
  elevations, stairs and lifts. Required keycard, switch, power, objective and
  exit dependencies are validated; optional routes must not bypass gates.
  Whole missions are approved atomically with bounded attempts.
- Current loot tier is `clamp(1 + (level number - 1) / 2, 1, 64)`. This is a
  prototype item-eligibility rule, not a finalized difficulty or pacing curve.

**Open questions**

- What should change from base to base and from mission to mission?
- How do planets and probes map to the eleven story missions and their referenced
  bases? When and how are additional linked bases introduced under one mission?
- How are museum bases classified, when is a probe's type and status shown, and
  how are optional-base challenge and loot balanced? Are further base types needed?
- What does a planet seed determine, and how are its identity and a discovered
  probe linked to existing base recipes? How is access to the first and later
  destinations guaranteed?
- What should determine challenge, rewards, objective variety and pacing across
  space, wilderness and raids?
- How long should a base or mission feel, and what reasons should the player
  have to explore optional routes?
- How does each mission group's final base relate to its escape or rescue objective?
- Is there a defined campaign conclusion or longer-term structure?

Sources: [generator documentation](Source/LevelGenerator/README.md),
[itemisation documentation](Source/InventorySystem/README.md#progression-and-weapon-mechanics),
[project progress](PROGRESS.md).

## 8. Combat, enemies and survival

**Established direction:** Ground combat is intended to be a third-person squad
shooter with cover-based shooting. This develops the original dungeon-exploration
premise into a more detailed squad experience, rather than moving all four droids
as one grid-based block. Major boss fights should contribute moments of dread and
keep the player wary, balanced against the growing power of better-equipped droids
and the sense that a way forward exists. Frame and armour-piece stats are intended
to determine individual limb damage capacity, with impacts on collision meshes used
to track damage to the affected limbs. When an arm reaches its damage limit, the
droid cannot use the weapon in that arm; a leg reaching its limit slows the droid's
movement. Repair kits or nanites can repair parts. Impact mapping, other attack
and damage cases, the amount of slowing and detailed repair rules remain open. How
cover works for the controlled droid, squadmates and enemies also remains to be
designed; neither the planned limb system nor cover-based shooting is implemented.

**Current baseline:** Left click attacks, and R reloads applicable weapons.
Available family mechanics include melee sweeps, ranged hitscan, held automatic
fire, energy lasers, radial cannon impacts and short-range spray attacks.
Unarmed fist attacks need neither ammunition nor energy. Armour contributes to
a shared mitigation pool; limb-specific damage or destruction is not implemented.

The documented enemy archetypes are:

| Archetype | Current role |
| --- | --- |
| Small | Mobile melee |
| Human-sized | Mobile ranged sentinel |
| Large | Room-confined guard with a 0.8-second attack warning |
| Boss | Room-confined guard with a 1.2-second attack warning |

Enemies use sight-based behaviour including patrol, engagement, searching and
returning to their home area. Heavy and boss attacks show a warning; leaving
range or breaking sight before impact can avoid damage. Large and boss guards
are not documented as traversing droid corridors or lifts. Hearing investigation,
complex boss phases, projectile flight and elemental damage-over-time are deferred.

Supply packs restore 25 health and reserve ammunition in the current baseline.
**Established direction:** After failure, the player can return to an autosave or
a player-created save. The consequences of disabled droids, save cadence, final
difficulty and combat feel need further design and playtesting.

**Open questions**

- What should combat reward: positioning, preparation, squad commands, equipment
  choices, reactions or some combination?
- How should the player read enemy intent, threats and damage?
- What should failure, disabled droids and recovery cost?
- How should enemies and encounters evolve over a mission and campaign?

Sources: [itemisation documentation](Source/InventorySystem/README.md#enemies-gold-and-dungeon-shops),
[project progress](PROGRESS.md).

## 9. Power and resource management

**Current baseline:** Each droid has separate physical internal-battery and
generator slots, independent of torso armour and backpacks. Battery charge
powers movement, energy weapons and active devices. Generators consume stored
fuel while charging, and portable batteries and fuel cells retain their exact
contents when moved or saved.

| Model | Internal/portable battery capacity | Generator output per second | Loot unlock tier |
| --- | --- | --- | --- |
| MK1 | 100 | 5 | 1 |
| MK2 | 200 | 10 | 9 |
| MK3 | 300 | 15 | 17 |
| MK4 | 400 | 20 | 25 |

Generator and corresponding fuel-cell capacity are also 100/200/300/400.
Generator fuel converts one-for-one to energy while charging; the current power
plant labels do not imply different fuel technologies. A droid with no battery
or no charge retains reduced movement rather than becoming immobile.

Generated rooms alternate reusable mains charging consoles and low wall sockets,
currently supplying 20 and 5 energy per second respectively. Room circuit gates,
proximity and a clear path apply. An internal connection pauses onboard fuel
generation; charging a portable battery does not. Connections are transient.
Supply packs do not refill physical battery energy.

Sensor scans and energy weapons draw from the physical store; installed active
plugins add documented costs. There is no passive idle drain in this baseline.
In standalone, a controlled droid can aim at a nearby living squadmate and press T
to transfer up to 25 energy between their installed batteries, subject to range,
clear reach, available charge and representable exact conservation. This is a
prototype interaction, not the final shutdown and recovery system.
All numeric values are subject to balance discussion.

**Established direction:** Each droid has a rechargeable battery that supplies all
its modules, including passive effects. Individual modules can be switched on or
off in the droid summary window; plugin power controls are also intended for the
HUD. A power cell fits to the frame, acts like a small generator to recharge the
battery, and comes in various sizes. Different cells use different fuels, including
liquid fuel, fuel pellets and deuterium, and need to be kept supplied. The final
cell is intended to have an infinite fuel source; a zero-point energy cell is under
consideration for it.

When a droid runs out of battery power, it powers down. A powered droid can come
to recharge it; a fitted power cell allows it to recharge itself. Fuel requirements,
size differences, recharge conditions, rates, restart behaviour, the final cell's
mechanics and the relationship to other generators and charging points remain to be
designed. These are future changes: the current prototype instead retains reduced
movement at zero power, uses its existing fuel model and does not implement passive
plugin drain.

**Open questions:** How much pressure should resource scarcity create? How
should power information be presented, and how should charging affect the
rhythm of exploration and combat? How do cell-powered self-recharge and
powered-droid assistance work, especially when all droids run out of power?

Source: [itemisation documentation: physical droid power](Source/InventorySystem/README.md#physical-droid-power).

## 10. Inventory, equipment and itemisation

**Current baseline**

- Every droid has a separate 64-slot baseline bag and equipment. Backpack models
  increase capacity to 80, 96, 112 or 128 slots. The backpack shares its slot
  with the Survey Sensor. Removing or replacing a pack cannot discard items from
  slots that would be lost.
- The native version-4 catalog contains 330 definitions: 33 weapons, 273
  anatomical armour pieces, four internal devices, four backpacks and sixteen
  physical power items. Armour covers 21 anatomical slots.
- A base definition identifies an item's type; rolled tier, engineering mark,
  rarity, perks and exact instance identity are separate. Mutable ammunition,
  battery charge, fuel and chip programs remain with their exact instances.
  Rolled items do not stack and are not rerolled by moving or restoring them.
- Poor and Common items have no random perks; Uncommon, Rare and Epic have one,
  two and three respectively; Legendary has two plus an authored signature.
- Strength, dexterity, armour and other evaluated effects are recomputed from
  equipment. Requirements for a weapon are evaluated without counting that
  weapon's own bonuses.
- The graphical inventory supports drag/drop and right-click actions. The
  selected droid has eight transient hotbar entries.

The full weapon families, rarity effects, formulas and compatibility contracts
are documented in the itemisation guide. Current item counts and tuning describe
the prototype catalog, not a promise of final content or balance.

### Simplified armour and droid upgrades

**Established direction:** Simplify player-facing armour to six parts:

1. Torso
2. Head
3. Left arm
4. Left leg
5. Right arm
6. Right leg

Existing armour meshes may still be mounted as components of a complete part,
rather than each piece being managed as a separate armour item. Skeleton upgrades
replace the whole droid frame, and the replacement can only be carried out aboard
the ship. The initial light, medium and heavy frame classes are intended to fill
different niches, with differing speeds and limits on weapon and armour weight.
Light frames have low strength and high agility; medium frames sit between them;
heavy frames have high strength and low agility. Frame and armour-piece stats
together determine a droid's speed, strength and agility, as well as individual
limb damage capacity. Frame and armour class compatibility is:

| Frame | Allowed armour classes |
| --- | --- |
| Light | Light |
| Medium | Light, medium |
| Heavy | Light, medium, heavy |

This compatibility lets a droid upgrade to a heavier frame and continue using its
existing compatible armour without first acquiring a complete set in the new
frame's armour class. Other equipment and weight limits still apply.

Use colour, texture and size to visually distinguish frames and armour; the best
armour should have especially impressive styles. Each frame limits the number of
upgrades or modules it can hold: Type 1 frames are envisaged with one or two slots,
while legendary variants might have eight. Slotted modules use CPU connections and
require processor bandwidth, with a starting CPU capacity proposed at 10 and high-end
CPUs having 100 or more capacity slots. Higher-level modules require more bandwidth.
Players manage bandwidth and unsupported modules are disabled. A CPU can be upgraded
aboard the ship by copying the droid over to the replacement. Exact stat calculations,
limb-damage behaviour, slot and bandwidth values, visual tier mappings and weight
limits remain open. Power cells, batteries and control chips remain other upgrade
areas.

**Weight direction:** Equipped weight and carried backpack weight are separate.
Fitted armour counts against the skeleton's equipment limit, not the backpack's
carry limit. Backpacks can be upgraded; specific anti-gravity technology is a
possible way to increase carry-weight capacity. Its availability, operation and
power requirements remain undecided. The precise treatment of equipped weapons
and other non-armour items is still to be designed.

**Current baseline:** The prototype still has 21 anatomical armour slots and
273 armour definitions, plus separate power and chip systems. Existing backpacks
increase bag slot capacity; the proposed equipped/carry weight rules and
anti-gravity backpack technology are not claimed as implemented. The six-part
model and skeleton upgrades have not been implemented. Existing asset meshes,
rigs and animations require fit and compatibility review; using multiple meshes
for one part must not be mistaken for separate player-facing armour slots.

**Compatibility decision required before implementation:** Design how existing
21-slot equipment, exact item instances, definitions and saved checkpoints will
be handled when moving to six parts. Do not silently discard or merge items, reroll
existing gear, renumber serialized slots, or assume a migration policy has been
agreed. Keep power and chip systems intact unless their own changes are designed.

**Open questions:** Which existing meshes make up each part, including pieces
without an obvious six-part mapping? How do part stats and requirements work?
What are each frame class's niche, speed and weight limits? How are equipped
weapon weights handled, and how are the individual equipment limits calculated?
How are carry weight, backpack slot capacity and potential anti-gravity upgrades
related? What happens when either limit is exceeded or a new frame cannot support
the current loadout? How is a frame acquired, and what happens to the droid's
equipment and identity during shipboard replacement? How are legacy equipment
and saves presented or migrated?

### Droid plugins as technological abilities

**Established direction:** Plugins can provide a range of abilities, acting in
some ways like a technological equivalent of a magic system. Plugin abilities
consume power through the droid power economy, including passive effects. Modules
can be switched individually in the droid summary window; a power button on the
HUD is also intended for plugin control. Starting droids have only basic equipment;
the Wayfinder base-detection plugin is acquired later through base shops or loot,
with varying levels of ability.

The capabilities discussed so far include:

- **Discovery:** scan for items; Wayfinder detects bases and pings their direction.
- **Protection and offence:** provide shields, increase damage or improve resistances.
- **Traversal:** enable walking on ceilings.
- **Remote scouting:** a droid controls a scout drone to explore dangerous areas
  without putting the droid at risk; these drones are not space probes.
- **Repair:** repair kits or nanites repair damaged parts; later nanite units are
  intended to provide healing-like repair abilities. Whether nanite units are
  plugins and how they operate remain to be decided.

These are intended capability ideas, not a complete or finalized plugin list.
Wayfinder names the base-finding device specifically, not the whole family.
Expanding the idea further is under consideration. Design original devices and
mechanics rather than reproducing another game's list or presentation.

**Current baseline:** The prototype has internal devices and an enemy/pickup
sensor; active scans and other active plugin costs use physical battery energy.
Passive plugin drain and the planned HUD power button are not implemented by
this baseline. The capabilities listed above are not all implemented: Wayfinder
base detection, shields, resistances, ceiling walking and remote drone scouting
remain future design work. The exact relationship between existing damage bonuses
and any new damage-boost plugin remains to be designed.

**Open questions:** Which abilities are active or passive? Does the HUD button
control each plugin individually or a group, and how does control work across
droids? What are the energy costs and detailed recharge and restart rules? How are
plugins equipped, upgraded and balanced? What do the different ability levels change?
How do they interact with droid roles, instruction chips, environments and squad
control? Which additional plugin functions would make exploration and combat fun?

**Open questions:** What item choices should be most meaningful? How should
item quality, rarity and upgrade cadence feel over a campaign? What inventory
management burden is desirable?

Source: [itemisation documentation](Source/InventorySystem/README.md).

## 11. Loot, gold, shops and storage

**Current baseline**

- Enemies grant shared squad gold and one exact rolled gear pickup on death.
  Rewards are tied to the generated placement and must not be duplicated.
- Each base's entrance shop starts with eight finite stock entries, including
  basic weapon, fuel, battery and backpack options plus equipment rolls.
  Purchases and sales use the shared wallet; sold exact items enter finite
  buyback stock. Reopening the shop does not reroll its inventory.
- A new generated chest, where placement permits one, has 16 slots and starts
  with two independently rolled items. The player can transfer exact items
  between chest and the selected droid. Storage belongs to the current base.
- Shop transactions and chest changes are included at checkpoints; a trade
  does not automatically create a checkpoint.

The existing price formula and stock selection are prototype rules. Health and
ammunition shop packs, crafting and repair are not part of the current
documented implementation.

**Economy direction:** Prices should not increase as gameplay progresses; instead,
more advanced items should cost more. Balance prices and purchase limits against
the cash available to the player, taking changing item sale values into account.
Exact buy and sell values, cash rewards and limits remain to be designed; this is
future balance direction, not a claim that the prototype's formula already provides
it.

**Established direction:** The ship has a huge-capacity vault for equipment and
droid spares between missions, distinct from each droid's bag and base-local
chests. Treat it like a huge chest: use drag-and-drop to transfer items between the
vault and a droid's inventory. Its precise capacity and access conditions remain
open. Transfers must preserve exact item identity and mutable state, as with existing
chests. The vault is planned, not implemented in the current prototype.

**Open questions:** What economy pressure should the game create? How should
cash rewards, item sale values, purchase limits and advanced-item prices be
balanced together? How should loot, shops and exploration complement one another?
Should storage, trading, crafting or repairs change as the design develops?

Source: [itemisation documentation](Source/InventorySystem/README.md#enemies-gold-and-dungeon-shops).

## 12. Controls, UI and accessibility

**Established direction:** The interface should feel like using a computer screen,
without directly copying Captive's display pattern. Panels can be opened, closed
and docked. Four individual droid panels sit at the top of the screen. Each shows
health, battery charge, current weapon and a live readout of the program step or
action currently being used. The readout should help the player see at a glance
whether the squad is functioning or a droid might be stuck repeating itself. The
droid summary window also lets the player switch individual modules on and off.

and equipment. The previously agreed plugin power control also belongs in the
HUD; its exact placement and behaviour remain open.

This is intended interface direction, not a claim that dockable panels or the full
per-droid panel workflow already exist. The current prototype strip does show the
current instruction or control state, but it does not detect loops and long text can
be clipped in narrow panels. Additional information, docking behaviour, panel
persistence, input handling and how much screen space they use remain to be designed.

**Current baseline:** The opt-in campaign uses the following documented controls.
These are current bindings, not an approved final control scheme.

| Input | Action |
| --- | --- |
| WASD / mouse | Move / look |
| E / Shift+E | Use or connect charging point to internal / selected portable battery |
| Left click / R / V | Attack / reload / sensor scan |
| T | Transfer battery charge to an aimed nearby squadmate |
| F1-F4 / H / G | Select droid / toggle hold-follow / rally |
| P / I | Open chip editor / inventory |
| Drag-drop / right-click | Move or equip / use an inventory item |
| 1-8 | Use transient hotbar entries |
| Up/Down / Enter / C / X | Keyboard selection / equip / use / drop |
| F5 / F9 | Checkpoint / restore |
| F6 / F7 / F8 | Cycle manual slot / save / restore in standalone |
| Page Up / Page Down / Home | Cycle autosave slot / restore / change interval in standalone |
| F11 / Escape | Open / close the standalone save browser |

The existing HUD includes a four-droid strip showing health, battery, equipped
weapon and live instruction or control state, plus item information and interaction
feedback. The strip is not dockable; clicking a panel while inventory is open selects
that droid and closes inventory. Automated tests cover the displayed state and selection;
headless checks do not replace a rendered usability review.

**Open questions:** What additional information and controls belong in each
droid's panel, and how should the selected droid be indicated? How should the
readout represent direct control, disabled droids or fallback behaviour, and what
helps players recognize repeated actions? How should status and equipment views
open, dock and close without obscuring play? Does the layout persist between
sessions or modes? What control remapping, input devices, text sizing, colour
alternatives, readable warnings and other accessibility requirements should the
game support? What information is essential during real-time inventory and
squad management?

Source: [itemisation documentation: playing](Source/InventorySystem/README.md#playing).

## 13. Checkpoints and continuity

**Established direction:** The game will provide up to **10 player-created save
slots**, separate from autosaves. Three autosaves are retained and recycled. Their
player-configurable interval defaults to **10 minutes**, with an intended roughly
30-minute rewind window. After failure, the player can choose to return to an
autosave or a player-created save.

Neither manual saves nor autosaves are made after explosives are planted until the
squad is clear at the base entry. The existing autosaves remain available during
that interval. Three saves at ten-minute intervals do not guarantee an exact
30-minute-old restore point: its age depends on timing, pauses in saving, and how
many autosaves have been made. Other interval options, the selection interface,
autosave scheduling after a blocked interval, and save conditions across the three
modes remain to be designed. A dormant, test-only-armed countdown guards snapshot
creation, but the playable escape save lock is not yet implemented.

**Current baseline:** The player can checkpoint while inside a room and restore
later. The standalone base prototype also has ten keyboard-selected manual slots:
F6 cycles the selection, F7 immediately saves and F8 immediately restores. Each
slot is campaign-bound and uses its own alternating validated files; restoring it
writes a new active checkpoint. Three additional autosave slots rotate by oldest
verified generation, defaulting to ten minutes of active play. Page Up selects a
slot, Page Down restores it and Home cycles 5/10/15/30-minute intervals. The interval
persists separately from campaign saves across standalone sessions; damaged or
externally changed settings are reported and not overwritten. Unsafe snapshots are
reported and retried after 30 seconds. F11 opens a real-time browser with slot
metadata and two-click confirmation for manual saves and restores; quick-key actions
remain immediate. An existing compatible checkpoint can load at startup. Schema-8 campaign
snapshots retain the full recipe and mutable state, including squad, health,
exact inventory and equipment, instruction programs, physical charge and fuel,
shared gold, shop stock/buyback, chest contents, enemy rewards and world state.
A separate exact demolition-charge item is under development; snapshots containing one
use schema 9, which older builds cannot read. Charges are not yet available or usable
in normal gameplay. The hotbar and charging connections are not restored as persistent state.

Two alternating slots, checksum validation and read-back verification protect
the previous checkpoint. Unsupported or damaged saves and incompatible content
are reported instead of silently replaced. The documented migration path verifies
older schema projections before migration. Changes to content or generated-level
identity require an explicit compatibility decision.

**Open questions:** What interval options and conditions should autosaves support,
and when else can the player save manually? How are saves selected, and when does a
blocked autosave resume after the squad is clear? How should saves across space,
wilderness and bases behave? What happens after individual droids are disabled, and
how should recovery and any lost progress be explained to the player?

Sources: [generator documentation: validation and saves](Source/LevelGenerator/README.md#validation-and-saves),
[itemisation documentation](Source/InventorySystem/README.md#code-and-persistence-invariants).

## 14. Presentation, audio and production

**Established visual direction:** Base interiors have a technological,
cyberpunk feel. Planetary wilderness can contain varied wild enemies. Space can
include asteroids, while planetary approaches should provide attractive views.
Specific art styles, creature designs and whether asteroids affect gameplay
remain open; these ideas are not claims of implemented content.

**Current baseline:** Structural shells and a measured sci-fi floor support
playable generated bases; walls, ceilings, stairs, doors and lift shafts do not
yet have a complete art pass. The campaign uses a droid frame and anatomical
equipment presentation, but fit and animation require rendered human review.
Many pickup meshes and icons, enemies, shops, chests and chargers use prototype
presentation. The equipment museum is an opt-in inspection tool, not campaign
content or evidence that all art is finished.

An opt-in Blueprint campaign foundation supplies a sparse exact-definition
visual mapping and a pistol example. The default anatomical path also has
slot-based presentation. Neither path establishes complete model-specific item
art or finished body combat animations. Some older authoring and roadmap text
predates that Blueprint adapter and the implemented shops/enemy rewards.

**Established direction:** Use primarily premade assets from the available
selection, including existing droid skeletons and armour parts where suitable.
Individual armour meshes may be combined visually into the planned six equipment
parts. Colour, texture and size should distinguish frames and armour, with the
best armour receiving particularly impressive styling. Visual size does not by
itself establish collision or navigation changes, and important distinctions
should remain readable without relying on colour alone. Check asset licences,
rig/animation compatibility, fit and runtime integration rather than assuming an
available asset is ready to use.

**Audio direction:** Music and sound effects are available for the game; the
specific tracks and effects still need to be selected and integrated. Their
availability does not imply they have been selected or implemented. Check licences
and suitability as part of selection.

The [asset production roadmap](ASSET_PRODUCTION_ROADMAP.md) proposes a
representative playable slice followed by wider coverage and polish. It is an
**unapproved production proposal**, not proof of completed assets or a mandate
to change mechanics. Its 21-slot art-coverage assumptions describe the current
prototype and need revision when a six-part implementation is designed.

**Open questions:** How should the cyberpunk interior style and planetary scenery
be expressed through lighting, materials and environments? Which available music
and sound effects should be selected, and what audio identity, animation, feedback,
readability and accessibility standards should define the game? Which assets can
be reused with appropriate licences and which must be made?

Sources: [project progress](PROGRESS.md),
[itemisation documentation: Blueprint foundation](Source/InventorySystem/README.md#editable-campaign-blueprint-foundation),
[tileset authoring](Source/LevelGenerator/TILESET_AUTHORING.md),
[equipment authoring](Source/InventorySystem/EQUIPMENT_AUTHORING.md).

## 15. Technical boundaries and documented verification

**Current baseline:** Generated layout decisions are deterministic from their
full identity and independent from the item loot stream. Geometry generation
and validation are separate from gameplay integration. Generated structural
shells provide collision; catalog detail meshes are visual. The existing
generator and item catalog require deliberate version and save-compatibility
decisions when incompatible content changes.

**Established direction, not yet implemented:** Planets should participate in
seeded generation. Planet identity, seed derivation, versioning, persistence and
its relationship to existing base recipes require design. Preserve existing base
identities and saves unless a deliberate compatibility and migration decision is
made; adding a planet seed is not, by itself, a full reproducibility contract.

Project documentation records editor and standalone builds, Unreal automation,
packaged startup and separate-process checkpoint restoration. It also records
a generator acceptance sample of 91 missions / 1,001 bases. These are historical
documented results, not tests rerun for this GDD, proof of every future recipe,
or substitutes for rendered playtesting, visual acceptance, balancing or
performance profiling.

Multiplayer remains paused and normal campaign multiplayer is guarded off.
Static layout determinism alone does not establish multiplayer readiness.

Sources: [project progress](PROGRESS.md),
[generator documentation](Source/LevelGenerator/README.md),
[itemisation documentation](Source/InventorySystem/README.md).

## 16. Design discussion and decision log

### Discussion order

1. Develop the three-mode vision and gameplay loop: player fantasy, emotional
   tone, what makes each mode rewarding and how the modes connect.
2. Develop character progression and level/mission progression with the player
   experience in mind; their relative discussion order can be chosen together.
3. Continue through combat, enemies, economy, setting, presentation,
   accessibility and production priorities.
4. Record decisions as they are explicitly agreed. Keep alternatives and
   unanswered questions separate from commitments.

### Decisions recorded for this draft

- **Document format:** one living repository GDD.
- **Working method:** collate existing facts, retain open questions and discuss
  undefined progression details together before proposing mechanics.
- **Reset direction:** the user says there are no saves to preserve and is open to a
  major reset. Plan for a fresh start; this does not itself delete data or change
  current compatibility safeguards.
- **First design discussion:** core vision and gameplay loop.
- **Three gameplay modes:** space combat and exploration to find planets with
  bases; wilderness searches to find bases on planets; and raids of found bases.
  Space combat is a 3D shooter inspired by Wing Commander, Elite and No Man's Sky.
  Wilderness grows with progression, including denser trees and jungles generated
  using specified resources; distant radar dishes and aerial towers act as landmarks.
  Planets cannot be revisited after departure. Detailed mechanics and transitions
  remain open; these modes are future design.
- **Opening and carrier:** the protagonist finds a droid control case and activates
  the droids aboard a small troop carrier, not a fighter. It starts with lasers,
  missiles and a shield, all upgradable. Its huge-capacity vault stores equipment and
  droid spares between missions; exact capacity remains open.
- **Campaign objective:** Trill escapes in the first mission group; later groups
  each lead to rescuing one imprisoned friend. Every group, including Trill's,
  follows the same structure: missions 1-9 find the shield base using security-base
  coordinates, mission 10 destroys the shield and reveals the prison location, and
  mission 11 raids the prison. Each story mission references a base in the existing
  eleven-base group; later missions can include interlinked
  bases. Linked-base implementation remains open. Later missions grow harder and more
  expansive.
- **Names:** Trill is the protagonist. Seeded science-fiction name generation is
  under consideration for other names; its scope and seed identity remain open.
- **Player experience:** discovery and wonder lead the journey, punctuated by dread
  and major boss fights. Better equipment builds a power fantasy, while the player
  should never feel hopeless and should always perceive a way forward.
- **World and story:** a government imprisoned thousands for thought crimes in
  suspended animation; Trill's friends belonged to a free-thought movement arrested
  and incarcerated by the last galactic authority. The galactic empire fell, leaving
  autonomous abandoned bases filled with mutants and machines. The themes are rebirth,
  discovered loss and redemption. During the first missions, players learn this history through base
  computers hacked with technology and passwords dropped by mutated enemies. Codes
  are guaranteed from creatures in the area or, in some cases, a chest when all
  relevant creatures are defeated and chests opened. Hacking, story delivery and
  guaranteed-code rules remain unimplemented design.
- **Power progression:** broadly linear growth with noticeable jumps at equipment
  milestones, including new weapon, armour and power-plant levels. Droids earn
  experience from damage and kills, spending it on skills to use equipment; experience
  and skills live on the control chip. On levelling up, the player chooses a skill to
  level; a skill reaching level 5 can unlock a more complex skill in its tree. Skill
  thresholds unlock further trees, including unarmed, daggers, swords, pistols,
  rifles, lasers, energy weapons and heavy weapons. Weapon types unlock within trees;
  an energy sword requires both sword and energy-weapon skills at specified levels.
  Exact attribution, thresholds, requirements and balance remain to be designed.
- **Economy:** prices should not rise with gameplay progression; more advanced items
  cost more instead. Balance prices and limits against available cash and changing
  item sale values. Exact values and limits remain open.
- **Probes and scout drones:** probes are launched in space to find bases; the
  player starts with one leading to the first base and can find more in base loot.
  Each probe designates a base type and whether it is compulsory or optional.
  Security bases hold shield coordinates; shield bases control the prison field and
  hold its location; prisons are fortified rescues with bonus probes. Museum and
  storage bases supply equipment for restocking and repairs; vaults hold the best
  equipment under heavy guard. Storage and vault bases are optional and found using
  extra probes. Museum classification and optional-base balance remain open. A droid
  controls a separate scout drone to explore dangerous areas without putting itself
  at risk; a base can
  contain more than one drone. After probe arrival, navigation uses a stellar map,
  with 3D warp effects and a planetary landing section.
- **Raid conclusion:** explosives destroy the base to prevent hostile reoccupation.
  They can only be activated in the generator-room zone and are automatically placed
  on the floor; the player sets a timer between 30 seconds and two minutes. Once set,
  it cannot be changed or cancelled. Explosives can be bought from a base shop or
  found in a cupboard or chest. The squad must reach the base entry's safe boundary,
  then carry its gear back to the ship along the route in. Timer increments remain
  open. Being caught in the explosion means death and a required reload. Separated
  droids are destroyed along
  with their experience- and skill-bearing control chips and must be rebuilt; the
  player may reload instead.
  Gear outside the base is recoverable. Separation criteria and recovery details
  remain open. From orbit, a probe can start the next expedition.
- **Failure recovery:** provide up to 10 player-created save slots, separate from
  three recycled autosaves. The autosave interval defaults to 10 minutes and is
  configurable, aiming for roughly a 30-minute rewind without guaranteeing an exact
  restore age. Manual and automatic saves are blocked after planting explosives until
  the squad is clear at the base entry. Interval options and other conditions remain
  open.
- **Seeded planets:** planets are to participate in the generation system; their
  seed relationships, generation rules and compatibility remain to be designed.
- **Starter equipment and base detection:** droids start with basic equipment,
  without a Wayfinder. This base-detection plugin can be bought in base shops or
  found as loot and pings base direction on the compass. Its varying ability levels
  and detailed mechanics remain open; the name is specific to this plugin.
- **Plugin direction:** plugins are a technological counterpart to a magic system,
  with discussed abilities spanning scanning, defence, damage, resistances, ceiling
  walking and remote scouting. All consume power, including passive effects; modules
  can be switched individually in the summary window, and the HUD provides a power
  button. Exact costs and HUD control details remain open; passive drain is not part
  of the current prototype.
- **Droid power:** all modules draw from a rechargeable droid battery. A frame-fitted
  power cell acts as a small generator and comes in various sizes. Different cells use
  liquid fuel, fuel pellets or deuterium; the final cell is intended to have infinite
  fuel, with zero-point energy under consideration. A droid powers down at zero
  battery power; a powered droid can recharge it, or a fitted power cell allows
  self-recharge. Exact cell and recovery mechanics remain open. This differs from
  the prototype's reduced movement at zero power and existing fuel model.
- **Ground combat direction:** a third-person squad shooter with cover-based
  shooting, expanding beyond block-based grid movement. Droids can follow
  player-created command sets or be controlled by multiplayer participants. Cover
  mechanics and control handoff remain open; multiplayer work is paused and is not
  supported campaign gameplay today.
- **Instruction progression:** begin with basic instructions such as follow the
  leader and target the nearest enemy; later options include percentage rules,
  healing, energy conservation, using cover and protecting other droids. Five
  instruction slots per processor level is proposed, separate from CPU module
  bandwidth and physical frame slots. Unlocks, level mapping, program migration and
  detailed behaviour remain open; the prototype retains its current row capacities
  and supports health and energy percentage thresholds, not the full progression.
- **Interface direction:** original computer-style panels open, close and dock; four
  individual droid panels at the top show health, battery, current weapon and the
  current program step or action, and provide selection and access to status and
  equipment. The live readout helps players spot repeated behaviour; automatic loop
  detection and detailed layout are not specified.
- **Droid equipment direction:** simplify armour to torso, head, left arm, left leg,
  right arm and right leg; existing meshes can form parts of each whole. Skeleton
  upgrades replace the whole frame and can only be performed on the ship. Initial
  light, medium and heavy frames have distinct niches, speeds, weapon weight limits
  and armour weight limits. Strength increases and agility decreases from light to
  heavy. Light frames wear light armour; medium frames wear light or medium; heavy
  frames wear light, medium or heavy. Frame and armour stats determine speed, strength,
  agility and individual limb damage capacity; impacts on collision meshes are intended
  to track limb damage. An arm at its limit cannot use its weapon; a leg at its limit
  slows movement. Repair kits or nanites repair parts. Type 1 frames are envisaged
  with one or two module slots and legendary variants with up to eight; starting CPU
  capacity is proposed at 10, with high-end CPUs having 100 or more capacity slots.
  Higher-level modules require more CPU bandwidth, which the player manages;
  unsupported modules are disabled. Exact scaling and disabling rules remain open.
  The CPU can be upgraded on the ship by copying the droid to a replacement.
  Exact capacities, module costs, transfer details, damage calculations, impact
  mapping and further damage and repair rules remain open. Fitted
  armour counts against skeletal equipped weight, separate from backpack carry
  weight. Upgradeable backpacks may use anti-gravity
  technology to increase carry capacity. Exact limits, other equipment weight rules
  and migration from the current prototype remain open.
- **Art approach:** primarily use suitable premade assets, including available droid
  skeletons and armour parts, subject to licence and integration checks. Distinguish
  frames and armour through colour, texture and size, with the best armour especially
  impressive. Interiors have a technological cyberpunk feel; planets can have varied
  wild enemies, space can feature asteroids, and planetary approaches should be
  attractive.
- **Audio assets:** music and sound effects are available; specific selections and
  integration remain to be done.
- **Project title:** "Captive 2027" is under consideration, not a final title or
  an instruction to rename the existing project.
- **Ship upgrades:** the carrier's starting lasers, missiles and shield are intended
  to be upgradable. Specific upgrades and other ship progression remain a stub, not
  an implemented system or a specified progression design.
- **Existing approved direction:** four-droid third-person squad and physical
  instruction chips; standalone campaign first, with multiplayer paused.

No additional narrative, progression, balance, production or release decisions
are implied by these recorded directions.

## 17. Source index

| Document | Primary role |
| --- | --- |
| [Project progress](PROGRESS.md) | Direction, milestones, historical verification, limitations and proposed work |
| [Generator documentation](Source/LevelGenerator/README.md) | Campaign route, generation, controls, validation and saves |
| [Itemisation documentation](Source/InventorySystem/README.md) | Squad, items, combat, power, economy, controls and persistence |
| [Tileset authoring](Source/LevelGenerator/TILESET_AUTHORING.md) | Environment kit measurements, integration and acceptance |
| [Equipment authoring](Source/InventorySystem/EQUIPMENT_AUTHORING.md) | Item definitions, mounts, visual integration and acceptance |
| [Asset production roadmap](ASSET_PRODUCTION_ROADMAP.md) | Proposed art inventory, sequence and acceptance |
| [Repository contributor instructions](.github/copilot-instructions.md) | Technical boundaries and project conventions |
