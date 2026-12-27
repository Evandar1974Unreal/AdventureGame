# Copilot instructions for AdventureGame

## Read first

- [Project progress](../PROGRESS.md): completed milestones, verification,
  limitations, and proposed next work. Do not treat proposals as approved scope.
- [Generator documentation](../Source/LevelGenerator/README.md): catalog authoring,
  runtime setup, controls, validation, and saves.
- [Itemisation documentation](../Source/InventorySystem/README.md): exact instances,
  equipment adapters, native catalog, combat, prototype-art boundaries and migration.
- [Equipment authoring](../Source/InventorySystem/EQUIPMENT_AUTHORING.md): droid
  mounts, manual base definitions, rigging boundaries and the opt-in museum.
- [Tileset authoring](../Source/LevelGenerator/TILESET_AUTHORING.md): measured kit
  geometry, socket authoring and art/collision acceptance.
- Read the current source before editing; these documents are a guide, not a
  substitute for checking implementation details.

## Project direction and structure

AdventureGame is an Unreal Engine C++ sci-fi adventure inspired by Captive.
Generate original modular 3D bases, not replicas of Captive's maps.
The user has approved a four-droid third-person squad and physical instruction
chips. Multiplayer work is currently paused and out of scope. Preserve standalone
behavior and do not claim network support until separate-process authority,
recipe/hash and ownership checks pass.

- `TestProject.uproject` is the Unreal project; targets are `TestProject` and
  `TestProjectEditor`. Check its engine association before building.
- `Source/LevelGenerator`: deterministic recipes, catalog, layout validation,
  construction, mechanisms, navigation, and generator automation tests.
- `Source/InventorySystem`: existing character/inventory/UI systems, generated
  campaign gameplay adapters, player, enemies, persistence, commandlet, and
  runtime automation tests.
- Keep LevelGenerator independent of InventorySystem. Gameplay integration
  belongs in InventorySystem, which may depend on LevelGenerator.
- `Content/Generated/CampaignEntry.umap` is the opt-in campaign entry map.
  Preserve existing default maps and game modes.

## Editing conventions

- Follow nearby Unreal naming, reflection, ownership, and formatting patterns.
  Preserve existing encoding and line endings; avoid whole-file rewrites.
- Use `SetupAttachment` for component attachments in constructors.
- Preserve reflected property names/types and serialized assets unless an
  intentional migration is part of the task. Legacy generator fields remain
  for compatibility; the new generator uses its catalog and settings.
- Reuse existing usable/inventory interfaces. Invoke reflected interface events
  through their `Execute_` dispatch when Blueprint overrides must be honored.
- Make focused changes. Preserve unrelated working-tree changes and do not
  modify engine source to work around project or IntelliSense problems.
- Report failures explicitly through existing logging/status/error paths.
  Do not silently substitute recipes, discard saves, or return partial success.
- Do not commit secrets or temporary logs, reports, saves, packages, or caches.
  Never delete user saves or terminate a user's editor to unblock validation.
- Update directly related documentation and regression tests when behavior changes.

## Deterministic generation invariants

- Numbering: `Seed = ((Mission - 1) * 11) + Base`; mission starts at 1 and base
  is 1-11. Reject invalid values and arithmetic overflow.
- Full identity includes generator version, catalog fingerprint, settings, and
  accepted retry index. A seed alone does not guarantee content compatibility.
- Keep pure layout generation separate from actor spawning, physics, and assets.
  Use the versioned integer RNG, separate streams, sorted stable IDs, integer
  positions, quarter turns, and canonical hashes.
- Do not use global randomness, pointer order, unordered iteration, wall-clock
  values, or world traces to select layout decisions.
- Placement/search attempts must be bounded. Approve all eleven bases atomically;
  record accepted retries rather than silently changing a level number.
- Preserve the progression solver and gate-bypass checks for keycards, switches,
  power routing, objectives, and exits. Optional routes must not bypass gates.
- Occupied volumes must include actual wall/ceiling thickness and pawn clearance.
  Audit mesh bounds, pivots, sockets, and collision rather than guessing scale.
- Increment appropriate generator/catalog versions for incompatible changes and
  revalidate recipes. Static determinism does not make AI/physics multiplayer-safe.

## Itemisation invariants

- Preserve existing inventory/equipment enum ordering and reflected legacy fields.
  New rolled state belongs in `F_InventoryItem.Instance`; do not reroll on lookup,
  tooltip display, transfer, drop, restore or base advancement.
