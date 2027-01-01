# Asset Production Roadmap: First Playable Art Pass

## Purpose and scope

This is a proposed production checklist for moving the generated campaign from
prototype presentation to a coherent first iteration of its environments, items
and droid armour. It is not a claim that assets, integrations or acceptance are
already complete, nor approval to change gameplay or saved content. Use original
sci-fi designs and only assets the project is licensed to use; take inspiration
from the atmosphere of Captive without copying its artwork or maps.

The first iteration means **one complete visual theme for a playable standalone
base**, not a unique bespoke model for every possible item, room or future biome.
It must cover every currently visible gameplay role, including later content and
all four droids, using deliberately assigned shared family art where necessary.
An explicit list of any remaining placeholders and shared representations is part of
acceptance. Multiplayer, new combat mechanics, additional enemy behaviour and
new generator topology are outside this art pass.

Technical contracts and detailed authoring instructions remain in the
[tileset guide](Source/LevelGenerator/TILESET_AUTHORING.md),
[equipment and rigging guide](Source/InventorySystem/EQUIPMENT_AUTHORING.md),
[generator README](Source/LevelGenerator/README.md) and
[itemisation README](Source/InventorySystem/README.md). Check current code and
asset licences before relying on an existing pack.

## Prototype baseline

- A playable generated campaign exists with rooms, corridors, stairs, lifts,
  puzzle mechanisms, charging points, enemies, loot, a shop and storage chests.
  Structural collision shells and the measured sci-fi floor are implemented;
  walls, ceilings, stairs, doors and lift shafts still need a complete art pass.
- The campaign uses the existing BR_Frame01 droid and animation, with authored
  MK1 anatomical parts. Their fit needs rendered review; in particular the neck
  currently uses a medium-pack mesh, not an accepted neck piece.
- The native version-4 item catalog has 330 definitions: 33 weapons, 273 armour
  definitions across 21 anatomical slots, four internal devices, four backpacks
  and sixteen power items. Most rolled pickup meshes/icons are a cube/white square;
  distinct model-specific equipped armour and rolled weapon art are not wired.
- The equipment museum exposes each base definition on a labelled pedestal using
  its pickup mesh. It is a useful inspection surface, not proof that an item is
  wired into campaign gameplay or that equipped art fits.
- Enemy types, shop, chests and chargers have functional prototype visuals.
  Existing content includes modular environments, frame/armour parts, chips and
  weapon assets, but their presence does not establish suitability, licensing,
  correct scale, integration or production quality.

## Suggested priorities and definition of done

**P0 - complete playable slice:** one representative base route with all
structural roles and progression interactions recognizable; one droid with a
complete fitted armour set and a representative melee and ranged weapon; pickup,
icon and equipment paths demonstrated end to end. This is the vertical slice,
not the finished first iteration.

**P1 - first-iteration coverage:** extend the accepted kit to all generated
room/connection orientations, interactions, four enemy size roles, four droids,
equipment slots and item families. Every current definition has an intentional
visual assignment, including documented shared meshes and icons; no unreviewed
cube/white-square placeholder remains in the intended campaign surface. Shared
family art is acceptable if visibly appropriate and the mapping is explicit.

**P2 - later polish:** additional visual themes, alternate armour profiles,
unique silhouettes for more individual definitions, damage states, richer
animations, audio and effects. These are desirable but not prerequisites for a
coherent first kit, unless playtesting shows a specific accessibility or gameplay
readability need.

A usable asset is not done when it merely exists in the Content Browser. It
needs a documented source/licence, measured import, correct runtime assignment,
functional checks, cooking, and rendered review. A shared visual does not imply
shared stats, perks, rarity, item identity or physical assembly mechanics.

## 1. Audit and make an asset register

Before producing new art, inspect the existing Content Browser packs and the live
campaign. For each candidate record its asset path and source/licence, owner,
role, current status (**existing / needs review / create / needs integration /
accepted**), measured bounds and pivot, orientation, materials, collision, LODs,
mount/socket, dependencies, and review result. Record proposed replacement paths
and explicit shared-art assignments; do not rename or reimport existing serialized
assets casually. Record screenshots and a representative seed/recipe for visual
issues. Treat any proposed counts below as minimum coverage targets, not claims
that a suitable model has already been found.

Review existing floor modules, droid frame, MK1 and light armour, chip models,
weapon packs, available icons and modular sci-fi sets first. Reuse only after
checking appearance, licence, measurement, animation fit and actual runtime wiring.
Use the equipment museum to inventory all 330 definition IDs and their current
pickup/icon presentation; separately check equipped visuals in the campaign.

## 2. Environment kit checklist

Follow the exact dimensions, pivot, socket and collision rules in the tileset
guide. The key current measurements are centimetres, Z up, a 400-wide clear
corridor/door opening, 260 clear door height, 300 room height and a 320 elevation
increment. Wall/ceiling thickness, occupied volumes and camera clearance matter;
measure imported assets instead of assuming they fit.

