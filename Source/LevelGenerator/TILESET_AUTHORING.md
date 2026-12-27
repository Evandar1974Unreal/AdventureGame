# Modular 3D Tileset Authoring Guide

## Purpose and current scope

Use this guide to create original modular sci-fi environments for AdventureGame.
The visual inspiration is Captive; do not reproduce its maps or copy its artwork.
A "tileset" here means a reusable 3D mesh kit and its room catalog, not a fixed
2D tile grid. Rooms connect through sockets, corridors, stairs and lifts.

Read [generator setup](README.md) and [project progress](../../PROGRESS.md) first.
This guide documents the current implementation; it does not add new generator
features or authorize changes to collision, generation or saved recipes.

**Currently supported:** catalog room footprints, cardinal connection sockets,
paired visual meshes/transforms, quarter-turn placement and instanced details.
**Not currently supported through catalog data alone:** arbitrary room shapes,
custom ceiling heights, imported stair/lift collision adapters, decorative actors,
per-detail material overrides or arbitrary mesh sockets controlling topology.

LevelGenerator owns geometry and navigation. InventorySystem owns campaign
terminals, charging points, loot and enemies. Keep that dependency one-way.

## 1. Coordinate and dimension contract

Use Unreal centimetres: **1 Unreal unit = 1 cm**. Z is up; use +X as the kit's
forward direction. Measure imported bounds and pivots rather than trusting an
export application's displayed dimensions. Avoid negative or nonuniform scale;
prefer native-size meshes and scale 1 in catalog transforms.

The current structural shells have these dimensions:

| Element | Current dimensions / placement |
| --- | --- |
| Room origin | Centre of the floor footprint, floor surface at local Z=0 |
| Room half-size | X and Y each 500-2000; multiples of 10 |
| Room full footprint | Twice its half-size; rectangular |
| Room floor | 20 thick, from Z=-20 to 0 |
| Room walls | 20 thick, outside the footprint boundary, Z=0 to 300 |
| Ceiling | 20 thick, from Z=300 to 320 |
| Corridor clear width | 400; outer width including walls 440 |
| Door opening | 400 wide, clear to Z=260; header occupies Z=260-300 |
| Elevation increment | Exactly 320 |
| Corridor length setting | 1000-3000; default 1200 |
| Droid capsule | Radius 34, half-height 88; camera boom length 220 |

The occupied-volume validator reserves room wall/ceiling thickness and corridor
shells. Visual trim must not extend beyond that reserved envelope or make the
walkable interior appear passable where collision blocks it. Decorations must not
reduce door, stair, lift or pawn clearance. The capsule alone is not enough:
rendered third-person camera clearance also needs testing.

Use a 10-unit placement grid for catalog dimensions/socket offsets. Meshes need
not have dimensions divisible by a larger arbitrary grid: the existing floor is
740 x 340. Assemble the kit using its measured dimensions, not guessed scaling.

## 2. Recommended mesh kit

These are recommended authoring pieces, not automatically discovered assets:

- Floor panel, edge strip and threshold.
- Straight wall, inner/outer corner, end cap and doorway frame.
- Ceiling panel and ceiling edge/corner trims.
- Corridor wall/floor/ceiling pieces compatible with the 400-unit passage.
- Stair flights, landing trim and stair side panels.
- Lift platform, shaft trim and landing doorway.
- Terminal/console housing and low wall-socket faceplate.
- Optional pipes, vents, lights, signs and other nonblocking detail meshes.

Start with one complete, plain kit before adding damaged or themed variants.
Stairs/lifts are currently purpose-built structural geometry. Imported visual
replacements must be measured against it; supplying a mesh does not replace the
existing movement, collision or lift mechanism.

For each asset record its bounds, pivot, intended orientation, material slots,
collision, native dimensions and intended role. Suggested names such as
`SM_BaseKit_Floor_740x340` and `SM_BaseKit_Wall_Straight` are conventions for new
assets, not a reason to rename existing serialized content.

## 3. Pivots, seams and material preparation

For a new kit, choose and document consistent pivots:

