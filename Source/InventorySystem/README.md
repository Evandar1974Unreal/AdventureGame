# Itemisation baseline

See the [Equipment Authoring and Auto-Rig Guide](EQUIPMENT_AUTHORING.md) for rigid
armour fitting, skeletal equipment boundaries, base-definition expansion and
catalog/presentation acceptance. The opt-in equipment museum is described below.

## Scope

The version-4 native catalog contains 33 weapons, 273 armour definitions
(thirteen profiles across the existing 21 body slots), four internal devices, four backpacks
and sixteen battery/generator/portable-battery/fuel definitions (330 in total).
The expansion adds ten original weapon templates and Scout Shell, Security Plating
and Industrial Carapace armour sets, using existing combat mechanics.
Balance, perks and gameplay implementations are original prototype designs, not
copies of Captive's statistics or Borderlands' item generation.

The generated campaign is the playable integration point. Existing droid inventory,
container, hotbar and tooltip routes also preserve rolled items. The existing droid's
native equipment component reads its 26-slot equipment prefix; each campaign droid
has a separate 64-slot baseline bag, upgradeable to 128 slots, and equipment array, shown through the existing graphical
inventory/equipment/hotbar widgets. The four-droid status strip shows health, battery,
equipped weapon and current instruction or control state, refreshing five times per
second. With inventory open, click a panel to select that droid; a successful switch
closes inventory and any chest, invalidating stale interactions. During ordinary play
the strip does not intercept mouse input; F1-F4 remain available. Long text can be
clipped in narrow panels; hover over a panel while inventory is open for its full
status. Docking is not implemented. Drag payloads are bound to the selected droid and
exact source item; switching droids refreshes the view without reinitializing gear.

For a separate room-identity prototype, start the campaign map with an unused
`?CampaignSlot=MyRoomTest?FreshCampaign?GeneratorRoomPrototype`. It uses generator
version 2 and labels the entrance and generator control rooms on the HUD while the
controlled droid's upright capsule is fully within the room volume, not straddling a
doorway. Omit both fresh-start options when resuming that slot; its saved recipe retains
version 2. The ordinary campaign still starts with version 1. This is not a timed escape,
plantable explosive, playable save lock, final generator model or carrier return. The
countdown model and snapshot guard are tested together, but no gameplay action arms the
countdown; ordinary saves remain available under their existing conditions. When armed by
an automation fixture, living AI squad members prioritize following the controlled droid
instead of hold, rally or chip rules, without changing those settings. Hold and rally inputs
are suspended until the override ends, so they cannot interrupt a lift rider. Followers stage their
approaches when another droid is using a lift on their path, and reconsider the wait when
the leader changes or moves substantially. A headless real-frame campaign-map smoke verifies
a corridor crossing and three followers riding a lift in editor and a cooked standalone
package on one generated layout. Startup and restore wait for a walkable generated entrance;
a navigation timeout is reported and does not unlock play or saving. This remains dormant
foundation, not a playable evacuation; obstructed routes, opposite-direction traffic,
other layouts and rendered movement still need validation.

The campaign pawn uses BR_Frame01 with ABP_DroidTest and the 21 slot meshes referenced
by the authored ItemDataTable. This art mapping only controls appearance: item rolls,
stats, program data and catalog identity remain unchanged. The table maps one authored
MK1 visual per anatomical slot; the neck row uses a medium-pack mesh and still needs
rendered fit/material review. World pickups normally use prototype cube/white-icon
art; the opt-in Blueprint mode has a pistol presentation example described below.
Imported weapon packs, attachments, limb-specific damage and production icons are not integrated.

## Editable campaign Blueprint foundation

`/Game/Generated/Blueprints/BP_CampaignGameMode` selects Blueprint children for
its droid, enemy, pickup, control, charger, shop and chest. These inherit native
behaviour; the Game Mode uses its selected droid class for all four squad members
and its selected pickup class for generated loot, enemy drops, player drops and
checkpoint-restored drops. The original campaign map and its default Game Mode
are unchanged. To try the Blueprint mode in an editor game process, use a unique
slot and the map URL (Unreal asset paths use forward slashes):

