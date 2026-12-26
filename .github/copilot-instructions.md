# Copilot instructions for AdventureGame

## Read first

- [Project progress](../PROGRESS.md): completed milestones, verification,
  limitations, and proposed next work. Do not treat proposals as approved scope.
- [Generator documentation](../Source/LevelGenerator/README.md): catalog authoring,
  runtime setup, controls, validation, and saves.
- Read the current source before editing; these documents are a guide, not a
  substitute for checking implementation details.

## Project direction and structure

AdventureGame is an Unreal Engine C++ sci-fi adventure inspired by Captive.
Generate original modular 3D bases, not replicas of Captive's maps.
The generated campaign is standalone-first; multiplayer gameplay is deferred.
Do not implement multiplayer or change this boundary without an explicit request.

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

Narrow the automation prefix for focused changes. Inspect actual test results/logs;
the process may exit successfully even when an automation test fails. Movement
integration tests require successive engine frames, not repeated world ticks
within one frame, and a correctly configured controller.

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
