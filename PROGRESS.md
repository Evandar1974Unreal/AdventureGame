# AdventureGame - Project Progress

Last updated: 2026-12-27

## Purpose

Use this document as the project baseline and handover record. It separates
implemented and verified work from proposed future work. Update it when a
milestone is completed, a decision changes, or a limitation is discovered.

This baseline covers the generated campaign and its itemisation integration.
The existing droid inventory, containers and tooltips have focused exact-item
integration, not a project-wide audit. Other existing systems are not implicitly
release-ready.

The [Modular 3D Tileset Authoring Guide](Source/LevelGenerator/TILESET_AUTHORING.md)
documents the current kit contract, catalog workflow and acceptance checks. It is
an authoring reference, not approval for a generator redesign or completed art pass.

The [Equipment Authoring and Auto-Rig Guide](Source/InventorySystem/EQUIPMENT_AUTHORING.md)
covers droid mounts, rigid versus skinned equipment and the implemented base-item batch.
The guide itself is an authoring reference, not an automatic rigging tool; catalog,
enemy/economy and museum implementations are recorded below.

The [Asset Production Roadmap](ASSET_PRODUCTION_ROADMAP.md) proposes a prioritized
asset inventory and acceptance path for a first complete campaign art pass.

## Project direction

Build a Captive-inspired sci-fi adventure with newly generated modular 3D bases,
exploration, combat, loot, objectives, and progression puzzles.

- Standalone gameplay first; multiplayer work is paused and out of scope for the current milestone.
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

Four-droid third-person squad, physical priority-rule chips, native editor,
graphical campaign inventory adapter, upgradeable backpacks, physical batteries and
fuel-consuming power plants, torso power slots, charging consoles and low wall sockets,
four-droid health/energy status strip and skeletal presentation are implemented.
Four enemy archetypes, sight-based AI and attack telegraphs, exact death loot, shared
gold, entrance shops, generated storage chests and a 330-template equipment museum
are also implemented. The previous economy/museum milestone passed editor/standalone
builds, all 35 automation tests, live UMG callbacks and freshly
cooked packaged startup/restore pass. Editor/cooked item catalog fingerprints match.
Physical mouse interaction and visual armour/power-slot fit still need human acceptance.
Multiplayer is paused and out of scope.

This is a functional foundation, not a finished game or a complete art pass.

## Versioned room-identity prototype

An isolated `?CampaignSlot=MyRoomTest?FreshCampaign?GeneratorRoomPrototype` campaign
uses generator version 2. It identifies room 0 as the entrance and room 3, containing
the existing power-source control, as the generator control room; the HUD labels both.
Resume by omitting the fresh-start options. The saved version follows restores and
mission approvals. Room labels require the controlled droid's entire upright capsule to
fit inside the room, including floor, ceiling and doorway edges. Default campaigns still
use version 1, whose canonical records are unchanged. This is a prototype identity only:
reactor art, explosive placement, countdown, squad escape, consequences, save lock and
carrier return are not implemented.

Editor and standalone Development builds passed. Eight `Adventure.LevelGenerator`
and nine `Adventure.Campaign` automation tests passed, including version-2 room,
capsule-boundary and checkpoint checks. Each version passed a 91-mission / 1,001-base validation and asset
audit; all version-1 recipes and hashes matched the existing acceptance manifest. A
fresh standalone package wrote and restored a version-2 manual checkpoint, then restored
it in a separate process with matching layout hash, room roles, capsule boundaries,
droid, battery and wallet. The headless check did not validate rendered labels, physical
controls or final art.