```powershell
$UE = 'E:\EpicEngines\UE_5.7'
$Project = Join-Path (Get-Location).Path 'TestProject.uproject'
$Map = '/Game/Generated/CampaignEntry?game=/Game/Generated/Blueprints/BP_CampaignGameMode.BP_CampaignGameMode_C?CampaignSlot=MyBlueprintTest'
& "$UE\Engine\Binaries\Win64\UnrealEditor.exe" $Project $Map -game
```

Alternatively, duplicate the entry map and set the duplicate's World Settings
GameMode Override to `BP_CampaignGameMode`. Retain the generated navigation
configuration. Edit the selected Blueprint class defaults, not the native C++
class. Actor class selections must remain compatible subclasses; missing classes
are reported at startup. The Blueprint directory is explicitly cooked.

The droid Blueprint inherits the existing BR_Frame01/ABP_DroidTest setup.
`BP_CampaignEnemy` uses the existing medium robot skeletal mesh and generic
`ThirdPerson_AnimBP`; the native campaign enemy still uses its prototype sphere.
Blueprints can read enemy `Behaviour`, `Archetype` and `Health`. Generated actors
receive placement and archetype values after spawning, so do not assume those values
are final in Blueprint `BeginPlay`. Skeletal presentation is configured after the
native archetype and capsule; art does not change gameplay collision or clearance.

`BP_CampaignGameMode` references `DA_CampaignItemPresentation`, a sparse visual
mapping keyed by exact catalog definition ID. Its `Weapon.Pistol` example supplies
a pickup mesh and an equipped skeletal weapon attached at `hand_r`, with weapon-mesh
fire and reload sequences. Edit or add entries for pickup mesh, icon, slot-compatible
rigid armour, skeletal weapon, socket, relative transform and optional weapon action
sequences. Sequences must use the weapon mesh's skeleton; startup validation rejects
incompatible sequences, duplicate or unknown definitions. Missing fields retain
existing presentation. A missing weapon socket is logged and the weapon visual is
removed. Mapped icons affect the
campaign inventory, chest, power and hotbar displays; the text-only shop and equipment
museum do not use this override. Explicitly cook any art moved outside the cooked
Blueprint directory. Changing presentation does not alter rolled instances, catalog
fingerprints or save identity; gameplay catalog changes still require an explicit
fingerprint and save-compatibility decision.

For animation authoring, bind the equipment component's `OnAttackPerformed` and
`OnReloadPerformed` delegates in the droid Blueprint. These fire after successful
native actions for both player and AI droids. `OnDroidDamaged`, `OnEnemyDamaged`,
and `OnEnemyAttack` provide native damage and enemy windup/release notifications;
the attack Boolean distinguishes windup from release, not whether the attack hit.
These are local authority-side presentation hooks, not replicated animation events.
They do not apply damage or consume resources. Enemy death still hides the actor
immediately; no death montage is implemented.

The pistol example animates the weapon mesh on successful fire and reload and clears
that playback when the weapon is removed or its definition changes. It does not yet
animate the droid's body for those actions. The existing locomotion Animation Blueprints
and the new hooks do not constitute finished droid/enemy attack, reload, hit or death
animation graphs. The available droid combat sequences use a different skeleton asset
from both campaign robot meshes; they need a deliberate retarget and compatible graph
before use. Pistol grip/orientation and weapon motion, enemy scale, actual movement
animation and interactions require rendered human review; headless playback and
initialization are not visual acceptance. Multiplayer animation and authority remain
outside this standalone foundation.

## Equipment museum

Open `/Game/Generated/EquipmentMuseum` and play standalone. It builds one labelled
pedestal per base definition, sorted by stable ID (330 with the native catalog).
WASD/mouse use a flying inspection pawn; Space/Ctrl move up/down. Aim at a pedestal
within 650 units and press E to open its scrollable template/roll inspection.
E, Escape or Close returns
to movement. The museum has no loot pickup, shop or campaign-save mutation.