- Floor/ceiling pieces: a repeatable grid corner or centre.
- Wall pieces: a repeatable base edge, with inward-facing direction documented.
- Door frames: floor-level opening centre.
- Stairs: bottom landing reference; record top landing and rise/run.
- Lift pieces: platform centre and exact landing surfaces.
- Wall fittings: mounting plane and outward-facing direction.

Existing assets may use different pivots. Preserve them and compensate through
catalog transforms; do not reimport with a moved pivot without a compatibility
review. Check joins at 0, 90, 180 and 270 degrees, including rotated rectangular
assemblies. Avoid overlaps, gaps and coplanar surfaces that cause z-fighting.

Use shared materials/material instances and consistent texel density. Verify
normals, tangents, UVs, lighting/shadows and seams in a rendered scene. The current
detail adapter uses each mesh's assigned materials; catalog transforms do not
provide per-instance material overrides. Plan mesh/material variants accordingly.

## 4. Catalog authoring

Create a LevelModuleCatalog data asset and assign it explicitly to the campaign
mode or builder being tested. Preserve the existing default map/game mode.
Changing legacy TileSet fields does not configure the new generator.

For each module:

1. Set a unique, stable, nonempty `Id`.
2. Set `HalfSize` to the full assembly dimensions divided by two.
3. Add matching `DetailMeshes` and `DetailTransforms` entries in the same order.
4. Use transforms relative to the room's floor-centre origin.
5. Add explicit connection sockets if the default face centres are unsuitable.

Current limits: 1-128 modules per catalog; at most 256 detail entries per module;
paired mesh/transform counts; valid transforms and nonempty mesh references.
Catalog validation does not prove that visual bounds fit the room or align with
collision. Inspect that separately.

### Connection sockets

Catalog connection sockets are logical records, **not Static Mesh Editor sockets**.
Their fields are stable `Id`, cardinal `Direction`, integer XY `Offset` and a
matching `Compatibility` tag (default `Personnel`).

- Directions are `(1,0)`, `(0,1)`, `(-1,0)` or `(0,-1)`.
- At most one socket per face; 1-4 explicit sockets per module.
- Offsets are multiples of 10 and lie exactly on their corresponding boundary.
- Socket centres must be at least 300 from the nearest corner along that face.
- Connection height is the room floor; sockets do not define arbitrary Z offsets.
- IDs are unique within the module; compatibility tags must be nonempty.

For half-size `(740,680)`, face-centre offsets are `(740,0)`, `(0,680)`,
`(-740,0)` and `(0,-680)`. An empty socket array derives these four face centres.
The generator rotates sockets with the room in quarter turns and matches tags.
Do not bake a solid visual wall across a potential opening: catalog details are
not dynamically cut when a connection is selected. Keep face openings clear or
implement a deliberate connection-aware visual adapter separately.

## 5. Worked example: the existing sci-fi floor

The native sci-fi adapter requires a measured floor mesh with XY bounds **740 x
340** (within 0.1). It creates these unscaled assemblies:

| Module ID | Panel count X x Y | Full footprint | HalfSize |
| --- | --- | --- | --- |
| SciFi_Hall_2x4 | 2 x 4 | 1480 x 1360 | (740,680) |
| SciFi_Hall_2x6 | 2 x 6 | 1480 x 2040 | (740,1020) |
| SciFi_Hall_3x4 | 3 x 4 | 2220 x 1360 | (1110,680) |

It adds one detail mesh/transform per panel, with scale 1 and no local rotation.
For panel indices X/Y beginning at zero, its measured-pivot placement is:

```text
LocalX = -HalfSize.X + (X + 1) * 740
LocalY = -HalfSize.Y + Y * 340
LocalZ = 0.5 - MeshBounds.Origin.Z - MeshBounds.BoxExtent.Z
```

This places the panel's top surface at Z=0.5 above the structural floor to avoid
coplanar rendering. The asymmetric XY formula accommodates the existing asset's
pivot; it is **not** a universal formula for a new centred-pivot mesh. Verify the
actual bounds origin before reusing it. A centred panel would instead be placed
at its cell centre with the corresponding measured Z correction.

