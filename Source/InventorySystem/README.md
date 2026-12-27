# Itemisation baseline

## Scope

The native catalog contains 23 Captive-named weapons, 210 armour definitions
(ten profiles across the existing 21 body slots), and four internal devices.
Balance, perks and gameplay implementations are original prototype designs, not
copies of Captive's statistics or Borderlands' item generation.

The generated campaign is the playable integration point. Existing droid inventory,
container, hotbar and tooltip routes also preserve rolled items. The droid's
native equipment component reads its existing equipment prefix; each campaign
squad member has a 64-slot bag and separately stored equipment.

This is a functional itemisation foundation, not final weapon art or balancing.
World pickups use an explicitly cooked cube and white icon. Rolled prototype gear
does not replace the droid's anatomical meshes. Imported weapon packs, attachments,
animations, limb-specific damage and production icons have not been audited or
assigned by this implementation.

## Playing

Open `/Game/Generated/CampaignEntry` and play standalone. Existing default maps
are unchanged. Use `?CampaignSlot=MyCampaign` for a separate checkpoint pair.

| Input | Action |
| --- | --- |
| WASD / mouse | Move / look |
| E | Use pickup or terminal |
| Left click | Attack; hold for automatic and spray weapons |
| R | Reload |
| V | Scan for the nearest enemy or pickup within sensor range |
| F1-F4 | Switch the directly controlled droid |
| H / G | Toggle AI hold/follow / rally AI squadmates |
| P | Open or close the installed chip's real-time program editor |
| I | Show/hide native inventory |
| Up / Down | Select bag or equipment slot |
| Enter | Equip selected bag item, or unequip selected equipment |
| C | Consume a selected supply pack |
| X | Drop selected bag item with its exact rolls and ammunition |
| F5 / F9 | Checkpoint / restore |
| F10 | Open or close the real-time session and guest-profile panel |

### Guest profiles and experimental sessions

The normal multiplayer guard remains enabled. Development builds alone can host an
isolated `SquadNetTest_` campaign or join an explicit trusted LAN address via F10.
This is a private trusted-host prototype: profile IDs and checksums are not account
authentication; copied saves, backups, rollback and hostile peers are not protected.
Never use valuable profiles. Shipping and Test builds cannot enable this session path.

To export a squad member, stand all four droids safely in rooms, switch away from
the living member to export, select its slot in F10, and click **Export squad
member** twice after checking its identity. The member, including exact bag and
equipment, moves to a new local profile; its campaign slot receives an empty new
droid. The export is not an undoable copy. Choose the profile in the panel to
inspect or offer it. Export is standalone-only and cannot target a reserved guest.

The profile is staged locked before the campaign replacement and receipt are
verified. If final profile release fails, reopen the same source campaign and use
**Recover local export** on that profile. If the source checkpoint has the matching
export receipt, recovery releases the profile. Otherwise recovery writes and verifies
a matching campaign retirement record, then permanently retires the staged copy;
it never releases a second copy of the droid or its items. The current campaign
remains authoritative. If interrupted after the retirement checkpoint, reopen the
same source campaign and retry. A retired profile is visible for inspection but
cannot be offered or reused. A conflicting, inaccessible, or wrong campaign and a
full journal leave the profile locked. Do not manually copy or delete saves to
resolve ambiguity. Checkpoint conflicts and failed read-back may require restarting
the source campaign to establish the durable state. The receipt and retirement
journals each have a 256-entry limit; there is no compaction UI.

Hosting and joining checkpoint the source campaign first. For an orderly guest exit,
resolve the profile with the host and click **Leave session** twice, or explicitly
choose **Leave with profile locked** twice to retain the durable lock for recovery
with the same host campaign. The host must checkpoint before departure is approved.
A lost or timed-out response leaves the profile locked; retry departure or recover
through the original host. Ambiguous offers not yet recognized by the host cannot use
this leave action and must be recovered first. A connection or travel failure returns
to the source campaign and opens F10 with an error; unresolved profiles remain locked.

To end hosting, resolve all offers, reservations and return acknowledgments and ask
**every guest to leave first**. Then click **End hosted session** twice. A failed
checkpoint leaves the session running; an offline reserved guest must reconnect and
complete recovery. There is no forced-return or forced-end action. Profile export to
an existing profile and restoring an exported member into its source squad are not
provided. F10 has no session discovery; host addresses and player IDs are manual.
Fresh Development editor and packaged two-process smokes covered normal and locked
exit, blocked shutdown, checkpoint conflict and source restoration. Separate-machine
play, real-player UI, packaged reconnect, late join, transitions, sustained combat and
broader failure/recovery cases remain unverified, so the normal guard stays enabled.
Account authentication, anti-cheat, protection against copied or rolled-back saves,
Internet matchmaking and protection from an untrusted peer/host are outside this
private trusted-LAN prototype's scope.