The countdown state model tests the 30-120 second range, irreversible arming, save
eligibility, exact expiry and invalid elapsed time. Campaign snapshot creation now
rejects saves while the model is armed or detonated; automatic scheduling pauses,
normal base advancement is blocked, and a verified checkpoint restore clears the
lock. All ten `Adventure.Campaign` tests passed, including a campaign fixture that
exercises manual, automatic, browser and active checkpoint paths, failed restore and
recovery. A fresh standalone package also tested armed save rejection and recovery in
separate processes over real frames; the expected rejection messages were logged.
An armed countdown also gives living standalone squad AI a temporary follow-leader
override ahead of hold, rally and chip instructions. It preserves those settings and
retargets after possession changes; it reports a missing leader or failed navigation.
Hold and rally inputs are explicitly suspended while armed, so they cannot cancel a
rider's lift ticket or modify stored orders. A real-frame editor smoke issued both
commands during a physical lift ride and verified its paused path and subsequent arrival.
This override is currently reachable only from automation fixtures. No gameplay action
can arm the model: explosive inventory, placement, timer tick, HUD, escape boundary,
real-frame evacuation and consequences still need end-to-end implementation. This
dormant foundation does not change ordinary play. The generated shell now refreshes
its instance bounds before creating navigation bounds, and the custom navigation data
is configured for dynamic generation after config initialization. Editor and standalone
Development builds passed. A real-frame headless smoke on the campaign entry map, in
both editor and a fresh cooked standalone package, projected the leader and follower
onto generated navigation and observed a held follower move at least 150 units toward
the leader without a forced navigation rebuild. Campaign startup and restore now wait
for dynamic registered navigation and a projected walkable entrance floor rather than
only an allocated nav actor. A timeout is reported without enabling play or saving;
readiness can recover when a floor becomes available. The persistence fixture checks
missing-floor timeout and recovery. Runtime geometry automation checks shell and
navigation bounds and dynamic configuration. Lift passengers now pause their exact
navigation request during manual boarding, ride and exit; cancelling a ticket cannot
resume a newer request, and the platform remains their physical base. In both editor and
a fresh cooked standalone package, an armed-fixture follower crossed an ungated corridor
and rode a lift to the leader over real frames; the smoke checked the platform base and
paused path during travel. For the armed standalone override, followers reserve a lift
already on their current path and stage competing approaches; a stale owner, changed
leader or substantially moved leader releases the wait. The physical queue and squad
instruction fixtures passed. All 42 `Adventure` tests passed before the final leader-movement
invalidation change; its focused instruction regression passed afterward. A real-frame
smoke on the same generated layout passed with three followers riding the lift and
reaching the leader in both editor and a newly cooked standalone package. It observes
approach staging or a lift queue, and checks each rider's platform base and paused path.
The packaged run also reported the existing unavailable `CQTest.TestGameInstance` fallback.
These checks do not verify rendered movement, obstructed routes, opposite-direction
traffic, every generated layout or the complete escape flow.

