# AdventureGame - Project Progress

Last updated: 2026-12-26

## Purpose

Use this document as the project baseline and handover record. It separates
implemented and verified work from proposed future work. Update it when a
milestone is completed, a decision changes, or a limitation is discovered.

This baseline primarily covers the generated campaign. Existing inventory,
character, UI, and other game systems have not received a project-wide audit;
their presence does not imply that they are release-ready.

## Project direction

Build a Captive-inspired sci-fi adventure with newly generated modular 3D bases,
exploration, combat, loot, objectives, and progression puzzles.

- Standalone gameplay first; multiplayer implementation later.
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

**Playable standalone generated-campaign baseline implemented and verified.**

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
| Gameplay | First-person campaign player, interaction feedback, usable doors/lifts/controls, pickups, basic enemies and damage |
| Campaign | Base advancement, base-eleven mission rollover, on-demand next-mission approval, inventory/health continuity |
| Persistence | Versioned two-slot saves, recipe/hash checks, safe room checkpoints, mutable entity restoration, read-back verification |
| Editor/tools | Preview and clear actions, opt-in campaign entry map, validation commandlet, generator documentation |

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

These checks do not constitute exhaustive gameplay, visual, performance, or
multiplayer testing. Unreal automation results must be inspected: process exit
code alone is not sufficient evidence that every test passed.

## How to try the baseline

1. Open `TestProject.uproject` in Unreal Engine.
2. Open **Generated / CampaignEntry** in the Content Browser.
3. Play standalone.
4. Find the keycard, activate the security switch, route power, complete the
   objective, and use the exit.

Controls: WASD to move, mouse to look, E to use, left click to attack,
F5 to checkpoint, and F9 to restore. Landing lift terminals call the platform;
the platform terminal starts travel.

Existing campaign checkpoints load at startup. Use the map URL option
`?CampaignSlot=MyCampaign` for a separate campaign.

See [generator documentation](Source/LevelGenerator/README.md) for catalog
rules, validation commands, saves, and setup requirements.

## Current limitations and deferred scope

- Multiplayer gameplay is not implemented and is explicitly rejected by the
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
- Broad stress testing, visual review, balancing, and performance profiling are
  not covered by this milestone.

## Proposed next milestones

These are recommendations, not completed work or a newly approved scope.

1. **Playable review and priorities**
   - Play representative bases with rendering enabled.
   - Review navigation, readability, interaction placement, combat, and pacing.
   - Record reproducible problems and agree the next feature scope.
2. **Modular art and presentation**
   - Audit and adapt additional wall, ceiling, doorway, and stair resources.
   - Preserve collision clearances, sockets, and deterministic layout identity.
   - Improve lighting, objective feedback, and environment readability.
3. **Gameplay integration and balancing**
   - Agree how the baseline connects to existing droid, inventory, and UI systems.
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