| Priority | Asset or family | Minimum first-iteration coverage / integration |
| --- | --- | --- |
| P0 | Floor, edges and thresholds | Reuse or replace the measured floor only after audit; cover rooms and corridors without visible seams or z-fighting. Preserve the structural collision surface. |
| P0 | Walls, corners, caps and ceiling | Straight segments, inside/outside corners, ends, ceiling panels and trims; compatible with room footprints and all quarter turns. Do not cover possible connection openings. |
| P0 | Door frame, door and gate presentation | Clear openings and distinguish normal passages from access-controlled progression. Visuals must follow the actual gate state; static detail cannot stand in for a working door. |
| P0 | Stairs and landing | Stair-facing visuals, landing and side trim fitted to actual rise/run and collision; verify both directions, junctions and third-person camera. |
| P0 | Lift and shaft | Platform, shaft, landing frame and separate call/travel controls, aligned to the real platform and landings. Never obscure controls or safe boarding. |
| P0 | Progression fittings | Distinct readable keycard pickup/access point, security switch, power source/relay/security/lift route, objective and exit. Match existing interaction state and preserve clear prompts and routes. |
| P1 | Room and corridor variations | A small set of nonblocking trims, columns, vents, pipes, lighting and signage; ensure all potential door faces and generated fitting positions remain clear. |
| P1 | Charging | Distinct dedicated console and low wall socket, with recognizable connection and charge states; leave the mounting plane, use range and approach clear. |
| P1 | Shop and storage | Entrance shop terminal and chest with legible silhouettes and interaction area. Chest prototype is 90 x 90 x 80 cm; validate actual collision, clearance and access before replacing it. |
| P1 | Visual language | Shared materials, readable lighting, colour and signage for interactables and progression states; do not rely on colour alone. Review dark areas and contrast in a rendered game. |

**Important integration boundary:** catalog detail meshes are visual-only and
have no collision. The generated shell provides collision; stairs, lifts, doors
and gameplay actors have their own construction and state. A mesh import or a
catalog row does not automatically replace them. Connection-aware wall/door art,
art that follows moving mechanisms, or new obstacle collision requires deliberate
runtime integration and tests. Do not add a second decorative object that looks
like an operable device but has no corresponding interaction.

## 3. Items, equipment and droid assets

Produce a mapping from every existing definition ID to its **world pickup mesh,
inventory icon and, where applicable, equipped presentation**. These are separate
assets/assignments even when a mesh is reused. Define intentional fallback family
art and report unmapped items explicitly; do not silently substitute one definition
for another or reroll an item. Iconography should convey the item type and readable
rarity without colour being its only distinguishing cue.

| Priority | Family | First-iteration art and checks |
| --- | --- | --- |
| P0 | Melee and ranged vertical slice | One recognizable hand-held melee model and one ranged model, pickup and icons; verify grip, muzzle/attack origin and the actual weapon behaviour. |
| P1 | Remaining weapon families | Representative silhouettes and icons for the existing melee, handgun, rifle/automatic, laser, cannon and spray roles; explicitly map all 33 bases. Additional models can share art by family until individually authored. No implied new projectile or elemental effects. |
| P0 | Complete droid armour baseline | Head, neck, torso, belly, pelvis and left/right shoulder, upper arm, lower arm, hand, upper leg, lower leg, foot and toes: 21 anatomical slots. Fit a complete set to the existing frame and replace or explicitly resolve the suspect neck mapping. |
| P1 | Armour definitions | Give all 273 definitions appropriate slot-compatible pickup/icon and equipped mappings. Start with one coherent complete set and documented sharing; distinguish Scout, Security and Industrial profiles when approved rather than claiming 13 separate physical sets already exist. |
| P1 | Processors and internal devices | Pickup meshes/icons for the four existing internal device definitions, with a recognizable instruction chip. Preserve physical chip instance/program identity; internal gear need not acquire external visible geometry. |
| P1 | Backpacks | Four upgrade definitions with pickup/icon family coverage. An external back-mounted representation is a separate adapter and must not be claimed merely because a backpack is equipped. |
| P1 | Power and supplies | Distinguishable battery, generator/power plant, portable battery and fuel-cell pickup/icon families covering the sixteen existing definitions; make charger/socket compatibility visually understandable. External mounts and new fuel mechanics are not implied. |
| P1 | World/UI presentation | Consistent pickup scale and orientation, readable item/rarity icons, tooltips and inventory/container/shop presentation; verify on light and dark backgrounds and at real UI size. |

The existing frame and legacy armour assets are a starting point, not a finished
fit guarantee. Most armour parts are rigid static meshes on individual bones or
sockets; check left/right variants and joint clearance in idle, movement, turning
and attacks on all four droids. Equipment components do not supply limb hitboxes.
The current campaign armour lookup selects a matching anatomical-slot table row,
not a unique model for each rolled definition; rolled weapon presentation is also
prototype. Exact-definition-to-art mapping, weapon attachment/muzzle setup, and
optional backpack/internal mounts require explicit adapters before those assets can
appear correctly. Do not replace anatomical meshes with pickup cubes or let visual
changes alter rolled identity, ammunition, charge, fuel or chip programs.

## 4. Enemies and supporting presentation

