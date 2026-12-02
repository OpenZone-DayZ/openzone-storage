# OpenZone Storage

[**Steam Workshop**](https://steamcommunity.com/sharedfiles/filedetails/?id=3803455084)

Virtual storage boxes for the OpenZone series: a box whose contents do not exist
in the game world while it is closed. Part of the OpenZone family of DayZ mods;
prefix `OZ`, runs with `OZ_Core` alone (and CF, which the core needs); the server
also needs the OpenZone bridge running -- see Requirements.

## Status: on the Steam Workshop, built and measured on the stand

Players get a box by deploying a **kit** from the hands (`OZ_StorageBoxKit_Small` /
`_Medium` / `_Large` / `_Fridge`, and `OZ_StashAnchorKit` for the locker of the personal
stash): choose placement, turn the hologram with the wheel, hold the action for ten
seconds. Kits are not in the shipped economy --
[packaging/OpenZone_Storage/types-example.xml](packaging/OpenZone_Storage/types-example.xml)
lists the boxes and the kits, nine classes, at nominal 0 for a mission's own `types.xml`;
an admin spawns or grants a kit. A box is shown to whoever presses its one action, and the session ends when
the last of them closes the screen, walks off, leaves or dies -- nothing about it is on a
timer. The inventory screen carries a **search bar** that shades
every item whose name does not contain the text and keeps a container lit if anything
inside it matches, however deep; a **Sort** button that lays the open box out by name; and
a **Count** button beside it that lists what the open box holds, total and by class, and
scrolls once the list runs past two dozen lines. Two stacks either side of the box's edge
merge the way vanilla's do (drag one onto the other, from a pocket or off the ground); an
item dropped on an item changes places with it wherever the two are -- grid, hook, hands,
pocket, worn gear or the ground, either side of the box's edge; and **Alt+click** moves an
item from the box into the inventory, or from the inventory (the hands included) into the
box.

### The personal stash

An admin places a **locker** (`OZ_StashAnchor`), or a player deploys one from a kit
(`OZ_StashAnchorKit`) the way a box is deployed -- a placed item like a box, saved with the
world and renewed to 45 days of lifetime on every boot: a steel cabinet with two mesh doors,
which open only on the screen of the player whose stash is open -- everybody else sees a
closed locker and a player gesturing at it.
The boot letter lists every locker with the engine's id of the item, and one placed or
removed later is announced as a box is, so the bridge's admin page names lockers by that id
(and, for one deployed from a kit, who placed it). Stashes are keyed by where the locker
stands, to the whole metre, so a locker placed anew on the spot of a lost one answers to
the same stashes, and one placed anywhere else starts empty for everybody.
The stash's container class, `OZ_PersonalStash`, is never placed: spawners list it as
"Stash (session, do not place)", and one put into the world is a chest nothing can open.
A player presses F on it and is shown a
record of their own, keyed by which locker and whose -- the same player at two lockers has
two stashes, and one locker holds one per player. It carries the character's own slots
(headgear, mask, eyewear, body, vest, back, hips, legs, feet, gloves, armband) plus four
of the box's weapon slots, so a whole kit can be hung up rather than
piled into a grid. Clothing kept in those slots keeps working pockets, which vanilla
otherwise refuses to anything that is not a person; clothing lying in the grid keeps
vanilla's rule and takes nothing in (until 2026-11-30 it did, which was a bug -- what was
put there then still opens and can be taken out).

Nothing stands in the world for it: the record goes to that one player's screen and
nowhere else, and the pairing of locker and player is made on the server from who sent
the message, so another player at the same locker cannot name it. What the player does
with it is written to the database turn by turn, like a box.

Still to come: the ten-at-once concurrency run.

**The boxes and the locker have models of their own** since 2026-10-05, contributed by
Crystal: a plank weapons case, a painted crate with steel fittings, a 128 cm plastic hard
case, an old fridge as the large box's second shell, and the locker, each with an opening
animation. A box's lid is up while anybody is looking into it, for every player around. The
models, their looks (two colours of the small case, three states of wear of the crate) and
how they are built are in [models/](models/README.md).

Three boxes -- `OZ_StorageBox_Small` (250 cells, 2 weapon slots, the plank case),
`OZ_StorageBox_Medium` (500 cells, 4 slots, the crate) and `OZ_StorageBox_Large`
(1000 cells, 6 slots, the hard case; `OZ_StorageBox_Fridge` is the same box in the shell of an
old fridge, with a kit of its own). A box has its weapon slots and no others: hanging a
whole kit up is what the personal stash is for. One verb on the box, "Show the box (N)": the record is
read into an unannounced container of the same class at 500 entities per second, 5 ms of a
frame at most, and streamed to the player's screen in chunks; the container is kept for
five minutes after the last player leaves and then let go at 50 deletions a frame; every
drag is one operation
the server performs and writes to the database before the next (see Where a closed box
lives, below). Nothing is loaded on the main thread in one piece: the measured worst
server frame across these jobs is 44 ms, with ten boxes (10768 entities) filling at once
and a client standing among them.