A demolition-charge item foundation now has a separate canonical definition and
source stream; it does not add a candidate to the version-4 equipment catalog or
change existing equipment loot. Exact charges do not stack and their identity is
validated against their recorded seed. A snapshot containing one explicitly uses
schema 9; schema-8 and older projections remain unchanged, and schema 8 rejects the
new item. Editor automation checked the charge, source determinism, forged identity,
checkpoint validation, snapshot stamping and exact shop/chest transactions. All 44
`Adventure` tests passed after the profile-boundary and startup-guard changes; focused
startup tests passed after the final tick guard. The chest test also checked that
graphical, keyboard and hotbar use cannot consume the not-yet-usable charge. Editor
and standalone Development builds passed. Isolated
editor and fresh cooked standalone processes wrote and restored the same schema-9 item
and produced matching charge and equipment catalog fingerprints.
Older binaries cannot read schema 9. Existing droid-profile versions do not support
charges: remove them before exporting or returning a guest. Rejected transfers preserve
the droid and do not stage a profile. An internal placement preflight checks standalone
control, exact charge, timer, generator-room containment and a clear floor footprint.
A private test-only transaction consumes the exact charge, creates a level-owned
placeholder and arms the countdown; rejected requests retain the item and state, and a
verified checkpoint restore clears the planted record and actor. The campaign persistence
and countdown tests passed, and isolated editor and fresh cooked-package smokes verified
the private planted countdown advances over real game frames. The cooked run still logs
the existing `CQTest.TestGameInstance` fallback. A private, non-mutating entrance
assessment identifies exact droid IDs whose upright capsules fit wholly inside the
entrance; it includes disabled droids and rejects invalid identities without changing
its output. On expiry, the test-only flow captures those identities, the full squad
roster in slot order and the controlled droid's identity and health; invalid state is
reported and checkpoint restore clears the capture. Focused automation and a fresh cooked
real-frame smoke verified expiry, capture and countdown text states; a separate packaged
schema-9 checkpoint write and restore retained the exact charge. The private assessment
also lists droids outside the entrance in squad order and marks a controlled droid outside
or disabled as requiring restore. All 12 `Adventure.Campaign` editor tests passed, including
assessment validation and failed/successful restore; a fresh cooked real-frame expiry smoke
verified the controlled-droid assessment. A private, read-only loss-free evacuation
preflight requires the completed objective, a living controlled droid, all four droids
fully inside the entrance and no active lift transfers or lift bases. A private staging
helper builds and populates the next approved base in the same mission and validates an
in-memory checkpoint without writing it, advancing the level or unlocking saves. It rechecks
readiness, destroys failed candidates and preserves the live save generation. A private,
test-only loss-free transaction stages and verifies that checkpoint, commits the next base,
and restores the squad after navigation is ready; failed writes keep the current base and
save lock. This direct next-base transition is a placeholder, not the carrier return journey,
and base 11 is unsupported. Editor automation covers staging, exact item identity, injected
failures and successful commit. All 12 campaign tests plus normal runtime advancement and
squad continuity passed. Both Development targets built, and a fresh cooked package passed
separate-process checkpoint write and restore smokes. The focused editor test and packaged
smokes also verified that a disabled droid already at the entrance retains its identity and
zero health; they do not implement carrying. The existing `CQTest.TestGameInstance` fallback
remains. The private transaction now writes and verifies an evacuation intent marker before
writing the destination checkpoint. If checkpoint read-back fails, the current build retains
that marker and refuses startup or checkpoint operations rather than accepting an ambiguous
newer file. Editor tests inject that failure, check marker-only startup and verify a replaced
marker is preserved; all 13 campaign regressions plus normal runtime advancement and squad
continuity passed before the final marker recheck, and both focused tests passed afterward.
The marker is now a versioned, checksummed intent binding the campaign and exact previous and
proposed checkpoint identities. A read-only inspection distinguishes missing or mismatched
files without selecting either checkpoint; older or damaged markers remain blocked. Focused
editor tests cover invalid intent, changed and missing destination, and output preservation.
A private test-only check now stages either exact checkpoint through the same recipe approval,
actor population, entity restoration and migration checks as ordinary loading, destroys the
candidate and rechecks file identities without selecting or changing a save. Inspection now
rechecks the marker and staging requires the same intent observed by inspection; the focused
persistence test rejects a different valid marker substituted between those steps. This does
not provide atomic filesystem transactions or prevent simultaneous external writes. Editor
tests also verify both candidates, unchanged live state, cleanup after entity restoration
failure, and rejection of content-incompatible or externally changed records. All 13 campaign
tests plus normal runtime advancement and squad continuity passed after the latest intent-race
change, along with both Development builds. A fresh cooked package passed normal write/restore,
injected read-back failure, staging both candidates and separate-process inspection after the
change. The existing packaged `CQTest.TestGameInstance` fallback remains. The staging check
is not a recovery command and does not verify navigation or commit a selection. Automatic
recovery is not implemented; preserve all files if this error occurs. Older builds do not
recognize the marker, external marker deletion can defeat this guard, and filesystem crash
durability has not been established.
These limitations must be resolved before player-facing use. Outside is not
yet a final loss decision, and loss and
recovery are not implemented. The prototype HUD has not been visually playtested. Charges are
not stocked, obtainable or usable in ordinary gameplay; player-facing planting and consequences
remain unimplemented.

## Fresh-start campaign guard

The existing opt-in campaign accepts `?CampaignSlot=MyNewCampaign?FreshCampaign`
to require an explicit unused campaign slot. It rejects existing checkpoint, manual
save and autosave files instead of loading or replacing them; omit `?FreshCampaign`
to resume normally. This starts the existing base prototype, not the planned carrier/wilderness expedition.
Editor and standalone Development builds passed. Seven `Adventure.Campaign` tests
passed, including fresh-slot validation and the persistence loop; a separate startup
conflict test also passed, verifying a checkpoint appearing before play is preserved.
An initialization-error guard also prevents invalid startup options from constructing a
level or writing a fallback checkpoint; its isolated editor regression and a fresh cooked
package reproduction passed. The package still logs the pre-existing missing
`CQTest.TestGameInstance` fallback. A separate standalone package passed isolated
checkpoint write and separate-process restore. No rendered playtest was performed.

