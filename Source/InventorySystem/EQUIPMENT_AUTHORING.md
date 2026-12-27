# Equipment Authoring and Auto-Rig Guide

## Purpose and scope

Create more original base equipment for enemy loot and dungeon shops, and
prepare its visual assets for the four-droid squad. Read the [itemisation baseline](README.md)
and [tileset guide](../LevelGenerator/TILESET_AUTHORING.md) alongside this document.

This is an authoring contract, not an automatic rigging tool. The first native
base expansion and opt-in equipment museum are implemented; follow the
[itemisation baseline](README.md#equipment-museum) for preview controls.
Multiplayer remains paused. Use assets you own or are licensed to use; create original designs.

## 1. Base definitions versus rolled items

A base definition is the template: stable ID, name, equipment slot, weapon family,
unlock tier, baseline mechanics, compatible perk pool and pickup art. A rolled
instance adds its exact identity, tier, engineering mark, rarity and perks, then
retains mutable ammunition, energy/fuel or chip program where applicable.

More seeds only create variations of existing definitions. Meaningful variety
requires more base designs with distinct trade-offs, not recolours presented as
new mechanics. Keep these axes separate:

- Base model: what the equipment is and its intended role.
- Unlock tier: when it becomes eligible.
- Engineering mark: rolled engineering grade; chip storage uses this grade.
- Rarity: quality colour and perk budget.
- Art variant: appearance, not permission to change stats or reroll identity.

The current version-4 native catalog has 330 definitions: 33 weapons, 273 anatomical
armour pieces, four internal devices, four backpacks and sixteen power items. It is not
procedural physical part assembly: barrels, grips and armour plates are not yet
independently rolled or assembled into new meshes.

## 2. Base-item expansion and further candidates

The first ten weapon templates and all three armour sets below are implemented
with existing mechanics. Further support/logistics/supply models remain proposals.
Armour sets differ in unlock tier and protection, not unimplemented movement penalties.

| Area | Candidate original bases | Intended distinctions |
| --- | --- | --- |
| Melee | Salvage Cutter, Impact Baton, Breach Cleaver | Reach versus cadence versus damage |
| Handgun | Service Sidearm, Heavy Revolver | Magazine/cadence versus per-shot damage |
| Rifle/automatic | Patrol Carbine, Compact Repeater | Range versus close-range sustained fire |
| Laser | Survey Beam (implemented), Pulse Emitter (future) | Range/cadence versus energy cost |
| Cannon/spray | Breach Cannon, Arc Sprayer | Existing radial impact or short-cone roles; names do not imply new elemental mechanics |
| Armour | Scout Shell, Security Plating, Industrial Carapace | Implemented protection/unlock differences across all 21 anatomical slots |
| Support | Processor models, servo packages, sensor modules | Requires explicit evaluator and slot/identity integration |
| Logistics | Backpack models, battery models, power plants | Requires explicit capacity/power handling, not just new names |
| Supplies | Health, ammunition and fuel supplies | Distinct use/stack/price rules must be wired and tested |

Choose a first batch of distinct weapon templates, then complete armour sets and
support/logistics models. Preserve the existing progression ladder; new unlocks
should fill useful gaps rather than replace all current candidates at a tier.
Movement penalties, elemental effects, shields, new fuel technologies and repair
services need separate mechanics work before advertising them as item benefits.

For each proposed base record:

- Stable definition ID and player-facing name; family and exact equipment slot.
- Unlock tier, baseline stats/resource costs and intended trade-off.
- Compatible perk pool; no incompatible or duplicate perks.
- Pickup mesh, icon, equipped visual and material references as separate concerns.
- Mount bone/socket, pivot, local transform and measured bounds.
- Proposed enemy reward/shop eligibility and price band, once those systems exist.
- Compatibility decision and acceptance evidence.

Prices, drop weights and equipped-art mappings are not existing fields of
FItemDefinition. Do not pretend a spreadsheet or ItemDataTable row wires them.

## 3. What 'auto-rig' means for this project

Most existing droid armour is rigid Static Mesh equipment attached to the animated
frame, not a separately skinned character. For this path, rigging means authoring
the correct local pivot and attachment; automatic skin weights are unnecessary.

The campaign uses BR_Frame01 with ABP_DroidTest. Preserve the frame's skeleton,
reference pose, bone names and animation compatibility. The capsule is radius 34,
half-height 88; the frame component has local location (0,0,-90) and yaw -90.
These are character setup values, not transforms to bake into every armour mesh.

### Current constructor attachment references

| Anatomical slot | Reference bone |
| --- | --- |
| Head / Neck | head / neck_01 |
| Torso / Belly / Pelvis | spine_03 / spine_01 / pelvis |
| Left / right shoulder | clavicle_l / clavicle_r |
| Upper arm | upperarm_l / upperarm_r |
| Lower arm | lowerarm_l / lowerarm_r |
| Hand | hand_l / hand_r |
| Upper leg | thigh_l / thigh_r |
| Lower leg | calf_l / calf_r |
| Foot | foot_l / foot_r |
| Toes | ball_l / ball_r |

The legacy mesh-update path also uses configured character socket names. Inspect
the actual skeleton and active attachment path; do not assume every map uses the
constructor bone name or that a new socket is automatically discovered.

### Rigid armour workflow

1. Use the existing frame and a known fitting part as reference in your DCC tool.
   Work in centimetres and preserve the frame reference pose.
2. Model each anatomical piece separately. Allow moving joints clearance; do not
   make a rigid part bridge two independently moving bones.
3. Express the piece's pivot/orientation in its intended mount's local space.
   Verify the export/import axis conversion against the reference asset.
4. Import as a Static Mesh, with intentional materials, normals, UVs and LODs.
   Check native dimensions at scale 1; avoid mirrored negative-scale attachments.
5. Preview on the actual animated frame using the active bone/socket and local
   transform. Test idle, walking, turning and attacks, not just the reference pose.
6. Check clipping at shoulders, elbows, wrists, hips, knees, neck and feet; check
   left/right variants independently. Record any required offsets explicitly.
7. Wire the equipped presentation deliberately, then test equip, swap, unequip,
   droid switching and restore without altering exact rolled state.

Campaign armour components currently have NoCollision; the character capsule
provides movement collision. Decorative armour does not create limb hitboxes or
change navigable clearance. Oversized art still needs visual/camera acceptance.

### Deforming equipment and weapons

If an item genuinely needs deformation, author a Skeletal Mesh with compatible
bones/reference pose and carefully reviewed skin weights. Auto-weighting is only a
starting point: inspect bending, rigid areas and animation poses. The current
anatomical adapter uses Static Mesh components; a skeletal armour item requires a
new deliberate presentation adapter. Do not substitute a Skeletal Mesh into a
Static Mesh field or silently replace the main frame.

Weapons need a documented grip pivot, hand mount and muzzle/attack origin. The
legacy path attaches its weapon actor through the configured MainHand socket;
rolled campaign weapons currently use prototype presentation and shared native
combat. Importing a weapon pack alone does not wire equipped meshes, muzzle effects,
animations or attachments. Preserve ammunition and disarm legacy weapon actors
when equipping rolled weapons.

Backpacks, batteries, generators and internal modules currently have gameplay/UI
slots, not a complete external mount/art adapter. Suggested torso/back mounts must
be measured and explicitly wired before claiming they are automatic.

## 4. Catalog and presentation wiring

Native gameplay definitions live in UItemCatalog; the authored ItemDataTable uses
F_InventoryItem rows. They serve different purposes. Adding an art table row alone
does not make that base eligible for native rolled loot.

The current campaign presentation selects the first lexically sorted matching
anatomical slot row with an EquipmentMesh. It does not distinguish all armour base
models or rarities. An additional row will not reliably produce model-specific art.
A future exact-definition presentation mapping must be implemented intentionally,
with a stable lookup and explicit missing-art diagnostics. Keep prototype pickup
meshes separate from actual slot-compatible armour meshes.

Current native catalog validation requires:

- Nonempty unique IDs/names, nonnull pickup mesh/icon and version at least 1.
- Unlock tier 1-64 and a valid existing equipment slot/family.
- Weapon slot exactly when the weapon family is not None.
- Finite damage 0-1000, armour 0-100, range 50-10000, interval 0.1-5,
  energy cost 0-100, pellets 1-8 and magazine 0-100.
- At least three unique compatible perks, even for bases with no common perks.

New support IDs need evaluator support: existing processor, backpack and power
behavior is not inferred from a display name. Keep the 26-slot legacy ordering,
separate campaign bags and separate physical power slots intact.

Catalog edits change the fingerprint and future loot stream. Use stable enum names,
not editor-only enum display metadata, when constructing hashed definition names.
Compare the actual editor and cooked fingerprints: display metadata can disappear
in a package even when editor-only tests pass. Retain deliberate
legacy catalog projections and exact-item validation; verify old save digests
before migration. Do not reroll existing items, silently accept unknown content or
change level layout generation merely to add equipment. Fingerprints include mesh
and icon paths, not all asset contents; review in-place art changes explicitly.

## 5. Loot, shops and acceptance

Enemy reward tables and shop stock are proposed consumers of these definitions.
They should select compatible unlocked bases, then roll exact instances using
separate versioned streams. Preserve base/tier/mark/rarity distinctions and saved
contents. Purchased, sold, dropped or restored equipment must not reroll or refill.

Before accepting an implementation:

- Validate every added definition and eligible tier, plus all rarity perk budgets.
- Verify stable results under catalog ordering changes and repeated recipe inputs.
- Test exact bag/equipment/drop/hotbar transfers, capacity failures and requirements.
- Test ammunition, physical energy/fuel and chip program preservation where relevant.
- Check every new visible mount in motion on all four droids, including legacy maps.
- Test distinct base-art selection; verify missing/incompatible art is reported.
- Explicitly cook new assets and test fresh packaged startup and checkpoint restore.
- Verify old catalog/save compatibility using actual supported fixtures.
- Run relevant Adventure.Itemisation tests, editor/standalone builds and expanded
  integration tests when enemy rewards or shops are implemented.

Documentation alone does not require a build. A guide is not an auto-rig tool or
proof of rendered fitting; those remain separate implementation and acceptance work.
