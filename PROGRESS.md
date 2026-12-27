# AdventureGame - Project Progress

Last updated: 2026-12-26

## Purpose

Use this document as the project baseline and handover record. It separates
implemented and verified work from proposed future work. Update it when a
milestone is completed, a decision changes, or a limitation is discovered.

This baseline covers the generated campaign and its itemisation integration.
The existing droid inventory, containers and tooltips have focused exact-item
integration, not a project-wide audit. Other existing systems are not implicitly
release-ready.

## Project direction

Build a Captive-inspired sci-fi adventure with newly generated modular 3D bases,
exploration, combat, loot, objectives, and progression puzzles.

- Standalone gameplay first; approved multiplayer integration remains in progress.
- Eleven bases per mission, with continuing missions.
- Captive-style numbering: `Seed = ((Mission - 1) * 11) + Base`.
- Generate original layouts, not reproductions of Captive maps.
- Reconstruct the same static layout from the same complete recipe.
- Preserve inventory and health through checkpoints and base transitions.
- Keep existing startup maps and game modes unchanged; the campaign is opt-in.

A seed alone is not a compatibility guarantee. Layout identity also includes the
generator version, catalog fingerprint, generation settings, and accepted retry
index. Runtime physics, AI, and player actions are not deterministic multiplayer
state.

## Current milestone

**Playable standalone campaign and itemisation baseline implemented and verified.**

Four-droid third-person squad, physical priority-rule chips and native editor
now pass standalone acceptance. Listen-server co-op and guest profiles remain
approved work in progress, not verified multiplayer support.

This is a functional foundation, not a finished game or a complete art pass.

## Completed work

| Area | Implemented baseline |
| --- | --- |
| Deterministic generation | Versioned integer RNG, separate topology/encounter/loot streams, stable ordering, canonical layout hashes, checked numbering |
| Modular catalog | Data-driven room definitions, authored sockets, compatibility checks, quarter-turn rotations, calibrated sci-fi floor assemblies |
| 3D layout | Connected backbone, branches, optional loops, multiple elevations, stairs, lifts, conservative occupied-volume checks |
| Progression | Keycards, security switches, three-stage power routing, objectives, exits, state-space solvability validation |
| Approval | Bounded attempts, recorded accepted recipes, atomic approval of all eleven bases in a mission |
| Runtime construction | Instanced structural geometry and floor details, collision, transactional replacement, generated actor cleanup |
| Navigation | Dedicated generated navigation system, dynamic navigation data, bounds, lift smart links and queued passengers |
| Gameplay | Third-person squad droid, interaction feedback, usable doors/lifts/controls, pickups, basic enemies and damage |
| Campaign | Base advancement, base-eleven mission rollover, on-demand next-mission approval, inventory/health continuity |
| Persistence | Versioned two-slot saves, recipe/hash checks, safe room checkpoints, mutable entity restoration, read-back verification |
| Editor/tools | Preview and clear actions, opt-in campaign entry map, validation commandlet, generator documentation |
| Item catalog | 237 native definitions: 23 named weapons, 210 slot-specific armour pieces and four internal devices |
| Item generation | Recipe/placement/catalog-derived rolls; independent family, tier, mark and rarity; compatible perks and legendary signatures |
| Equipment/combat | Shared stats, requirements and mitigation; melee, hitscan, automatic, laser, radial cannon and spray mechanics; ammunition, reload and energy |
| Inventory integration | Exact-instance transfers, nonstackable rolls, transactional pickup/equip/drop, live tooltips and preserved anatomical meshes |
| Item persistence | Schema-2 exact gear/resources/cooldowns/drop state; explicit schema-1 migration preserving all 64 bag slots |
| Droid squad | Four independent persistent droids, third-person possession, chip-driven AI, squad commands and friendly-fire protection |
| Instruction chips | Physical programs, mark-limited ordered rows, validated atomic editing and native real-time editor |
| Squad persistence | Schema-3 squad checkpoints, exact resources/programs and verified original schema-1/schema-2 migration |

Save/load restores puzzle states, consumed pickups, enemy state, and mechanisms
without duplicating collected rewards. Incompatible saves, generation failures,
and navigation errors are reported rather than silently replaced.

## Verified acceptance baseline

The following checks passed for this milestone:

- Editor and standalone Development builds.
- Six Unreal automation tests under `Adventure.LevelGenerator`:
  - `CampaignSave`
  - `Determinism`
  - `InvalidLayouts`
  - `Numbering`
  - `RuntimeGameplay`
  - `RuntimeGeometry`