The design and the decisions behind it: [docs/2026-09-16-storage-box-spec.md](docs/2026-09-16-storage-box-spec.md)
(section 13 is the code as first built, section 24 the move to the bridge's SQL as the
truth of a closed box); the survey of existing implementations:
[docs/2026-09-16-virtual-storage-survey.md](docs/2026-09-16-virtual-storage-survey.md);
the numbers: [docs/measurements/2026-09-16/results-implementation.md](docs/measurements/2026-09-16/results-implementation.md)
and the later runs in [docs/measurements/](docs/measurements/), by date.

| pbo | side | what |
|---|---|---|
| `OpenZone_Storage` | client + server | the boxes, the kits, the one action, the proxy (authority, sessions, mirrors, operations, per-turn commits), the fill job, the boot rules, the search bar, the admin section `storage` the VPP pages ask, and the module «Сховище» in the OpenZone window of VPP Admin Tools (below), compiled only where VPP is loaded |
| `OpenZone_Storage_Bridge` | server only, stand | the `oz_storage` verb for the MCP bridge: list, spawn, status, files, tune, lower, and `proxy`/`auth` -- a session driven without a screen |
| `OpenZone_StorageProbe` | client + server, stand | the measurement probe (crate, fill, inspect, blob round trip, frame monitors, the hologram diagnostic, the client control file) |
| `OpenZone_StorageProbe_Bridge` | server only, stand | the `oz_probe` verb |

The first pbo is meant for every server; the other three are stand tooling. Until
2026-12-02 the VPP module was a second pbo, `OpenZone_Storage_VPP`
([Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3849363603)).

### The storage module in VPP

The module puts the boxes and lockers into the OpenZone window of VPP Admin
Tools, in Ukrainian and English: the list with filters, distance, «поруч зі мною» and the box
under the crosshair; a box's contents (give, edit, shelve, move, empty), its versions with a
diff and a rollback, and the rescue of a box that left the world; the shelf, a class search,
a player's moves, the map, kits, the storage's health and the admin journal; teleport to a
box and «поставити на моє місце». The pages live in `OpenZone_Storage` itself and compile only
where VPP is loaded (they know VPP, the core's window and the storage); the server side is the
admin section `storage` of `OpenZone_Storage`
(`OZS_Admin.c`), behind the core's one admin gate, as every module of the series has it.
What only the game can do -- teleport, kits, the report, moving a box -- the server does
itself; the rest it asks of the bridge (`/v1/storage/vpp`). Design:
`docs/specs/2026-12-01-openzone-storage-vpp-design.md` in the series; the pages are
converted from the mockup's boards by the `dayz` MCP's css2layout (`ui/css2layout.json`).

## Where a closed box lives

A box's contents are never on this server's disk and never in the placed box -- the truth
is the OpenZone bridge's SQLite ([openzone-bridge](https://github.com/OpenZone-DayZ/openzone-bridge),
a separate Node.js process the server must run; not the MCP bridge in the table above).
While somebody looks into a box its contents stand in an **authority**: a real container of
the same class that nobody is told about, nothing saves and nothing can damage, written to
SQL turn by turn. An item that leaves it without an operation is deleted and the session
ends without writing, so the record stays at its last turn.
The player's screen shows a client-local **proxy** of it, and every drag is an operation
the server performs and answers. The placed box is the anchor a player walks up to; it is
always closed and empty.

- `$profile:OpenZone/OZ_Storage.json` -- the settings, written with defaults on the first
  boot: `OpenFrameBudgetMs` 5, `OpenItemsPerSecond` 500, `ProxyRowsPerMessage` 40,
  `ProxyMessagesPerFrame` 4, `ProxyIdleSeconds` 300 (the warm cache: an authority is kept
  for five minutes after the last player closed the box, and a player who comes back
  inside that time gets it at once), `ReleaseDeletesPerFrame` 50 (how many of its
  entities are deleted per frame when it is let go or emptied for a sort), `WaitForRecord`
  (off: the item is handed over before the bridge has confirmed the turn; on: one round
  trip per take-out and nothing can be duplicated), `SwitchOffWaitMs` 1000 (an item put
  in with a working device anywhere in it -- a radio, a torch, a PDA's radio board -- has
  that device switched off first and goes in this much later, so no game client is left
  holding a working radio that has vanished, the fault that made a player hear themselves
  until they reconnected; the device is switched on again as soon as the item is in, so it
  lies in the box and comes out as it went in; moving the item or switching it on in the
  wait calls the deposit off; 0 turns the wait off), `FakePingMs` (stand only), `DebugLog`.