## Standalone manual save slots

The existing base campaign has ten campaign-bound manual slots. F6 cycles the slot,
F7 immediately saves it and F8 immediately restores it; F5/F9 retain their existing
checkpoint behavior. Manual slots use alternating validated generations and the
existing safe-room snapshot. A manual restore builds a candidate and writes a new
active checkpoint before committing the replacement level. Foreign and damaged
saves are rejected, as are changes to slots already observed in the session. The
planned explosive escape save lock is not implemented.

Editor and standalone Development builds passed. All eight `Adventure.Campaign`
tests passed, including manual overwrite, invalid/foreign/corrupt-slot rejection and
verified active rollback. A freshly packaged standalone game saved and restored a
manual slot over real engine frames; a separate process restored the resulting active
checkpoint with the same droid and battery identities and wallet. The smoke did not
exercise physical key input or rendered UI. The package retained the existing CQTest
GameInstance warning and fallback.

## Standalone save browser

F11 opens a native real-time browser for ten manual and three autosave slots. It
shows selection metadata and requires two matching button presses before saving
or restoring; selection changes, refreshes and autosave rotation invalidate a pending
confirmation. Autosaves cannot be manually overwritten. The browser remains available
when the controlled droid is disabled and closes on possession changes. Existing
quick-key actions remain immediate; the explosive escape save lock is not implemented.

Editor and standalone Development builds passed. Campaign automation exercised the
widget tree and real button callbacks, slot selection, confirmation, manual save and
restore, and rotation during confirmation. A freshly packaged standalone game used the
browser callbacks to save and restore, then recovered the restored checkpoint in a
separate process with matching squad and battery identities and wallet. This did not
verify rendered layout or physical mouse input. The existing CQTest fallback was logged.

## Standalone rotating autosaves

Three campaign-bound autosave slots rotate by oldest verified generation. The default
interval is ten minutes of active play; Home cycles 5/10/15/30 minutes. The selected
interval persists separately from campaign saves across standalone sessions using
alternating validated settings files. Damaged or externally changed settings are
reported and not overwritten; a load failure uses ten minutes for that session and
disables interval changes. Page Up cycles the selected slot and Page Down immediately
restores it to a new active checkpoint. Unsafe saves report an error and retry after
30 seconds; loading and paused time do not advance the timer. Slot numbers are not
age rankings, and no explosive escape save lock exists. Cycling a slot
reports whether it is empty or its mission, base and generation; higher autosave
generations are newer.

Editor and standalone Development builds and all nine `Adventure.Campaign` tests
passed. Tests cover interval persistence, startup, invalid/corrupt settings, external
changes and sequence exhaustion, alongside the ten-minute threshold, unsafe retry,
four-save rotation and slot bounds. A fresh standalone package rotated saves and
restored the resulting active checkpoint in a separate process, including squad,
battery identity and wallet. A later fresh package wrote a 15-minute interval to
isolated settings and restored it with the checkpoint in a separate process. No physical
input or rendered UI acceptance was performed; the existing CQTest fallback was logged.

## Squad status readout

The existing four-droid strip now shows each droid's equipped weapon and current
instruction or control state as well as health and battery. Disabled, idle and
unavailable droids are distinguished. With inventory open, its panels select droids
through the existing possession checks; switching closes inventory and any chest.
The strip does not intercept mouse input during ordinary play. Long labels can clip
on narrow screens, but their full text is available on hover with inventory open;
docking and module controls are not yet implemented. The existing text HUD has been
moved below the strip.

Editor and standalone Development builds passed. Eight `Adventure.Campaign` tests
passed, and the final UI test additionally covers selection, tooltip text, disabled
and unavailable states, and invalidating an open chest drag on switching. A freshly
packaged standalone game passed headless startup, chest/shop callbacks and checkpoint
write and separate-process restore; this did not exercise a physical panel click.
The updated strip still requires rendered usability and resolution testing.