- Regeneration and validation of **1,001 approved bases across 91 missions**.
- Bound use-action traces and keycard collection.
- Actual character stair traversal, lift boarding/riding/exit, and two queued
  lift passengers.
- All eleven base transitions, including mission rollover and inventory/health
  continuity.
- Checkpoint restoration after changing player inventory and health.
- Cook, stage, and package of the generated entry map.
- Headless packaged startup with a verified checkpoint, followed by a separate
  launch restoring that checkpoint.

Itemisation acceptance also passed:

- Editor and standalone Development builds and fresh cook/stage/package.
- All **ten** `Adventure` automation tests: the six generator tests above plus
  `Adventure.Itemisation.Rolls`, `Inventory`, `Combat` and `Persistence`.
- Every native definition and rarity, deterministic instance identity, compatible
  perk budgets, catalog ordering, and complete recipe identity.
- Exact transfers, full-inventory rejection, equipped-prefix ammunition,
  nonstacking, actual inventory drop API and live tooltip projections.
- Measured family damage/range/cadence, requirements, armour mitigation, resource
  use/reload, energy recharge and stat recomputation.
- Exact equipped weapon, last bag slot, ammunition, internal stats and collected
  dynamic drop carried through all eleven transitions.
- Active and consumed dynamic-drop actors restored with exact identity/resources,
  level ownership and no duplicate collection reward.
- Genuine original packaged schema-1 checkpoint restored in both editor and
  current packaged game; schema-2 packaged startup/restore and cooked-to-editor
  checkpoint validation.
- Rendered packaged startup reached a verified checkpoint and ready state.

Standalone squad acceptance also passed:

- Editor and standalone Development builds; a fresh cook/stage/package of the
  earlier standalone squad snapshot. Later co-op groundwork needs a fresh cook.
- All **25** `Adventure` tests on the latest editor build, including physical-chip
  editing, switching, AI, squad persistence, legacy migration, world identity,
  eleven-base continuity and guest-transfer/profile transaction and recovery tests.
- Genuine original packaged schema-1 and schema-2 saves migrated into verified
  squad checkpoints in both editor and the freshly cooked game.
- Rendered editor and packaged smoke switched all four droids, verified six
  visible native mesh components each, then opened the native chip editor.
- Separate packaged launch restored the schema-3 squad checkpoint.

A Development-only experimental listen-server smoke used a separate host and two
clients, exercised recipe handshake, droid claims, guest import, reconnect and
return, and retained a full 64-processor / 1,024-rule guest payload. Further
experimental three-process checks exercised transition, late join, contested claims,
inventory, pickup and combat. An observed invalid movement-base reference was
fixed; subsequent tests moved both clients and applied corrections against the
shared structure without that error. Guest cancellation uses durable campaign
binding and checkpointed tombstones; a host/client restart replay preserved the
complete profile fingerprint. Ambiguous legacy locks remain locked. Two remote
clients placed on a lift rode it with 10% packet loss and 80 ms lag configured;
boarding and controls were not exercised, and packet drops were not counted.
An isolated fresh Development cook and package exercised F10 export, host/join,
approval, return and host-loss recovery across two local packaged processes. The
returned droid, weapon and chip retained exact identities. A packaged F10 screenshot
was captured but could not be visually inspected. A separate process-restart check
reconciled an interrupted export through F10 using its durable source tombstone.
F10 now offers checkpointed guest departure, explicit locked departure and host end.
Host end requires all transfers resolved and every guest disconnected; it pauses and
verifies a final checkpoint before returning to the saved source campaign. Separate
local Development editor and fresh packaged two-process smokes covered returned and
locked profiles, blocked host end, checkpoint conflict and source restoration.
Normal multiplayer remains guarded off: there is no separate-machine or real-player
acceptance, and packaged reconnect, late join, transitions, sustained combat and
broader failure/recovery cases still need coverage. Session discovery and authenticated
identity are not implemented. The private trusted-LAN prototype cannot protect against
copied/rolled-back saves or an untrusted peer/host. Uncommitted export copies are
retired, never unlocked.

The rendered smoke verifies successful rendering startup and structural/UI
readiness, not pixel appearance or extended playtesting.

These checks do not constitute exhaustive gameplay, visual, performance, or
multiplayer testing. Unreal automation results must be inspected: process exit
code alone is not sufficient evidence that every test passed.

## How to try the baseline