- `$profile:OpenZone/Storage/xchg/<box id>-<stamp>-<serial>.bin` -- the wire: one file per
  turn, handed to the bridge by name and read into SQL; and a per-box cache, `<box id>.bin`
  in the same folder, that the bridge alone writes and deletes and the engine reads when
  it fills a box. Neither file is a record of anything once the bridge has answered.

**The bridge is mandatory.** A box cannot be shown (`#STR_OZ_ERR_NO_BRIDGE`) while the
bridge is unreachable or before the boot check has answered, and a session whose bridge
goes away ends: the record stands at the last confirmed turn, which is also what a crash
costs. A turn that merely gets no answer -- the bridge was restarted, or stood still for
longer than the ten seconds the engine gives a request -- does not end it: the whole box is
written again every three seconds until the bridge takes it, what the players do meanwhile
waits its turn, and only a minute without success ends the session. A session is held to
the player -- within six metres of the box, or it ends as if the screen had been closed.
At boot the engine and the bridge reconcile: a box SQL still
believes open is a session the last run never ended and is closed on its record, a box
held open by another server on the same bridge is refused here, and a class the bridge
remembers that no longer exists in `CfgVehicles`/`CfgWeapons`/`CfgMagazines` gets its
root parked until the class comes back. A root the engine cannot read at an open -- a
class it does not have, a stored state its item refuses -- is parked alone, at once: the
bridge sets it aside for an admin, the box opens with the rest, and the player who opened
it is told that a part of the contents was set aside (`#STR_OZS_OPEN_PARTIAL`).
Full protocol: section 24 of [the spec](docs/2026-09-16-storage-box-spec.md).

Admins also get a web page from the bridge itself: box lists, contents, history and a
rollback, all read from SQL or edited in it for the box's next open; a name and a note on
where a box or a locker stands, for admins only; a locker is one row of the list and has
a page of its own, where the players' stashes are picked by name; three live commands to
the running game -- close, remove, report. Sign-in is optional, Discord OAuth if the
bridge sets `ADMIN_URL`. See openzone-bridge's own README.

## Requirements

- [Community Framework](https://steamcommunity.com/sharedfiles/filedetails/?id=1559212036)
- [OpenZone Core](https://steamcommunity.com/sharedfiles/filedetails/?id=3798432022)
- **On the server, as a separate process (not a PBO):**
  [openzone-bridge](https://github.com/OpenZone-DayZ/openzone-bridge) **0.7.0 or newer**,
  reachable and configured with `STORAGE_XCHG_DIR` pointed at this server's
  `profiles/OpenZone/Storage/xchg` (this repo's `$profile:OpenZone/Storage/xchg`).
  0.8.1 or newer lists the lockers by their engine id on the admin page; an older one
  ignores that part of the boot letter and shows lockers by their keys alone.
  An older bridge cannot hand out the rest of a record after a parked root, so a box
  with one unreadable item stays closed ("an admin is needed"); one older than 0.6.0 has
  no route for a session's turns either: a box opens and its session ends at the first
  drag, with "no link to the bridge" on the screen.
- **For the pages in VPP**:
  [VPP Admin Tools](https://steamcommunity.com/sharedfiles/filedetails/?id=1828439124) (the
  OpenZone window in it comes with OpenZone Core);
  the pages built on the bridge's records (versions, the shelf, find, players, the journal)
  need openzone-bridge **0.10.0 or newer** and say so when it does not answer.

## Build and run

Through the `dayz` MCP server: `project_open` -> `mod_lint` -> `mod_build` -> `server_start`
-> `log_verdict` (ready line `storage loaded`) -> `world_ready` ->
`world_exec verb=oz_storage args={"op":"spawn","size":"large","pos":"x y z"}`.
The stand profile is `dayz-mcp.toml` plus the machine half `dayz-mcp.local.toml`
(retail server, so `tools/profiler/script-profile.ps1` from openzone-radio can read
the script VM). All four pbos are signed with the series key from `keys/` during
`mod_build`.

To publish: `mod_build`, then `.\package.ps1` assembles each `@Mod` folder from
`packaging/` (`mod.cpp`, `meta.cpp`, the signing key; `-Check` reports what is stale
without changing anything), then the Workshop.

## Licence

CC BY-NC-SA 4.0 with the server-operator permission in `NOTICE`.
