# 2026-11-30: a kit for the locker, the garment gate, and the update from the Workshop build

The owner asked for the same placement kit for the personal stash's locker that the boxes have,
and for the update to be tested on the stand first: the old mod as the Workshop ships it, lockers
placed and stashes filled with it, then the new build over the same world and the same bridge.
Mid-way the owner passed on a player report -- a garment lying in a stash's grid took items into
its pockets -- and asked that nothing a player may legitimately put in a box stop working.

## What changed

| file | change |
|---|---|
| `config.cpp` | `OZ_StashAnchorKit` (the large kit's look, size and weight) and `OZ_StashAnchorKitPlacing` (the locker's model, `hiddenSelections[] = {"camo"}`), in `units[]` |
| `models/locker/ozs_locker.p3d` (MLOD) | a whole-LOD `camo` in each of the three visual LODs, nothing else changed |
| `OpenZone_Storage/models/locker/model.cfg` | `sections[] = {"camo"}` (by hand; the generator is the author's) |
| `OpenZone_Storage/models/locker/ozs_locker.p3d` | rebuilt (`asset_build`, 0.1 s, clean) |
| `.../locker/data/ozs_locker_deployable.rvmat`, `_undeployable.rvmat` | new: the boxes' shared hologram template with the locker's maps |
| `OZS_Kit.c` | the kit's last step is `OZS_Placed`; a box is announced there, the locker kit only names its placer |
| `OZ_StashAnchor.c` | `OZS_SetPlacedBy` / `OZS_PlacedByUid` / `OZS_PlacedByName` |
| `OZS_Controller.c` | a locker that appears after the boot exchange is announced on the next `OnFrame`, from where it stands then, with its placer |
| `OZS_ClothingCargo.c` | a garment takes items only while every step up to the box is an attachment; while the box is being rebuilt from its record the old answer stands |
| `stringtable.csv` | `STR_OZS_KIT_STASH`, `STR_OZS_KIT_STASH_DESC` |
| `packaging/` | `types-example.xml` lists the kit; the Workshop text names it (7944 of 8000 bytes) |

Why the announcement moved: the kit creates the locker at the kit's own position -- in the
player's hands -- and moves it to the hologram's after, as vanilla's kits do, and the bridge keeps
a locker by its key, which is where it stands. Announced at `EEInit`, a kit-placed locker would
have gone to the bridge under the key of the spot in the hands.

## The two builds

- **Old**: the Workshop item 3803455084 as downloaded (`steamapps/workshop/content/221100/3803455084`,
  item updated 2026-11-26), `OpenZone_Storage.pbo` sha1 `e86bfb30...`; `pbo_vs_git.py`: 101 of 101
  entries equal to git `fdcecd2` (= HEAD `5673b8b`, whose own commit touched only packaging). It was
  byte-identical to what the stand's `@OpenZone_Storage` already held; copied over it anyway.
- **New**: this working tree, 103 entries: 8 differ from HEAD and 2 are new, exactly the files above.
- Same stand both times: retail server, profile `dayz-mcp.local.toml`, world `storage_1`, the
  OpenZone bridge 0.9.0 from `openzone-bridge` (one process through all runs), the retail client.
  Backups taken first: `storage_1.bak-before-locker-kit-2026-11-30` and
  `openzone-bridge/state/bak-before-locker-kit-2026-11-30/`.

## With the old mod

Three lockers spawned on the NW airfield runway, 15 m apart (the stand verb `openstash` takes the
first locker within 10 m of the player):

| locker id | key | stash |
|---|---|---|
| `-398231068--1051722576-1640933802--1555095826` | `4677x10214` | `s_4677x10214_<uid>` |
| `-228914192-440538828-2143089560-618919895` | `4669x10228` | `s_4669x10228_<uid>` |
| `564419389--1169227335-2084478882-1986614295` | `4662x10241` | `s_4662x10241_<uid>` |

Filled through real sessions (`oz_storage op=proxy do=openstash / in / move / load / commit / shut`):

- `4677x10214`: AKM on a weapon hook; an M65 jacket on the Body slot with a bandage and 7.62 rounds
  inside; a plate carrier on the Vest slot, its pouches holding a rag; a rag stack, a baked pork
  steak, an AKM magazine (30), a battery; **an M65 jacket in the grid with a rag inside** (the
  reported bug, reproduced: `move #11 Rag to 0,0 of M65Jacket_Olive` accepted); a first-aid kit
  filled in the hands and put into the grid whole; a plate carrier with empty pouches in the grid;
  an empty first-aid kit. Record 12 roots / 19 entities. The client's mirror (probe `px`) 19.
- `4669x10228`: a Taloon bag on the Back slot holding a bandage, matches, a soda can and an apple;
  a ballistic helmet; an FNX45 on a hook; a canteen of water (1000); a radio. 5 / 9.
- `4662x10241`: the stand's `load n=120` (one-cell classes, each item in a state of its own);
  6 of them deleted themselves after the write and the old mod rewrote the record to 112 / 112.

Old-mod answers that are vanilla's and had to stay: a bandage into the first-aid kit lying in the
grid -- refused (`Container_Base`, `AreChildrenAccessible`); a rag into the pouches of the plate
carrier lying in the grid -- refused (the pouches are a `Container_Base` too); the plate carrier on
the Vest slot with a rag in its pouches into the grid -- refused (`Clothing.CanPutInCargo`,
`GetNumberOfItems` counts the pouches' cargo).

## After the update

- Boot: 5 boxes and 5 lockers in the letter, no script error; the verdict's one warning is the
  bridge not having answered at the first attempt, as on every boot of this stand.
- The bridge: the same 8 lockers, same ids and keys, the five in the world seen again; no new events.
- `4677x10214`: 12 items (19 entities), missed 0, parked 0; the client's mirror 19 of 19 -- the
  jacket in the grid still holding its rag, the kit its bandage.
- `4669x10228`: 5 / 9, missed 0; the canteen still 1000.
- `4662x10241`: 109 of 112; three parked -- `GardenPlotGreenhouse`, `GardenPlotPolytunnel`,
  `PowerGeneratorStatic`, "no room in the box": world objects the stand's `load` picked up as
  one-cell classes, which no cargo can take. That path (`OZS_Records.c`, `OZS_Jobs.c`) is not
  touched by this change, and none of them is clothing.

New rules, same session:

| move | old | new |
|---|---|---|
| a rag into the jacket lying in the grid (server move, and the probe's client `pxmove`) | taken | refused: `M65Jacket_Olive will not take Rag into its cargo` |
| a rag into the jacket on the Body slot | taken | taken |
| an item into the bag on the Back slot | taken (four of them) | taken (a rag) |
| an item into the pouches of the plate carrier on the Vest slot | taken (a rag) | taken (a bandage) |
| that plate carrier, pouches filled, into the grid | refused | refused |
| the rag out of the jacket in the grid | -- | taken out |
| the filled first-aid kit out, and back into the grid whole | -- | both done, the kit still holds its bandage |

## The kit

- The hologram is the locker repainted through `camo` (seen in game; the owner looked and approved).
  It reads `floating` unless the ground under the aim is 1.1 to 2.2 m from the feet: the
  projection's radius is half its collision box's diagonal.
- The owner deployed it by hand: `storage: locker 397842790-994148772-1251708043-1521618031 placed
  at 4654.310547 338.999939 10253.963867 (key 4654x10254) by Survivor` -- the key of the spot where
  the hologram stood. The bridge: locker `4654x10254` with that id and `placed_by` the player's
  uid, the `placed` event with the uid and the name. No kit left in the world. The stash there
  opened empty.

- A restart with it (the owner's word): an AKM on a hook, a canteen of water and a bandage put
  into its stash (record 3 / 3), the client and the server stopped, the world saved. The next boot
  asked the bridge about 5 boxes and 6 lockers, announced no placement, and logged no error; the
  bridge kept the locker's id, key, spot and placer and only moved its last sighting. The stash
  opened with 3 items (3 entities), missed 0, parked 0, the canteen still 1000; the client's
  mirror 3 of 3.
- At the same boot the bridge returned the three roots it had parked from `4662x10241`: their
  classes exist in `CfgVehicles`, so the class check hands them back, and the next open will find
  no room for them again. That loop is the stand's junk data meeting the parking rules as they
  were before this change.

## Not checked

- The inventory screen's own drag onto the jacket in the grid with a mouse: the client asks the
  same gate (`OZS_Mirror.DragTo` -> `OZS_Ops.Welcome`), and the probe's `pxmove` skips it and
  guesses locally, so only the server's refusal was seen.
- A second player at the new locker.

## Left on the stand

The four test lockers at 4677/10214, 4669/10228, 4662/10241 and 4654/10254, their stashes, a rag
and a bandage on the ground near them. The probe's control file is `clear`.