Inventory remains real-time, not a pause menu. The HUD shows rarity, tier, mark,
requirements, resolved stats, perks and current weapon resources. Supply packs
restore 25 health, energy and reserve ammunition. Energy also recharges naturally.
A guaranteed Knuckle-Duster starts a new campaign. Unequip the weapon for Fist
attacks, which never require ammunition or energy. Mandatory puzzles never depend
on random equipment.

On the existing droid, left click and R invoke the shared native combat component
for rolled weapons; legacy weapon behavior and existing map/UI assets remain in
place. `Items.LastError` is available to Blueprint presentation. This adapter is
not a claim that the existing droid maps or all their unrelated systems are complete.

## Progression and weapon mechanics

Loot tier is `clamp(1 + (level number - 1) / 2, 1, 64)`. Each named weapon unlocks
at the next tier in this ladder. Weapons near the highest unlocked tier remain
eligible; endgame loot continues to use the top portion of the ladder.

| Family | Names | Baseline behavior |
| --- | --- | --- |
| Brawling | Knuckle-Duster, Battle-Glove | Short fan of melee traces; each target hit once |
| Blade | War-Blade, Light-Blade, Fire-Axe | Longer melee fan, distinct damage/cadence |
| Handgun | Pistol, Colt, Magnum | Ranged hitscan with magazine/reserve ammunition |
| Rifle | Rifle, Shotgun, Hunter | Longer-range shots; Shotgun/Hunter use multiple pellets |
| Automatic | Uzie, Rapedo, Booster | Held-fire hitscan; Booster fires a multi-ray burst |
| Laser | Hand-Laser, Lyte-Zapper, Ion-Pulse | Long-range hitscan consuming energy |
| Cannon | Mono-Cannon, A51-Launcher, Twin-Cannon | Hitscan impact with occlusion-aware radial damage |
| Spray | Airosoll, Acid-Dispenser, Flame-Thrower | Held-fire short cone; each target hit once; energy consumption |

These are baseline family mechanics. Cannon projectile flight, elemental damage-over-time,
physical ammunition pickups, manufacturers and physical part assembly are deferred.

Armour profiles: Human, Tindron, Coppator, Bronzite, Ironide, Cromize, Silvosh,
Rosteeld, Stenforcer and Titaniux. Each profile unlocks three tiers after the previous
one. All 21 existing anatomical slots are represented; enum order is unchanged.

Tier, engineering mark (1-8) and rarity are separate fields. Weapon requirements
are Strength and Dexterity `min(10 + (tier - 1) / 8, 15)`, evaluated without the
weapon itself. Common Processor and Servo Upgrade bonuses can meet the maximum
requirements without relying on random perks. Losing supporting equipment can
make a weapon unusable until support is restored.

## Rarity and effects

| Rarity | Colour | Random perks |
| --- | --- | --- |
| Poor | Grey | 0 |
| Common | White | 0 |
| Uncommon | Green | 1 |
| Rare | Blue | 2 |
| Epic | Purple | 3 |
| Legendary | Orange | 2 plus an authored signature |

Perks are unique compatible selections from each definition's pool, with fixed
5-15 percent values. Reinforced Edge increases damage; Balanced Grip reduces
attack interval; Efficient Discharge reduces energy cost; Reinforced Plating
increases armour rating. Servo Assist and Articulated Joints add Strength and
Dexterity. Deep Capacitor, Rapid Recharge and Wideband Sensor change capacity,
recharge and the usable scan radius.

Legendary Echo Strike adds a pellet to ranged weapons or 25 percent sweep damage
to melee/spray. Reserve Core on non-weapons adds 20 capacity and 2 recharge.
Internal base effects: Processor +5 Dexterity; Capacitor Module +25 capacity and
+2 recharge; Servo Upgrade +5 Strength; Survey Sensor +600 scan range.

Equipment is recomputed, never accumulated on equip. Strength increases damage
(up to 30 percent); Dexterity improves cadence (up to 20 percent). Armour parts
contribute small ratings to a shared pool: mitigation is `rating / (rating + 100)`,
capped at 75 percent, not a full-body percentage per piece. Capacity/recharge/scan
range are bounded at 400, 30 per second and 4,000 units respectively.

## Physical instruction chips

The Processor remains an Accessory-slot item with its existing +5 Dexterity.
Its engineering mark determines program capacity independently of rarity:

| Mark | Stored rows |
| --- | --- |
| 1 | 2 |
| 2 | 3 |
| 3 | 4 |
| 4 | 6 |
| 5 | 8 |
| 6 | 10 |
| 7 | 12 |
| 8 | 16 |

A physical chip carries a mutable versioned program in its exact item payload.
Disabled rows still occupy storage. Moving, dropping or saving the chip must
preserve the program without changing its deterministic roll identity.