- Use exact definition plus instance identity for moves and hotbar actions. Rolled
  items never stack. Validate capacity/slots before mutation; preserve both sides
  when pickup, equip, unequip or drop fails.
- Each campaign droid has a 64-slot baseline bag, upgraded by equipped backpacks
  to 80/96/112/128 slots, with separate equipment. The Misc/backpack slot is shared
  with the Survey Sensor; do not renumber serialized slots. Reject occupied-tail
  downsizes atomically. Only the existing droid's `UCharacterInventoryComponent`
  has the 26-slot equipment prefix. The campaign graphical adapter displays
  equipment separately from the variable-capacity bag;
  keep drag payloads bound to the exact source droid and item and invalidate them
  after possession changes. Never bind a plain campaign bag as an equipment prefix.
  Preserve virtual dispatch for inventory init/load/mutations and empty-slot lookup
  through base pointers;
  empty anatomical slots are never available bag space.
- Share `UItemisationLibrary` evaluation and `UItemEquipmentComponent` combat.
  Prefix ammunition must be written back; bonuses are recomputed, not accumulated.
  Evaluate weapon requirements without the weapon's own bonuses. Preserve fully
  legacy integer/uncapped stats; disarm legacy weapon actors when equipping rolls.
  Real legacy mesh replacement must still work after prototype equipment.
- Loot uses a private full-recipe/placement/catalog-derived stream. Catalog changes
  require an explicit compatibility decision; do not modify layout generation
  merely to change items. Family, tier, engineering mark and rarity remain separate.
- World pickups use prototype cube/white-icon art. The campaign pawn uses the
  audited BR_Frame01/ABP_DroidTest presentation and maps anatomical slots through the
  authored ItemDataTable without changing roll identity or stats. Verify slot/socket,
  material and mesh fit before changing mappings. Do not claim imported weapon packs,
  elemental effects or multiplayer are integrated.
- Schema-8 snapshots add exact generated chest slots to shared gold, shop stock,
  enemy rewards and droid/program/power state. Preserve the schema property's original
  default of 1 and explicitly stamp new standalone physical snapshots 8. Verify original
  schema-1-7 projections before migration; strip chest fields, wallet/shop fields for
  schemas 1-6 and power fields for schemas 1-5. Do not reroll saved chest items.
- Physical battery/generator slots are separate from legacy equipment and backpacks.
  Charge/fuel remain on exact instances. Use the shared equipment power bridge;
  campaign supplies/recharge never create energy. Preserve reduced zero-power mobility
  and bounded, conservative portable/fuel transfers. Catalog version 4 explicitly
  accepts only canonical version-1/2/3 projections for old exact rolls.
- Use stable enum names, not editor-only enum display metadata, in native item
  definitions included in catalog fingerprints. Verify editor/cooked identity.
- Enemy archetypes are fixed by stable placement ID. Reject failed structural
  clearance rather than shrinking enemies. Large/boss guards remain room-confined;
  do not claim oversized navigation/lift support. Keep sight, leash and windup checks.
- Gold/death drops are once-only and transactional. Shops validate exact instance,
  ownership, range/sight, funds and capacity before mutation. Preserve finite stock,
  buyback and pending rewards through checkpoints; never reroll on reopen.
- Generated chests reuse container UI and hold exact item instances. Validate live
  droid, base, range and drag identity before mutation; preserve all slots on restore,
  include chest items in identity checks, and keep storage scoped to its base.
- EquipmentMuseum is an opt-in inspection map, not campaign loot or save mutation.
  Preserve authored maps and custom-catalog preview boundaries; no auto-rig is claimed.
- Charging consoles/wall sockets are standalone owned gameplay actors, not layout
  decisions or fuel dispensers. Preserve room gates, clear-path/range checks, exact
  connected target identity and transient connections. Internal mains pauses onboard
  fuel generation; portable charging does not. Active plugin costs use shared battery
  energy; ammo-only weapons and legacy scans retain their existing behavior.
- Verify schema-1 legacy checksums before migration; preserve all bag slots and
  reject unknown definitions. Schema-2 JSON keys are recursively sorted/lowercased
  to avoid reflected FName editor/cooked differences. Test both targets.

## Droid instruction invariants