For a complete playable base, produce or audit four clearly distinct enemy roles:
small mobile melee, human-sized ranged sentinel, large stationary guard and
stationary boss. Match the current capsule/clearance and combat behaviour rather
than inventing movement or phases. Check animation, attack direction, hit/death
feedback and the existing heavy/boss attack warning against the model; the warning
must remain readable. Enemy art is P1 after the slice, though placeholder silhouettes
may be used in the P0 slice with an explicit note.

Review squad HUD, interaction prompts, item rarity, power/charge state, shop and
chest readability alongside the art. Minimal state indicators and sound/visual
feedback required to understand an existing mechanic belong in the acceptance
pass; larger audio, animation and effects production is follow-up work. Do not
represent a visual effect as a new gameplay status or capability.

## 5. Production sequence

1. **Audit and art direction.** Catalogue existing assets and licences; pick one
   original theme, reference palette, materials and readable interaction language.
   Capture the current campaign and record exact gaps and candidate reuse.
2. **Measured vertical slice.** Build a small test assembly with floor, wall,
   ceiling, doorway, stairs/lift interface and one of each selected fitting. Fit
   one complete droid set and representative melee/ranged item. Review all four
   rotations, camera, scale and seams before multiplying variants.
3. **Runtime integration.** Wire catalog-compatible details and explicitly develop
   the missing stateful/environment and equipment presentation adapters. Preserve
   generator ownership, collision, interactions, exact inventory instances and
   legacy equipment. Provide diagnostics for absent or incompatible assets.
4. **Coverage expansion.** Complete all environment and gameplay roles above,
   four enemy roles, four-droid fitting and the definition-to-family mapping for
   every item. Inspect items in the museum and in actual world, inventory, chest,
   shop and equipped contexts. Record shared art and any intentional exceptions.
5. **Compatibility and release review.** Make an explicit catalog/version/save
   decision for changed assets and mappings; run the checks below and review a
   freshly cooked standalone build. Triage remaining art issues, then accept the
   kit only when the agreed P1 coverage and playability gates pass.

## 6. Integration and compatibility gates

- Level identity includes generator version, catalog fingerprint, settings and
  accepted retry index, not just seed. Changing catalog mesh paths/transforms or
  content in place needs an explicit version and save-compatibility decision.
  Mesh content changes at an unchanged path are not automatically fingerprinted.
- Item catalog paths participate in its fingerprint, and catalog edits affect the
  independent loot stream and save validation. Decide how existing checkpoints
  remain supported or are explicitly rejected; never silently reroll existing
  items, discard saves, or change level layout just to change item art.
- The authored item table and the native rolled-item catalog are different
  surfaces. Adding a table row or a mesh to the museum does not wire native loot,
  shops, pickup art or model-specific equipment. Audit and test each consumer.
- Keep details inside validated spatial envelopes, keep logical sockets/openings
  clear and retain collision, navigation, gates, lift boarding and use traces.
  Preserve existing maps and game modes and the LevelGenerator-to-InventorySystem
  dependency boundary.
- Explicitly cook required meshes, materials, textures, icons and catalogs. Check
  editor and cooked catalog identities where relevant. Review in-place art edits
  even where asset paths and hashes appear unchanged.

## 7. Acceptance checklist

- [ ] Register every P0/P1 role and all 330 current definition mappings; flag
	  reused visuals, missing items, licences and intentional exceptions.
- [ ] Inspect measured pivots/bounds/materials, all four rotations, seams,
	  potential connection openings, occupied envelopes and collision overlay.
- [ ] In a rendered game, traverse representative rooms, corridors, stairs and
	  lifts; test camera, AI navigation, all progression controls, both chargers,
	  shop and chest, including their state/readability and usable approaches.
- [ ] Fit all anatomical slots in motion on all four droids; test actual melee
	  and ranged attachment, equip/swap/unequip, droid switching and legacy paths.
- [ ] Inspect every definition in the museum plus representative world pickups,
	  inventory, chest and shop items; verify icon, correct family/slot, rarity
	  readability and exact state through transfer, drop and restore.
- [ ] Run the relevant editor/standalone builds and Adventure automation suites;
	  validate authored catalogs with the 91-mission / 1,001-base commandlet
	  sample and asset audit from the tileset guide. This sample is not a proof for
	  every seed, custom catalog or visual asset.
- [ ] Fresh-cook the explicit campaign map and assets, exercise startup and
	  separate-process checkpoint restore with a unique test slot, and clean only
	  those exact test-owned saves. Test supported old saves for the chosen policy.
- [ ] Perform human rendered playtesting, physical UI interaction and representative
	  CPU/GPU/memory profiling. Record platform, test recipe, observations and
	  unresolved limitations; headless tests and startup smoke are not visual or
	  performance acceptance.

## Asset handoff record

For each accepted asset or reusable family, provide: stable asset path; creator
and licence/source; purpose and definition/slot IDs using it; source file location;
measured dimensions, pivot and orientation; material/texture dependencies; LOD
and collision policy; attachment/socket and offsets if relevant; cook references;
reviewed animation/interaction states; compatibility/version decision; and
screenshots or reproducible recipe and test results. Store production source files
according to the team's agreed asset pipeline; this document does not prescribe a
new repository storage system.