## Prototype squad battery transfer

In standalone, the controlled droid can aim at a living squadmate within 250 units
and press T to transfer up to 25 energy between distinct installed batteries. The
interaction validates squad membership, clear reach and both exact battery instances;
invalid, empty, full or unsafe-to-represent transfers are rejected without mutation.
When rounding prevents the requested amount, bounded smaller attempts preserve exact
charge rather than rejecting immediately. Battery identities and charge remain in
checkpoint state. The prototype still allows reduced movement at zero power; shutdown
and the full GDD recovery system are not yet implemented.

Editor and standalone Development builds passed. The three `Adventure.DroidPower`
tests and all eight `Adventure.Campaign` tests passed, including input aiming,
obstruction, invalid requests and a serialized transfer round-trip. The later fractional
transfer retry passed targeted physical-power and aimed-input tests. A newly packaged standalone
campaign passed headless fresh startup and checkpoint write and separate-process
restore using the economy smoke; this did not exercise recharge in the packaged game.
The package logged the existing unavailable CQTest GameInstance and used its fallback.
Rendered aiming and physical input remain unverified.

## Editable campaign Blueprint foundation

- An opt-in Blueprint Game Mode and children for droids, enemies, pickups,
  controls, chargers, shops and chests are available under `/Game/Generated/Blueprints`.
  The existing entry map remains unchanged; usage is documented in the itemisation
  README. Native actor classes remain the default when the Blueprint mode is not used.
- Spawn, squad, enemy/player drops and checkpoint restoration use the configured
  classes. Invalid selections are reported. The opt-in enemy Blueprint uses the
  existing medium robot mesh and generic locomotion Animation Blueprint; the native
  default enemy remains a prototype sphere.
- A separate visual-only asset maps exact definition IDs to optional pickup, icon,
  rigid armour and equipped skeletal-weapon art. The pistol is the first example,
  with weapon-mesh fire and reload animations on successful native actions. This
  mapping does not change item rolls, save identity or catalog fingerprints; the
  shop text and museum retain their existing presentation.
- Successful droid attacks/reloads and real damage/enemy windup/release expose
  Blueprint presentation hooks. They do not replace native combat. Droid/enemy combat
  animation graphs and death montages are not implemented; enemy death still hides
  immediately.
- All 36 Adventure editor tests passed, including Blueprint classes, animated-enemy
  initialization, pistol weapon playback and exact pistol/pickup save restoration. A fresh standalone
  package passed isolated Blueprint-mode checkpoint write and separate-process
  restore smokes. The package retains the existing CQTest GameInstance fallback.
- Headless verification does not establish visual fit or live animation quality:
  the pistol grip, enemy scale and movement, and Blueprint animation graphs still
  need rendered human review and authoring. Existing droid combat clips have a
  different skeleton asset from both campaign robot meshes and require deliberate
  retargeting and graph integration. Multiplayer remains paused.

## Generated storage chests

- Standalone bases place a 16-slot storage chest where a room has suitable wall
  clearance. Two initial items use a private recipe/room-derived stream; layout
  recipes and required puzzle placement remain unchanged.
- E opens the existing container and droid inventory panels. Exact instances can
  be moved, swapped, equipped or stored; context and drag snapshots are checked.
  The chest closes when the droid changes or can no longer reach it.
- Schema-8 checkpoints preserve exact chest slots and validate identities against
  squad, shop and world items. Legacy schema-1-7 checksum projections are retained.
- Chest storage belongs to its base and does not travel on advancement. The exit
  warns and requires explicit confirmation if chest items will be left behind.
- All 36 Adventure tests pass. Chest UI regression exercises actual drag/drop,
  stale drags, item resources, backpack capacity, obstruction and context loss;
  campaign tests verify schema-8 identity and restore. Freshly cooked packaged
  write and separate-process restore exercise the live chest panel and exact slots.
  This is not a physical-pointer or art acceptance test.
- Meshes are prototype art; multiplayer chest access remains disabled.

## Enemies, economy and dungeon shops