- Store programs on exact Processor chip instances, not controllers or catalog
  definitions. Editing does not change v1 roll identity or catalog fingerprint.
- Mark 1-8 capacities are 2, 3, 4, 6, 8, 10, 12 and 16 rows. Disabled rows count.
  Validate version, enums, compatible targets/actions and finite thresholds before
  atomic mutation. Server handlers must also validate ownership and the live chip.
- Selection is ordered and skips unavailable actions. Human control and disabled
  state suspend AI. Reuse shared combat/resources rather than inventing AI damage.
- Keep the instruction types cycle-free for exact item reflection. Legacy schema
  projections must exclude the additive Program field before checking old digests.
- Native UMG trees must be built in RebuildWidget before calling the superclass;
  constructing the root only in NativeConstruct produces an empty rendered widget.
- AI handoff cancels only that droid's lift ticket and preserves its physical base.
  Client geometry-only construction must not duplicate server mechanisms or AI links.

## Runtime, navigation, and persistence

- Build replacement levels transactionally; a failed candidate must not destroy
  the current playable level. Clean up generated actors through their ownership.
- Instanced structural shells provide deterministic collision; catalog details
  are visual. Ensure new detail assets are explicitly cooked.
- Generated game worlds require `ULevelNavigationSystem` and the supported agent's
  exact `ALevelNavigationData` class. A compatible superclass is not sufficient
  for Unreal navigation registration. Preserve readiness checks before restore/play.
- Lift landing controls call the platform; platform controls travel. Preserve
  boarding, obstruction safety, queued passengers, and safe landing behavior.
- Saves preserve full recipe/hash, inventory, health, safe player position, and
  stable-ID mutable entities. Preserve consumed loot and dead-enemy state.
- Keep alternating slots, checksum validation, read-back verification, and
  external-change protection. Canonical checksums normalize signed zero and
  invariant text; binary FText metadata is not a stable checksum representation.
- Reject unsupported schemas/content explicitly without overwriting checkpoints.
  Future migrations must be deliberate and tested.

## Build and verification

Use Windows PowerShell from the repository root. Filesystem paths use backslashes;
Unreal asset paths such as `/Game/Generated/CampaignEntry` retain forward slashes.
The engine below is the known local installation; adjust it for another machine.

```powershell
$UE = 'E:\EpicEngines\UE_5.7'
$Project = Join-Path (Get-Location).Path 'TestProject.uproject'
& "$UE\Engine\Build\BatchFiles\Build.bat" TestProjectEditor Win64 Development "-Project=$Project" -WaitMutex
```

Use `TestProject` instead of `TestProjectEditor` for a standalone build.
If Live Coding blocks a build, report the blocker; do not kill the editor or
replace loaded binaries. Distinguish compiler errors from IntelliSense diagnostics.

Generator tests are Unreal automation tests, not Visual Studio native tests:

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -NoLoadStartupMap -nullrhi -unattended -nosound -nop4 '-ExecCmds=Automation RunTests Adventure.LevelGenerator' '-TestExit=Automation Test Queue Empty'
```

Use `Adventure.Itemisation` for focused roll/inventory/combat/persistence tests,
`Adventure.DroidPower` for physical power/charging points, `Adventure.DroidInstructions`
for chips/UI, `Adventure.Squad` for squad integration, `Adventure.Campaign` for enemy/economy
checks, or `Adventure` for all 36 verified editor tests.
Inspect actual test results/logs; the process may exit successfully even when an
automation test fails. Movement integration tests require successive engine frames,
not repeated world ticks within one frame, and a correctly configured controller.
Memory round-trips must retain exact energy; runtime checks must distinguish exact
restore from subsequent ordinary recharge. Recook reflected changes rather than
reusing stale unversioned Blueprint exports.

After generation/catalog changes, regenerate the acceptance sample:

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -run=ValidateGeneratedLevels -Missions=91 -AuditAssets -nullrhi -unattended -nop4
```

This validates 1,001 bases, not every future mission or custom catalog.
For cooking/asset/runtime changes, verify a packaged build with the explicit
campaign map, a unique `CampaignSlot`, and checkpoint startup/restore. Keep
packaging output outside source control and clean only exact test-owned saves.
Headless checks do not replace rendered playtesting or performance profiling.

Documentation-only changes do not require a build. For code changes, run the
smallest relevant build/tests, expand verification when necessary, and report
what actually passed along with any remaining limitations.