Rows have an enabled flag, condition, target, action and threshold. Supported
conditions are Always, Enemy Visible, Enemy in Range, Health Below, Energy Below,
Magazine Empty and Leader Distant. Actions are Attack, Reload, Supply, Follow and
Hold. Attacks select enemies; Reload/Supply/Hold target Self; Follow selects the
leader or nearest ally. Health/energy thresholds are 1-100 percent; leader distance
is 100-4,000 Unreal units. Invalid or over-capacity edits fail atomically.

Priority is top-to-bottom: the first matching actionable row wins, otherwise the
squad adapter uses its follow-leader fallback. Directly controlled and disabled
droids never select autonomous rows. The editor keeps a draft until Apply and
shows the actual server result. It scrolls for large programs and supports both
a Close button and P/Escape while its controls have keyboard focus.

## Code and persistence invariants

- `UItemCatalog::CreateDefault` exposes the native catalog to Blueprint. Definitions
  use the DataAsset pattern; authored replacements require deliberate catalog,
  validation and save compatibility wiring, not an ID-only table substitution.
- `RollItem` requires an explicit definition, nonnegative 63-bit seed, tier and
  rarity. `RollLoot` derives its private stream from the full level recipe,
  placement ID and item catalog fingerprint. It does not alter layout generation.
- `F_InventoryItem.Instance` carries catalog identity, deterministic item GUID,
  seed, tier, mark, perks, weapon mechanics and mutable ammunition. Version zero
  means legacy/unrolled, not permission to reroll on lookup or loading.
- Rolled items are nonstackable and amount one. Definition-ID queries remain valid
  for recipe/amount searches, but transfers, hotbar actions and tooltips use exact
  instances. Drop construction must not overwrite the supplied payload from a table.
- `UItemEquipmentComponent` owns campaign equipment or binds a
  `UCharacterInventoryComponent` prefix. Never bind a plain campaign bag as equipment.
  Inventory init/load/mutations and empty-slot lookup must dispatch virtually through
  base pointers, or unequip can place gear into empty anatomical slots. Native combat
  writes prefix ammunition back to that inventory.
- Rolled weapon equip disarms any retained legacy weapon actor. Rolled armour
  equip/unequip preserves anatomy; replacing it with real legacy equipment applies
  that equipment's mesh. Fully legacy stat calculations retain their original
  uncapped, per-item integer behavior.
- New checkpoints use schema 3 for all four droids, their bags, equipment, health,
  resources, cooldowns and physical programs. Schema 2 remains supported for exact
  single-droid itemisation migration. Player drops have reserved stable IDs and
  remain owned by their generated base.
- Verify schema-1 checksums against their original field projection before migration.
  Support the verified original editor/cooked entity-ID casing difference explicitly.
  Preserve legacy supplies and bag contents, granting starter equipment outside the
  bag. Unknown legacy definitions and changed catalogs fail without overwriting saves.
- Preserve the original schema property default (1): Unreal omitted that default
  in old binary saves. New snapshots explicitly set schema 3.
- Verify schema-1/schema-2 digests before migration; strip additive Program and
  squad fields from their original projections. Legacy supplies must clear rolled
  state before changing definition ID. Genuine old packaged saves are fixtures,
  not just newly serialized approximations of old schemas.
- Schema-2 checksum keys are lowercased and sorted recursively to remove editor/cooked
  FName casing/order differences. Text is invariant and numeric signed zero normalized.
- Restore never heals, refills ammunition, rerolls gear or triggers signatures.
  Ordinary energy recharge resumes on gameplay ticks.

## Validation and remaining work

Run Unreal automation with `Automation RunTests Adventure.Itemisation` for focused
checks or `Automation RunTests Adventure` for all itemisation/generator regressions.
Inspect results, not only the process exit code. The tests cover all definitions
and rarities, compatible perk budgets, catalog ordering, full recipe identity,
transfers/stacks/drops, prefix resources, exact weapon damage/range/cadence,
requirements, mitigation, recharge, save validation/migration and campaign continuity.

Build editor and standalone targets. Recook after reflected struct/class changes:
reusing stale unversioned cooked assets can cause serialization failures. Use the
explicit generated map and unique save slots for packaged startup/restore checks.

Standalone squad control and chips are implemented. Listen-server co-op and guest
profiles are approved implementation work, but not yet verified or enabled.

Deferred: final art, extensive rendered playtesting, shops, crafting, repair,
rerolls, manufacturers, new skill trees, per-limb destruction, remote camera/Anti-Grav
and comprehensive balancing.

Naming references:
- https://captive.atari.org/Tools/Weapons/Weapons.php
- https://captive.atari.org/Droids/DroidParts/DroidParts.php