- Small, human-sized, large and boss enemies use fixed stable-ID archetypes and
  explicit structural clearance checks. Large/boss enemies remain room-confined.
- Sight-based patrol/engage/search/return, throttled path requests and melee/ranged
  attacks are implemented. Heavy/boss windups show a red `!`; dodging or breaking
  sight avoids impact. Hearing, large-agent lift traversal and complex boss phases
  remain deferred.
- Lethal damage grants shared gold and one deterministic exact gear drop, once only.
  Failures preserve health; checkpoint state prevents reward duplication.
- Each entrance shop has eight finite rolls, including weapon/fuel/battery/backpack
  essentials. Real-time native UMG buys, sells and preserves exact buyback instances
  with checked funds, capacity, identity, ownership, range and line of sight.
- Schema-7 snapshots retain wallet, shop stock and living enemies' pending exact
  rewards alongside all droid/power state. Original schema-1-6 digests are verified
  before migration. Trades persist at checkpoints, not automatically per transaction.
- GoldDeath, GoldSave, ShopTransactions, LoopPersistence and EnemyAI tests pass.
  Rendered packaged write and separate-process restore exercise actual shop button
  callbacks and verify gold/exact buyback from disk. All 35 Adventure tests pass;
  the existing 1,001-base/five-asset-audit acceptance remains valid.
- Shops, enemies and new item templates use prototype art. Production balance,
  health/ammunition stock, crafting/repair and multiplayer economy are not claimed.

## Equipment museum and base-item expansion

- Version-4 catalog adds ten original weapon templates and three complete
  21-slot armour sets: Scout Shell, Security Plating and Industrial Carapace.
- The opt-in `/Game/Generated/EquipmentMuseum` builds 330 labelled pedestals,
  sorted by stable base ID. Fly with WASD/mouse; E inspects an aimed pedestal.
  A scrollable native panel separates baseline stats from a fixed-seed Common roll.
- Museum inspection neither collects items nor modifies campaign checkpoints.
  A custom UItemCatalog can be previewed without installing it into the campaign.
- The map-creation commandlet refuses to overwrite authored content; its guard
  was checked with an unchanged asset hash. Rendered and packaged startup smokes
  exercised all 330 native inspection widgets and aimed first/last interactions.
- Itemisation tests cover all definitions/rarities, real loot selection of all ten
  new weapons, preserved version-3 rolls and a manually authored museum base.
- The equipment authoring guide documents rigid mounts versus skinned equipment.
  No auto-weighting tool, physical weapon-part assembly or new production art is
  claimed. Current museum displays use catalog pickup meshes, including placeholders.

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
| Gameplay | Third-person four-droid squad, interaction feedback, usable doors/lifts/controls, pickups, basic enemies and damage |
| Campaign | Base advancement, base-eleven mission rollover, inventory/health continuity, selected-droid graphical inventory/equipment/hotbar adapter and BR_Frame01 presentation |
| Persistence | Versioned two-slot saves, recipe/hash checks, safe room checkpoints, mutable entity restoration, read-back verification |
| Editor/tools | Preview and clear actions, opt-in campaign entry map, validation commandlet, generator documentation |
| Item catalog | Version 4: 330 native definitions, including 33 weapons, 273 armour pieces, four internal devices, four backpacks and sixteen power items; exact version-1-3 projections preserved |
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
  earlier standalone squad snapshot. Later source changes require a fresh cook.
- All **25** `Adventure` tests pass on the current editor build, including physical-chip
  editing, switching, AI, squad persistence, legacy migration, world identity,
  eleven-base continuity and guest-transfer/profile transaction and recovery tests.
- Current campaign inventory/frame follow-up: editor and standalone Development
  builds pass; all 25 tests pass, including the BR_Frame01/ABP_DroidTest/21-socket
  presentation assertions and stale-droid drag rejection. A fresh cook/stage/package
  passes live UMG callback smoke, all four frame switches and separate-process
  checkpoint restore. Synthetic drag events exercise the actual slot callbacks,
  including invalid equipment rejection, hotbar bindings and snapshot serialization.
  Physical pointer interaction and visual armour fit remain unverified. The later
  backpack milestone verifies disk restore of its UI-equipped pack and last-slot item.