The panel separates baseline stats from a fixed-seed Common example at the base's
unlock tier and shows mesh/icon paths. Displays fit the pickup mesh to a pedestal;
current cube placeholders are not new finished weapon/armour art. For manually
authored bases, supply a validated UItemCatalog through a museum game-mode Blueprint
or launch with `-MuseumCatalog=/Game/Items/MyCatalog.MyCatalog`. This preview does
not install a custom catalog into campaign gameplay. Explicitly cook custom assets.

The `CreateEquipmentMuseum` editor commandlet creates the entry map and refuses to
overwrite an existing authored map. Development console command
`EquipmentMuseumSmoke` checks all pedestal identities and live inspection widgets.
Rendered art fitting and physical-pointer acceptance remain separate checks.

## Playing

Open `/Game/Generated/CampaignEntry` and play standalone. Existing default maps
are unchanged. Use `?CampaignSlot=MyCampaign` for a separate checkpoint pair.
To require a fresh campaign, start with `?CampaignSlot=MyNewCampaign?FreshCampaign`;
this requires an explicit unused slot and rejects existing checkpoints, manual saves
or autosaves without modifying them. Invalid startup options stop initialization rather
than starting or saving a fallback campaign. Omit `?FreshCampaign` when reopening the
campaign to resume it. This starts the current generated-base prototype, not the planned
carrier expedition.

| Input | Action |
| --- | --- |
| WASD / mouse | Move / look |
| E / Shift+E | Use pickup/terminal; connect socket to internal / selected portable battery |
| Left click | Attack; hold for automatic and spray weapons |
| R | Reload |
| V | Scan for the nearest enemy or pickup within sensor range |
| T | Aim at a nearby squadmate and transfer battery charge |
| F1-F4 | Switch the directly controlled droid |
| H / G | Toggle AI hold/follow / rally AI squadmates |
| P | Open or close the installed chip's real-time program editor |
| I | Show/hide graphical inventory and equipment |
| Mouse drag/drop | Move/swap bag items; equip/unequip to compatible slots |
| Right-click | Use or equip the selected slot item |
| 1-8 | Use transient hotbar entries |
| Up / Down | Select bag or equipment slot (keyboard fallback) |
| Enter | Equip selected bag item, or unequip selected equipment |
| C / Shift+C | Use selected supplies/fuel/portable battery; reverse portable transfer |
| X | Drop selected bag item with its exact rolls and ammunition |
| F5 / F9 | Checkpoint / restore |
| F6 / F7 / F8 | Cycle manual slot 1-10 / save / restore (standalone) |
| Page Up / Page Down | Cycle autosave slot 1-3 / restore it (standalone) |
| Home | Cycle autosave interval: 5, 10, 15, 30 minutes (standalone) |
| F10 | Open or close the real-time session and guest-profile panel |
| F11 / Escape | Open or close the standalone save browser |

F11 opens a real-time browser for all ten manual and three autosave slots. Select a
slot to see its mission, base and generation, or an error if it is unavailable. Save
or Restore requires pressing the corresponding button twice; selecting another slot
or refreshing cancels confirmation. If the selected autosave rotates between clicks,
review it and confirm again. Manual saves can be overwritten; autosave slots are
reserved for automatic rotation. Restoring immediately replaces the active checkpoint
and level after confirmation. The world does not pause while the browser is open.
Close inventory and other panels first. The browser remains available when the
controlled droid is disabled so that a previous save can be restored.

