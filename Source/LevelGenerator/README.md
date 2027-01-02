# Generated sci-fi campaign

## Play

Open the **Generated / CampaignEntry** map in the Content Browser and play
standalone. Existing startup maps and game modes are unchanged.

- WASD: move; mouse: look; E: use a pickup or terminal.
- Left click: attack; hold for automatic/spray weapons. R: reload; V: sensor scan.
- F1-F4: select droid; H: toggle squad hold/follow; G: rally; P: chip editor.
- I: graphical inventory; drag/drop to move or equip, right-click to use; Up/Down,
  Enter, C and X remain available as keyboard actions. Number keys 1-8 use the
  currently selected droid's transient hotbar.
- The four squad members retain separate 64-slot baseline bags and equipment.
  Loot backpacks upgrade bags to 80/96/112/128 slots through the Misc/backpack slot;
  downsizing requires empty extra slots. Switching with
  F1-F4 rebinds the graphical view without reinitializing their items. Generated
  rooms with suitable wall space can contain 16-slot chests; E opens the existing
  container panel to move exact items between the chest and selected droid's bag.
- Dedicated torso battery/power-cell slots are independent of armour and backpacks.
  Drag/drop or Enter equips them. Right-click/C loads fuel or transfers a portable
  battery; Shift reverses portable charging. Movement and energy weapons consume
  battery charge; generators use bag fuel, not free recharge. Empty batteries retain
  reduced mobility. Schema-8 checkpoints preserve all four droids' exact power stores.
- Rooms alternate socket-equipped charging consoles (20 energy/s) and low wall
  sockets (5 energy/s). E connects/disconnects the internal battery; Shift+E charges
  the selected portable battery. Stay nearby with a clear path; full charge or moving
  away disconnects. Room circuit gates remain enforced. These reusable mains sources
  do not grant fuel, ammunition or puzzle flags; connections are not restored in saves.
- Fuel/Micro-turbine/Fusion/Plasma power plants recharge the shared battery that powers
  energy weapons, sensor scans and active internal plugins. See itemisation guidance
  for exact costs. Charging-point placement is gameplay-only and leaves layout hashes
  unchanged; both native variants are owned and cleaned by their generated level.
- F5: checkpoint while standing inside a room; F9: restore. In standalone, F6
  cycles manual slots 1-10, F7 saves the selected slot and F8 restores it. Page Up
  cycles three autosave slots, Page Down restores one, and Home changes the persistent
  standalone autosave interval. F11 opens a real-time save browser with confirmation;
  quick-key restores remain immediate. See itemisation documentation for restrictions
  and retry behavior.
- Collect the keycard, activate the security switch, route source -> relay ->
  security -> lifts, complete the objective, and use the exit.
- Landing lift terminals **call** the platform; the platform terminal **travels**.
- A mission has eleven bases. Completing base eleven validates the next complete
  mission before advancing. Inventory, equipment, ammunition and health carry forward.

The campaign starts with a Knuckle-Duster. Rolled loot uses an independent,
recipe-derived item stream; equipment never changes layout or required puzzles.
See [itemisation documentation](../InventorySystem/README.md) for weapon families,
rarity, armour/internal devices, resource behavior and prototype-art limitations.

An existing checkpoint loads at startup. An incompatible or damaged checkpoint
is reported and is not silently replaced. Launch a separate campaign with a
`?CampaignSlot=MyCampaign` map URL option; names accept letters, digits, and
underscores. Multiplayer is intentionally rejected in this first implementation.

## Determinism

Captive's numbering is used for **new layouts**, not replicas of its maps:

`Seed = ((Mission - 1) * 11) + Base`

Mission starts at one; base is 1-11; arithmetic overflow is rejected. Level
identity also includes generator version, catalog fingerprint, settings, and
the approved retry index. Changing code or content without changing the
appropriate version is not supported.

Version 1 remains the default. Version 2 is an opt-in room-identity prototype:
room 0 is the entrance and room 3 is the generator control room containing the
existing source control. The role records participate in version-2 layout hashes;
version-1 canonical records remain unchanged. The room-volume helper tests an entire
upright capsule, including floor, ceiling and doorway edges, using the supported
translated, unrotated, unit-scale level transform. It is not an escape boundary.
These identities are not finished generator art, an explosive or a countdown.

Topology uses versioned xorshift32 and unbiased bounded sampling. Encounters and
loot use independent streams. Catalog entries and socket IDs are sorted before use.
Integer positions and quarter-turn rotations produce canonical layout records
and a checksum independently of actor spawning, asset load order, or world
physics. Client/server reconstruction can build on this contract later; AI,
player actions, physics, doors, and lifts will still need server authority.

## Modules and construction