- The fresh package logs the pre-existing unavailable `CQTest.TestGameInstance`
  configuration and falls back to generic `UGameInstance`. Its source configuration
  is preserved; successful campaign smoke does not certify that unrelated setup.
- Genuine original packaged schema-1 and schema-2 saves migrated into verified
  squad checkpoints in both editor and the freshly cooked game.
- The earlier rendered editor and packaged smoke switched all four droids and
  opened the native chip editor; it verified the prior six-cube presentation, not
  the current BR_Frame01/armour integration.
- Separate packaged launch restored the schema-3 squad checkpoint from the earlier
  cooked snapshot.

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
automatic/spray), R to reload, and V to scan. Aim at a nearby squadmate and press T
to transfer up to 25 battery energy. F1-F4 switch droids; H toggles AI
hold/follow; G rallies AI squadmates; P opens the real-time chip editor. I opens
the graphical inventory; use mouse drag/drop and right-click actions, or Up/Down,
Enter, C and X for the legacy keyboard actions. Number keys 1-8 use hotbar entries.
F5 checkpoints and F9 restores. Landing lift terminals call the platform; the
platform terminal starts travel.

Existing campaign checkpoints load at startup. Use the map URL option
`?CampaignSlot=MyCampaign` for a separate campaign.

See [generator documentation](Source/LevelGenerator/README.md) for catalog
rules, validation commands, saves, and setup requirements. See
[itemisation documentation](Source/InventorySystem/README.md) for weapon/armour
names, rarity, devices, gameplay behavior and exact-instance compatibility rules.

## Backpack upgrades

Four physical rolled backpack models now occupy the existing Misc/backpack UI slot,
shared with the Survey Sensor. They upgrade each droid's preserved 64-slot baseline
to 80/96/112/128 slots at loot tiers 1/9/17/25. UI, hotbar, keyboard actions and
checkpoint validation follow actual capacity. Replacing/removing a pack rejects
occupied removed slots atomically; items are never discarded or auto-compacted.
The native item catalog is version 2, with explicit acceptance of the exact original
237-definition catalog for existing saves and rolls. Layout generation is unchanged.
Verified: editor/workspace and standalone Development builds; all 26 Adventure
automation tests; all four backpack models obtainable through loot selection;
exact original-catalog rolls/checkpoints accepted; and regeneration of 1,001 bases
with five modular asset audits. A fresh package passes real UMG callback checks for
upgrade, last-slot move/hotbar use, per-droid grid rebinding, unsafe removal rejection
and safe removal. A separate packaged process restores the equipped 128-slot pack
and exact last-slot supply from the test-owned on-disk checkpoint. Test saves were
removed. Physical-pointer interaction and final backpack art remain unverified;
the pre-existing unavailable test GameInstance configuration remains unchanged.

## Droid power system - implemented and verified

Each campaign droid has separate physical internal-battery and power-cell/generator
slots beside its torso. Torso armour and the existing Misc/backpack storage expansion
remain independent. Four models each of batteries, generators, portable batteries
and fuel cells unlock at tiers 1/9/17/25. Capacities are 100/200/300/400; generator
output is 5/10/15/20 energy per second. All sixteen models are reachable through loot.

Generators consume fuel one-for-one only while charging, automatically loading a
nonempty bag fuel cell when needed. No idle drain or free campaign recharge remains.
Movement costs 0.001 energy per distance unit plus 0.0001 per equipped anatomical
part; energy weapons spend the same physical battery charge. Ammunition weapons
keep their existing ammunition rules. Empty batteries reduce walking speed from
400 to 150 rather than stranding the player. Supplies replenish ammunition and
health, not physical energy. Portable batteries transfer into the internal battery
on right-click/C; Shift-right-click/Shift-C transfers in reverse. Drag/drop or Enter
equips battery/generator items; dragging torso equipment to the bag removes it.

Charge and fuel remain on exact instances during exchange, transfer, drop and
restore. Schema-6 checkpoints preserve all four droids' power arrays and mutable
stores; schema-1-5 checksum projections exclude additive power fields before migration.
Old campaigns migrate with exact saved energy and zero free generator fuel. Legacy
maps keep their original recharge behavior. Catalog version 3 explicitly accepts
only the exact original version-1 and backpack version-2 compatibility projections;
layout generation is unchanged. Local legacy profile migration also preserves energy.