1. Open `TestProject.uproject` in Unreal Engine.
2. Open **Generated / CampaignEntry** in the Content Browser.
3. Play standalone.
4. Find the keycard, activate the security switch, route power, complete the
   objective, and use the exit.

Controls: WASD to move, mouse to look, E to use, left click to attack (hold for
automatic/spray), R to reload, and V to scan. F1-F4 switch droids; H toggles AI
hold/follow; G rallies AI squadmates; P opens the real-time chip editor. I opens
the inventory; Up/Down selects a slot, Enter equips/unequips, C consumes supplies
and X drops. F5 checkpoints and F9 restores. Landing lift terminals call the
platform; the platform terminal starts travel.

Existing campaign checkpoints load at startup. Use the map URL option
`?CampaignSlot=MyCampaign` for a separate campaign.

See [generator documentation](Source/LevelGenerator/README.md) for catalog
rules, validation commands, saves, and setup requirements. See
[itemisation documentation](Source/InventorySystem/README.md) for weapon/armour
names, rarity, devices, gameplay behavior and exact-instance compatibility rules.

## Current limitations and deferred scope

- Multiplayer gameplay is not yet complete and is explicitly rejected by the
  campaign mode. Static recipe determinism is only its foundation.
- Walls, ceilings, stairs, doors, and shafts use generated structural shells.
  Native sci-fi floor assemblies are integrated; the remaining modular art pass
  and measured imported-stair adapters are future work.
- The campaign player, HUD, enemies, and combat are baseline implementations,
  not the final droid, squad, UI, or combat design.
- The validated 91-mission range is a finite acceptance sample, not a promise
  that every future mission or custom catalog is already approved.
- Save schema/content compatibility is checked; unsupported versions are
  rejected. Future migrations require an explicit compatibility policy.
- Item pickups currently use prototype cube/white-icon art. Imported weapon pack
  assets, attachments, production icons and anatomical equipment visuals are not
  integrated. Rolled armour changes stats without replacing droid body meshes.
- Cannon/spray are baseline trace/radial/cone implementations, not physical
  projectiles or acid/fire status effects. Shops, manufacturers, crafting, repair,
  rerolls, sets, per-limb destruction and advanced internal devices are deferred.
- The campaign uses the native default item catalog; a configurable authored
  replacement needs explicit persistence/compatibility integration.
- A rendered startup smoke check does not replace extended visual playtesting,
  broad stress testing, balancing or performance profiling.

## Proposed next milestones

These are future priorities, not completed work. Multiplayer implementation has
already been approved but is not yet accepted.

1. **Playable review and priorities**
   - Play representative bases with rendering enabled.
   - Review navigation, readability, interaction placement, combat, and pacing.
   - Record reproducible problems and agree the next feature scope.
2. **Modular art and presentation**
   - Audit and adapt additional wall, ceiling, doorway, and stair resources.
   - Preserve collision clearances, sockets, and deterministic layout identity.
   - Improve lighting, objective feedback, and environment readability.
3. **Gameplay integration and balancing**
   - Playtest the integrated item ladder, stats, rarity, internal devices and
     existing droid/UI routes; improve production equipment presentation.
   - Extend enemy/combat behavior, rewards, and puzzle variety deliberately.
4. **Reliability and performance**
   - Stress repeated generation, transitions, saves, and lift traffic.
   - Profile representative rendered levels before choosing optimizations.
   - Expand regression tests around confirmed issues and new behavior.
5. **Multiplayer design and implementation**
   - Define server authority and full-recipe/hash exchange.
   - Address replicated mutable state, late joining, ownership, and persistence.
   - Verify reconstruction on separate machines and handle mismatches explicitly.

## Maintenance rules

- Keep completed work, verified evidence, limitations, and proposals separate.
- Record the validation actually run when claiming a milestone complete.
- Revalidate recipes after generation/catalog changes; update the appropriate
  versions when compatibility changes.
- Keep the technical generator README current alongside this project record.
- Do not mark unrelated existing systems complete without checking them.

## Milestone history

| Date | Milestone | Outcome |
| --- | --- | --- |
| 2026-12-26 | Deterministic standalone generated campaign | Implemented; builds, six automation tests, 1,001 recipes, and packaged startup/restore verified |
| 2026-12-26 | Captive-inspired itemisation integration | Implemented; 237 definitions, ten regression tests, exact inventory/combat/drop continuity, genuine legacy migration and packaged startup/restore verified |