See the [Modular 3D Tileset Authoring Guide](TILESET_AUTHORING.md) for dimensions,
pivots, connection sockets, a worked sci-fi assembly example, gameplay fitting
clearance, cooking and acceptance checks. It distinguishes supported catalog
features from future visual/collision adapters.

The default catalog uses the audited **740 x 340** sci-fi hallway floor mesh.
Two-by-four, two-by-six, and three-by-four assemblies retain its native scale and
account for its pivot. Floors are slightly offset visually above their collision
surface to prevent coplanar rendering. Repeated meshes use instancing.

Rooms, corridors, caps, ceilings, stairs, doors, and lift shafts currently use
deterministic collision shells. This is a playable structural kit, not a complete
art pass of every available modular pack. The supplied stair/lift geometry is
purpose-built; imported stair meshes require their own measured adapters.

Create a **LevelModuleCatalog** data asset to author additional room definitions:

- Give every module a unique stable ID and a half-size quantized to ten units.
- Pair each detail mesh with its local transform. These meshes are visual;
  collision comes from the structural shell.
- Empty socket lists derive four face-centre sockets. Authored sockets may be
  offset along a face, with one per face, stable IDs, and matching compatibility
  tags. Keep at least 300 units between a socket centre and a corner.
- Use cardinal socket directions and quarter-turn orientations. The topology
  connects modules freely in 3D; it is not a room-per-cell grid.
- Detail assets must be referenced by cooked data assets or hard references.
  The default floor kit has an explicit cooked reference in the campaign mode.
- Increment the catalog version when changing mesh content in place.

The builder's **Preview Level** and **Clear Generated Level** buttons support
editor inspection. For playable generated maps, select the generated campaign
game mode and set the navigation system class to **LevelNavigationSystem** in
World Settings. The supplied entry map already has both. Generated shell bounds are
refreshed after instance creation before navigation bounds are registered, and the
custom navigation data uses dynamic runtime generation. Powered lift links queue
passengers and pause each active navigation request while manually boarding, riding and
exiting; cancellation preserves the physical platform base and does not resume a newer
request.

Legacy tile-set, dimension, and difficulty fields remain for serialized
compatibility; the new generator uses its catalog and generation settings.

## Validation and saves

Generation uses bounded placement attempts and whole-recipe retries. A complete
mission is approved atomically, with the accepted attempts recorded. Runtime
never substitutes a different base number. Occupied volumes include wall and
ceiling thickness; optional loops cannot bypass progression gates. A state-space
solver checks keycards, switches, power routes, objectives, and reachability.

The validation commandlet regenerates every approved recipe and writes an
approval manifest plus optional mesh bounds/collision audit. The default run
checks **91 missions / 1,001 bases**:

```powershell
$Project = (Get-Location).Path + '\TestProject.uproject'
& 'E:\EpicEngines\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' $Project -run=ValidateGeneratedLevels -Missions=91 -AuditAssets -nullrhi -unattended -nop4
```

Use `-Catalog=/Game/MyCatalog.MyCatalog` for an authored catalog and
`-Output=C:\Reports\ApprovedLevels.json` to choose the report destination.
`-GeneratorVersion=1` is the default; `-GeneratorVersion=2` audits the room-role
prototype. Use a separate output path to avoid replacing an existing report.
`-CreateEntryMap` creates the opt-in entry map only when it does not already
exist; it deliberately refuses to overwrite an existing map.

Run Unreal automation tests under **Adventure.LevelGenerator**. They cover
numbering/RNG vectors, repeatability, invalid layouts, authored sockets, save
integrity, physical floors/stairs/lifts, pickups, enemy damage, and restored
entity state, use-action traces, player stair/lift traversal, queued lift
passengers, and all eleven base transitions including mission rollover and
inventory/health continuity. These are Unreal automation tests, not Visual Studio
native tests.

Current schema-eight campaign saves preserve full recipe identity, four independent
droids, exact bags/equipment/programs, health/resources/cooldowns, physical charge/fuel,
shared gold, entrance-shop stock/buyback, chest contents and stable-ID mutable entities,
including exact enemy rewards and dropped items. Original schema-one through schema-seven saves
are verified against their legacy projections before migration into a verified
checkpoint, retaining bag contents and the original alternating-slot copy.
Unknown legacy definitions and incompatible item catalogs are rejected explicitly.
Enemy/economy and the opt-in equipment museum live in InventorySystem; see its
[gameplay and authoring documentation](../InventorySystem/README.md). They do not
change pure layout generation or its catalog identity.

Two alternating slots retain the previous checkpoint; every write is read back
and verified. Checksums use canonical reflected state with invariant text content
and normalized signed zero, not unstable binary text serialization metadata.
Schema-two keys are lowercased and sorted recursively for editor/cooked consistency.
Unsupported schemas/content, external save changes, corruption, missing assets,
exhausted generation, and navigation failures are reported explicitly.