Verified: editor and standalone Development builds; all 28 Adventure tests, including
physical conservation, fractional-fuel bounds, portable checksum protection, automatic
fuel loading, mobility policy and every weapon's physical energy/ammunition cost;
1,001 approved bases with five asset audits; fresh cooked packaged startup, real UMG
battery/generator equip/unequip and invalid destination callbacks; and separate-process
disk restore of exact internal/portable charge and generator fuel. The repeatable
smoke preserves unique physical identities. Only exact test-owned saves are cleaned.
The pre-existing missing test GameInstance configuration and Unreal IntelliSense
engine-header diagnostics remain unchanged; Unreal compiler builds pass.

### Charging points and powered plugins

Standalone rooms now alternate dedicated charging consoles with sockets (20 energy/s)
and low wall sockets mounted 22 units above the floor (5 energy/s). Placement is
stable by room ID, rejects door openings and stays on the inner wall surface.
These are reusable mains sources, not fuel dispensers. Their room circuit follows
existing progression flags; they cannot unlock rooms or bypass puzzles. Level
ownership keeps replacement/cleanup transactional. Layout recipe/hash and item
catalog version 3 are unchanged; schema-6 saves retain the resulting exact charge.
Connections are deliberately transient and do not reconnect after restore.

E connects/disconnects the internal battery; Shift+E charges the selected bag portable
battery. Stay within 250 units with a clear path. Full charge, movement out of range,
blocked line of sight, control/death changes or exact-target removal disconnects.
Only one charging point can connect to a droid at once. Internal mains pauses the
onboard generator, preserving fuel; charging a portable battery does not pause it.

The four existing power-plant models are presented as Fuel, Micro-turbine, Fusion
and Plasma plants with 5/10/15/20 output. They still use the existing fuel-cell
prototype; no saved roll or technology-specific fuel is substituted. Active sensor
scans cost 2 energy plus 0.5 for each installed internal device/plugin (slots 22-25,
excluding backpacks). Those support devices add the same surcharge to energy shots
and 0.0001 per device per movement unit. Ammunition-only weapons and legacy scans
keep their original rules. There is still no passive idle module drain.

Charging acceptance covers both actor variants, room placement, circuit/range limits,
full/changed-target/control disconnection, fuel priority and exact plugin costs.
All 29 Adventure tests and editor/standalone builds pass. A freshly cooked package
exercises both generated variants through reflected use, internal/portable charging,
UI callbacks and separate-process checkpoint restore. Physical-pointer interaction,
final socket/console art, per-limb combat and final balance remain unverified/deferred.
Multiplayer remains paused and unverified.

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
- Item pickups still use prototype cube/white-icon art. The campaign droid now uses
  BR_Frame01/ABP_DroidTest and the authored item table's slot meshes as presentation;
  rolled stats and identity remain independent. The neck row uses medium-pack art,
  and the current frame/armour/material fit still needs rendered review. Imported
  weapon attachments, production icons and varied rolled-armour art remain deferred.
- Cannon/spray are baseline trace/radial/cone implementations, not physical
  projectiles or acid/fire status effects. Manufacturers, crafting, repair,
  rerolls, sets, per-limb destruction and advanced internal devices are deferred.
- The campaign uses the native default item catalog; a configurable authored
  replacement needs explicit persistence/compatibility integration.
- A rendered startup smoke check does not replace extended visual playtesting,
  broad stress testing, balancing or performance profiling.

## Proposed next milestones

These are future priorities, not completed work. Multiplayer work remains paused.

1. **Playable review and priorities**
   - Play representative bases with rendering enabled.
   - Review navigation, readability, interaction placement, combat, and pacing.
   - Record reproducible problems and agree the next feature scope.
2. **Rendered review and presentation**
   - Play the current inventory, equipment, hotbar, droid switching and frame in a rendered campaign.
   - Verify authored armour fit/materials, especially the medium-pack neck mapping.
   - Continue the environment art pass while preserving collision and generator identity.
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