In a custom catalog, reproduce the assembly with paired mesh/transform entries
and leave sockets empty for four default face-centre connections. Confirm the
outer panel bounds match the specified footprint before generation testing.

## 6. Collision, navigation and gameplay fittings

Catalog details are rendered through instanced mesh components with **NoCollision**.
The generated structural shells supply collision. Do not rely on an imported
visual wall, obstacle or stair to block the player. A gameplay obstacle requires
an explicit collision-aware integration, not just a catalog detail entry.

Generated game worlds require LevelNavigationSystem and agent registration for
the exact LevelNavigationData class. Preserve navigation readiness before play or
restore. Check actual droid traversal, AI routes and third-person camera behavior
through every doorway, stair and lift landing; a visual inspection is insufficient.

Charging points are separate owned gameplay actors. Current rooms alternate a
socket-equipped console and a low wall socket. Socket centres are mounted at Z=22;
console body centres at Z=60. Their faces point into the room, placement avoids
door openings, and users need a clear path within 250 units. Leave wall mounting
areas and approach space unobstructed by visual pipes, trims or furniture.

Do not bake a second usable charger, terminal, door or lift into the detail kit.
Those mechanisms are spawned by gameplay/runtime code, follow progression flags
and retain their own interaction/collision behavior. Art replacements must align
with those existing actors and remain owned by the generated level.

## 7. Performance and cooking

Repeated details sharing a mesh are instanced. Reuse mesh/material assets where
appropriate, avoid unnecessary material slots and excessive small detail pieces,
and supply suitable LODs or a deliberately tested Nanite setup. Profile a rendered
representative base before making performance claims; headless tests are not a
GPU or draw-call benchmark.

Soft mesh paths must resolve in a cooked build. Explicitly reference/cook the
catalog and all required assets through project content or supported packaging
configuration. The default floor already has a hard campaign reference; that does
not automatically cook a new custom kit. Fresh-cook changed reflected assets and
validate the packaged map, not just editor preview.

## 8. Versioning and acceptance checklist

Catalog identity includes version, module IDs, dimensions, sockets, mesh paths and
transforms. Editing mesh content in place is not automatically detected from its
path: increment the catalog version and make an explicit save/content compatibility
decision. Do not silently replace a recipe or reinterpret old checkpoints.

Before accepting a kit:

- Verify import scale, pivots, bounds and all four rotations.
- Check seams, floor height, wall thickness, materials and ceiling/camera clearance.
- Confirm openings match sockets and no details visually block valid routes.
- Confirm visual extents fit the occupied-volume envelope.
- Traverse corridors/stairs/lifts with a droid and test AI navigation.
- Exercise doors, landing/platform controls, terminals and both charger types.
- Validate the custom catalog, approve complete missions and compare repeated hashes.
- Fresh-cook/package the explicit campaign map and required catalog/assets.
- Use a unique test CampaignSlot; verify startup and separate-process checkpoint
  restore. Clean only exact test-owned saves, never a player's checkpoints.
- Record rendered acceptance and remaining art/performance limitations honestly.

From the repository root, validate an authored catalog (replace the example asset
path with your real catalog and choose a report location outside source control):

```powershell
$UE = 'E:\EpicEngines\UE_5.7'
$Project = Join-Path (Get-Location).Path 'TestProject.uproject'
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -run=ValidateGeneratedLevels -Missions=91 -AuditAssets '-Catalog=/Game/MyCatalog.MyCatalog' '-Output=C:\Reports\MyKitAcceptance.json' -nullrhi -unattended -nop4
```

Inspect the approval report, logs and actual asset coverage. The 91-mission sample
is 1,001 bases, not proof for every future mission or every mesh in a custom kit.
Use the Unreal automation selectors in [generator setup](README.md) and
[itemisation validation](../InventorySystem/README.md) for the relevant geometry,
gameplay, charging and persistence checks. Builds/tests are not required merely
for editing this guide, but are required for implementing a new runtime adapter.