Manual slots start at 1 on launch; the HUD shows the selection. Cycling a slot reports
whether it is empty or shows its mission, base and generation; higher autosave
generations are newer. F7 replaces the selected manual slot immediately, and F8
restores it immediately. Each slot has its own
alternating verified files, is bound to the current campaign identity, and uses the
same safe-room and squad requirements as a checkpoint. Restoring a manual slot writes
a new active checkpoint before replacing the level, so the rollback survives restart.
Foreign and damaged files are rejected; changes to a manual slot after it was observed
in the current session are rejected too. Three separate autosave slots rotate by oldest
verified generation. The interval defaults to ten minutes of active play; Home changes
it persistently for standalone campaigns on this installation, independent of campaign
slots. Its two alternating settings files (`Adventure.Settings.Autosave.A.sav` and
`Adventure.Settings.Autosave.B.sav` in the platform's SaveGames directory) are validated
and read back after writing. Damaged, unsupported or externally changed settings are
reported and not overwritten; if loading fails, this session uses ten minutes and
interval changes remain disabled. Back up and resolve the reported settings files
before restarting. Settings detect external changes observed before a write, not
simultaneous writers.
Changing the interval retains elapsed active play since the last autosave. Unsafe
snapshots report an error and retry after 30 seconds; loading and paused time do not
advance the timer. Autosave restore also writes a new active checkpoint. Three ten-minute
saves offer an approximate, not guaranteed, 30-minute rewind. The slot number is a
storage position, not an age ranking.

The planned explosive escape save lock is not implemented. Physical mouse and rendered
browser usability require playtesting.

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
restore 25 health and reserve ammunition; physical campaign energy requires stored
battery charge and generator fuel. Legacy characters retain natural recharge and
supply energy refill. A guaranteed Knuckle-Duster starts a new campaign. Unequip the weapon for Fist
attacks, which never require ammunition or energy. Mandatory puzzles never depend
on random equipment.

On the existing droid, left click and R invoke the shared native combat component
for rolled weapons; legacy weapon behavior and existing map/UI assets remain in
place. In the campaign, the graphical adapter keeps 64-128 bag slots separate from 26
equipment slots for all four droids and uses the existing exact-item tooltip, drag,
right-click, drop and hotbar routes. The hotbar is transient per controller/droid and
is not included in saves. Generated chests use the existing container panel and
preserve exact item instances; see below. `Items.LastError` is available to Blueprint
presentation. This adapter is not a claim that the existing droid maps or all their
unrelated systems are complete.

## Generated chests

Standalone generated rooms with suitable clear wall space contain a prototype chest.
Each has 16 slots and starts with two independently rolled pieces of loot. Aim at a
chest and press E to open it alongside the selected droid's inventory. Drag between
container and bag to take or store items; close the container or inventory to leave.
The game continues in real time. Items retain their exact roll and mutable state.

Chest placement and loot use stable room/recipe identity, independent of the layout
stream. A room with no safe candidate has no chest. Chests belong to the current base:
save at a checkpoint to persist contents, and collect anything wanted before advancing
because old-base storage does not follow the squad. If any items remain, the exit warns
you and requires a second use within 10 seconds to confirm leaving them behind.
Schema-8 checkpoints save every slot and reject mismatched or duplicate identities.
Older schema-1-7 saves retain their original checksum projections and regenerate the
newly introduced chests on migration. Chest UI, stale-drag, equipment/backpack,
obstruction and save/restore regressions pass; a freshly cooked package was checked
with real container callbacks and a separate-process restore. All 36 Adventure tests
pass. These checks do not replace physical-pointer or art review.
Chest meshes are placeholders; multiplayer chest access is not implemented.

## Enemies, gold and dungeon shops

Each enemy placement selects a fixed archetype by stable placement ID. Large enemies
must pass structural clearance validation; they are never silently replaced by smaller
ones. All four types currently use prototype art.

| Type | Capsule radius / half-height | Health | Behavior |
| --- | --- | --- | --- |
| Small | 24 / 64 | 25 | Mobile melee |
| Human-sized | 34 / 88 | 45 | Mobile ranged sentinel |
| Large | 55 / 110 | 75 | Stationary room guard; 0.8-second attack warning |
| Boss | 70 / 130 | 100 | Stationary room guard; 1.2-second attack warning |

AI uses sight, nearest living squad member with a stable tie break, a home leash,
patrol/engage/search/return states and rate-limited path requests. A red `!` telegraphs
large/boss attacks; leaving range or breaking sight before impact avoids damage.
Recovery prevents immediate repeat attacks. Large/boss navigation through droid
corridors and lifts, hearing investigation and complex boss phases are not implemented.

A lethal hit credits the shared squad gold wallet and creates one exact rolled gear
pickup. Rewards are deterministic from recipe/placement identity, persisted for living
enemies, and granted only once. Failed reward creation reports an error and preserves
enemy health. Dead-enemy and consumed-pickup state survive checkpoints.

Every new base has an equipment shop in its entrance room. Aim at the terminal and
press E; the inventory shows the shared gold balance. Use Previous/Next stock and
Buy / buy back, or Previous/Next bag slot and Sell. Escape or Close dismisses the shop.
The world continues running while trading.

- Eight finite stock entries include a Knuckle-Duster, compatible fuel, battery and
  backpack models, plus four deterministic equipment rolls.
- Buy price is `50 + clamp(Tier, 1, 64) * 10 + Quality * 20`, where Quality is the
  zero-based rarity enum. Sale and buyback prices are half the buy price, rounded down.
  Stored energy, fuel and ammunition do not inflate prices.
- Sell only valid rolled, droppable items from the live droid's bag; unequip first.
  Transactions validate exact identity, range/line of sight, funds, bag space and
  ownership before mutation. Failed purchases/sales preserve both sides.
- Sold instances enter exact buyback stock, capped at 128 total stock entries.
  Reopening or restoring does not reroll stock. Advancing to a genuinely new base
  creates its new stock; old buyback entries do not travel between bases.
- F5 checkpoints wallet, stock/buyback, all droids and exact pending enemy rewards
  together. Trades are not automatically saved after every purchase.

Schema-8 snapshots preserve this economy, chest contents and physical-power state.
Schemas 1-7 remain readable after their original checksums are verified. Multiplayer
trading, health/ammunition shop packs, crafting, repair and balance tuning are deferred.

## Backpacks

Each droid retains its existing 64-slot bag without an upgrade. Equip a rolled
backpack in the existing Misc/backpack UI slot (index 25), using drag/drop or
right-click. That slot is shared with the Survey Sensor: equipping either replaces
the other, without renumbering legacy equipment or adding an anatomical slot.

| Item | Bag slots | Unlock loot tier |
| --- | --- | --- |
| Backpack MK1 | 80 | 1 |
| Backpack MK2 | 96 | 9 |
| Backpack MK3 | 112 | 17 |
| Backpack MK4 | 128 | 25 |

Backpacks are native rolled loot items with exact identities, rarity and perks.
The MK name identifies the capacity model; rolled engineering mark and rarity do
not change slot count. Inventory grids, hotbars and keyboard actions use the selected
droid's actual capacity. Swapping/removing a pack is atomic: every slot that would
be removed must be empty after the item exchange. Move items out of those slots
first; packs are never compacted, discarded or silently unequipped. Removing the
upgrade returns to 64 slots. Checkpoints retain each droid's pack and full bag.

The item catalog is explicitly version 4 (330 definitions). Separate version-1,
version-2 and version-3 constructors preserve the original 237-, 241- and
257-definition projections. Old rolls are validated against their matching projection
without changing identity, ammunition or checksum. New loot uses the version-4
stream. Layout recipes/catalogs are unchanged. Unknown or independently modified
catalog hashes remain rejected.
Backpacks and power items currently use prototype cube/white-icon pickup art.

## Physical droid power

Battery and power-cell/generator slots sit beside the torso armour slot; they do not
reuse the 26 legacy equipment indices or the Misc/backpack slot. The internal battery
is the physical store used by shared combat and movement. Portable batteries retain
charge while carried in any bag slot; fuel cells retain their unspent fuel.

| Model | Battery / portable capacity | Generator fuel capacity | Generator energy/sec | Unlock tier |
| --- | --- | --- | --- | --- |
| MK1 | 100 | 100 | 5 | 1 |
| MK2 | 200 | 200 | 10 | 9 |
| MK3 | 300 | 300 | 15 | 17 |
| MK4 | 400 | 400 | 20 | 25 |

Fuel cells hold 100/200/300/400 units respectively. Model sets capacity/output;
rolled engineering mark and rarity remain separate. Newly rolled batteries are
charged; generators are unfuelled. Fresh campaign droids start with their existing
energy and 100 generator fuel. Migration preserves old energy without granting fuel.

- Drag/drop between the bag and dedicated torso slots equips, swaps or removes
  batteries/generators atomically; incompatible or unavailable destinations retain
  both items and report an error. Right-click or Enter equips a bag battery/generator.
- Right-click/C on a fuel cell loads available generator capacity. An empty generator
  also automatically loads the first nonempty fuel cell when its battery needs charge.
  A full battery burns no fuel. Conversion is one fuel per energy, bounded by output.
- Right-click/C on a portable battery transfers into the installed internal battery.
  Shift-right-click/Shift-C charges the portable battery in reverse. Empty/full stores
  report failure; transfers never create free energy. Spent physical items remain.
- In standalone, aim at a living squadmate within 250 units and press T to transfer
  up to 25 energy from the controlled droid's installed battery to theirs. Both need
  valid distinct batteries and a clear path; empty/full stores and transfers that
  cannot be represented without charge loss or creation are rejected. The transfer
  can be smaller than the available amount when necessary for exact conservation.
  Inventory and chip editing must be closed. This does not yet implement zero-power shutdown.
- There is no idle drain. Walking costs distance times `(0.001 + 0.0001 * equipped
  anatomical parts)`. Energy weapons consume this same store; ammunition weapons keep
  their existing rules. No battery or zero charge permits reduced 150-speed walking
  instead of normal 400-speed movement; powered shots still require their energy.
- Supply packs restore health/reserve ammunition, not physical battery charge. Legacy
  noncampaign characters retain original recharge and supply behavior.
- Schema-8 checkpoints retain each droid's exact battery/generator arrays and bag
  charge/fuel. Old schema-1-7 digests are verified using their original field projection
  before explicit migration. No reroll or refill occurs on equip, drop or restore.

### Charging consoles and wall sockets

Every standalone generated room has one stable-ID charging point: even room IDs use
a dedicated console with a socket; odd IDs use a small wall socket near the floor.
Consoles supply 20 energy/s; wall sockets supply 5 energy/s. Both are reusable mains
sources with no consumable station reserve. They respect the room's existing circuit
flags and do not grant puzzle progress. Wall placement avoids door openings; consoles
stand on the floor, and wall socket centres are 22 units above it. Current geometry
and two-hole socket labels are original prototype art, not final imported assets.

Aim at the point and press E to connect/disconnect the installed internal battery.
Shift+E charges the selected portable battery in the bag. Remain within 250 units
with clear line of sight. Full charge, changing the exact connected battery, leaving
range, obstruction, possession changes or death disconnects. Only one point can
connect to a droid at once. Internal mains takes priority and preserves generator
fuel; portable mains charging leaves the generator available for the internal battery.
The HUD shows connection state. Save/restore retains charge, not the transient cable
connection; reconnect manually after restoring. Sources never provide fuel or ammo.

### Power plants and active plugins

The existing four generator definitions present four power-plant types: Fuel,
Micro-turbine, Fusion and Plasma, with 5/10/15/20 energy/s output respectively.
These are prototype output classes using the same existing fuel cells; differing
technology-specific fuel requirements are not implemented. Type labels are
presentation-only, so catalog hashes, roll identities and old saves remain intact.

Sensor scans cost 2 energy plus 0.5 for each installed internal device/plugin in
slots 22-25, excluding backpacks. Failed scans report insufficient power before
revealing targets. Energy weapons add that plugin surcharge to their existing shot
cost; ammunition-only weapons keep their costs. Movement adds 0.0001 per installed
plugin per distance unit to the existing body-part cost. No passive idle drain or
new AI-only damage/resource system is introduced; legacy scans remain unchanged.

Charging-point tests and fresh packaged reflected callbacks cover both generated
variants, exact internal/portable output, progression/reach limits, target/possession
changes and generator fuel priority. All 29 Adventure tests pass; separate-process
packaged checkpoint restore retains exact charge. Physical-pointer and final visual
acceptance, limb-specific combat power rules, technology-specific fuels and final
balance remain deferred. Multiplayer remains paused.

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
range are bounded at 400, 30 per second and 4,000 units respectively in rolled legacy
mode. In physical campaign mode the installed battery model sets capacity, the
installed generator sets fuel/output, and old equipment capacity/recharge bonuses
never refill or enlarge physical stores. Strength, Dexterity, armour and scan effects
remain shared. Power-model capacities/output are fixed prototype values.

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
  The separately versioned canonical demolition-charge definition and source stream
  do not add candidates to the existing equipment catalog. An internal preflight checks
  the exact source, timer, room and clear floor without mutating state. A private,
  test-only planting transaction consumes the exact item, creates a level-owned
  placeholder and arms a countdown that advances with game time; verified restore clears
  the planted state and actor. Focused automation and isolated real-frame editor and cooked
  smokes verify this foundation; the packaged run retains the existing `CQTest.TestGameInstance`
  load error and fallback. A private entrance-presence assessment reports exact droid IDs
  whose upright capsules fit wholly in the entrance, including disabled droids. On expiry,
  the internal test flow freezes that presence, the full ordered squad roster and the
  controlled droid's identity and health, reports invalid state and clears the capture on
  verified restore. A fresh cooked real-frame smoke verifies this and the countdown text
  states, and a packaged schema-9 write/restore retains the exact charge. A provisional
  assessment lists droids outside the entrance and identifies a controlled droid outside or
  disabled as requiring restore. A separate private loss-free evacuation preflight checks
  the objective, controlled droid, all four entrance capsules and clear lift transfers.
  A private test-only staging helper builds the next approved base within the same mission
  and validates an in-memory checkpoint; it rechecks readiness and cleans up on failure.
  A private loss-free transaction can verify and write that checkpoint, commit the candidate,
  and restore the squad after navigation is ready. Editor automation and separate-process
  cooked write/restore smokes cover the transaction, including identity and zero health for
  a disabled droid already at the entrance; carrying is not implemented. The packaged
  `CQTest.TestGameInstance` fallback remains. This direct next-base transition is a placeholder
  rather than a carrier return, and base 11 is unsupported. The private transaction writes and
  verifies a versioned, checksummed `.EvacuationPending` intent binding the campaign and exact
  previous and destination checkpoint identities. The current build refuses startup and checkpoint
  operations while that marker remains. Read-only inspection reports whether each file matches;
  it never selects or changes a checkpoint. A private test-only staging check reconstructs either
  matching checkpoint using the normal restore pipeline, destroys its candidate and rechecks file
  identities. Inspection rechecks the intent, and staging rejects a different valid marker substituted
  after inspection. These checks are not atomic against simultaneous external writes. It does not
  verify navigation or commit recovery. Unknown or damaged markers remain blocked. Editor tests
  cover injected failures, mismatched records, candidate cleanup and changes around staging. A fresh
  cooked package passed normal write/restore, injected read-back failure, candidate staging and
  separate-process inspection after the intent-race change. Preserve all files because automatic recovery
  is not implemented. Older builds do not recognize the marker, external marker deletion can defeat
  the guard, and filesystem crash durability is unverified. These limitations must be resolved before
  player-facing use. Losses
  and recovery are unimplemented,
  and outside is not yet a final definition of separation. The prototype HUD is not visually
  playtested. Charges are not stocked or usable by gameplay; player-facing planting and escape
  remain unimplemented.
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
  equip/unequip preserves the anatomy; the campaign presentation maps the equipped
  anatomical slot to authored ItemDataTable mesh art without changing rolled stats.
  Replacing gear with real legacy equipment still applies its mesh. Fully legacy stat
  calculations retain their original uncapped, per-item integer behavior.
- New campaign checkpoints without demolition charges use schema 8 for all four droids,
  their bags, equipment, health, resources, cooldowns, programs, exact battery charge/fuel,
  shared gold, shop stock/buyback, chest slots and living enemies' exact pending gear rewards.
  A snapshot containing a demolition charge uses schema 9; schema 8 rejects that new item,
  and older binaries reject schema 9. Schemas 1-8 remain supported with their existing
  checksum projections. Player/enemy drops have reserved stable IDs and remain owned by
  their generated base. Existing droid-profile versions reject demolition charges;
  remove them before exporting a droid or returning a guest. A future profile format
  must deliberately version and validate this item before allowing those transfers.
- Verify schema-1 checksums against their original field projection before migration.
  Support the verified original editor/cooked entity-ID casing difference explicitly.
  Preserve legacy supplies and bag contents, granting starter equipment outside the
  bag. Unknown legacy definitions and changed catalogs fail without overwriting saves.
- Preserve the original schema property default (1): Unreal omitted that default
  in old binary saves. Snapshots explicitly set schema 8 or, for demolition-charge
  content, schema 9; legacy checksum projections exclude chest fields for schema-1-7
  and wallet/shop fields for schema-1-6.
- Verify schema-1/schema-2 digests before migration; strip additive Program and
  squad fields from their original projections. Legacy supplies must clear rolled
  state before changing definition ID. Genuine old packaged saves are fixtures,
  not just newly serialized approximations of old schemas.
- Schema-2 checksum keys are lowercased and sorted recursively to remove editor/cooked
  FName casing/order differences. Text is invariant and numeric signed zero normalized.
- Restore never heals, refills ammunition, rerolls gear or triggers signatures.
  Subsequent physical charging consumes retained fuel on ordinary gameplay ticks;
  legacy noncampaign characters retain their previous recharge behavior.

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

Standalone squad control, chips and the graphical inventory/frame adapter are
implemented. The development `SquadSmoke` opens the live campaign inventory and
invokes the real slot drop callbacks with synthetic drag events; it checks exact-item
moves, equipment, hotbar, materials and campaign snapshot serialization. Packaged
startup and checkpoint restore have also passed in a freshly cooked Development
package of the generated map. This is not a physical-pointer or visual fit acceptance
test. Backpack acceptance additionally passes all 26 Adventure tests and a separate
packaged launch restoring a UI-equipped 128-slot pack and its exact last-slot supply
from disk. For opt-in disk verification, add `-BackpackCheckpointSmoke` to a
`?SquadSmoke` launch with a unique `?CampaignSlot=BackpackAcceptance_...` slot.
This test flag refuses other slot prefixes; clean only its exact test-owned saves.
Power and charging-point acceptance pass all 29 Adventure tests, editor/standalone
builds and a fresh cook/package. Real UMG callbacks cover battery/generator equip/unequip,
rejected destinations, portable transfers and fuel charging. Reflected interactions
exercise both generated consoles and wall sockets for internal and portable mains
charging. Separate packaged processes retain exact battery energy, portable charge
and generator fuel from disk.
Use `-PowerCheckpointSmoke` with `?SquadSmoke` and a unique
`?CampaignSlot=PowerAcceptance_...` for this opt-in disk check; other prefixes are
refused. Clean only its exact test-owned saves. This is not physical-pointer or pixel
acceptance. The package reports the pre-existing unavailable `CQTest.TestGameInstance`
configuration and falls back to `UGameInstance`; that configuration was not changed.
Unreal compiler builds pass; engine-header IntelliSense diagnostics are not compiler errors.
Listen-server work is paused and is not part of this milestone.

The current economy/museum milestone passes all 35 Adventure tests, editor/standalone
builds and a freshly cooked package of both opt-in maps. Campaign tests cover exact
shop transactions, gold/death rewards, persistence and real AI sight/range/windup/dodge
behavior. Separate packaged `-EconomySmoke=write` / `restore` launches use a unique
`?CampaignSlot=EconomyAcceptance_...`, invoke real shop button callbacks and verify
gold, exact buyback and chest slots from a schema-8 checkpoint on disk. Clean only
those exact test-owned saves.
The packaged museum verifies all 330 live inspections and aimed first/last interactions;
its catalog fingerprint matches the editor. These smokes are not physical-pointer,
pixel-level art, long-session balance or multiplayer acceptance.

Deferred: final art, extensive rendered playtesting, crafting, repair,
rerolls, manufacturers, new skill trees, per-limb destruction, remote camera/Anti-Grav
and comprehensive balancing.

Naming references:
- https://captive.atari.org/Tools/Weapons/Weapons.php
- https://captive.atari.org/Droids/DroidParts/DroidParts.php
