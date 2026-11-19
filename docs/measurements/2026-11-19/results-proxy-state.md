# The proxy carries the item's state (2026-11-19)

Retail stand server and retail client 1.30.164289, instance 8 (`serverDZ_retail_i8.cfg`,
`storage_8`), stand profile of this repository, the Node bridge run from source. Code: `OZS_ProxyState.c`,
`OZS_Wire.c` (`vars`, `extra`), `OZS_Proxy.Describe`, `OZS_Mirror.Dress`; stand op
`oz_storage op=proxy do=in ... stage= temp= wet= liquid= clean= qty=`.

## The question

The owner: will cooked food (a fish) be drawn right in the box? It was not. A proxy row carried
class, place, quantity, rounds and health; the client makes the proxy fresh, and a fresh
`Edible_Base` starts RAW. Design 2026-09-24 §10.1 had accepted this as cosmetic: the item itself
was never at risk -- the record keeps the whole `OnStoreSave` and a take-out moves the
authority's own entity.

## What was put in

| item | set on the server before the put-in |
|---|---|
| CarpFilletMeat | nothing (control) |
| CarpFilletMeat | `stage=baked temp=60` |
| CarpFilletMeat | `stage=burned` |
| Canteen | `liquid=8192` (gasoline) |
| Rag | `wet=1 clean=1` |
| Canteen (second run) | `liquid=2048 qty=250` (vodka, a quarter) |
| Rag (second run) | `qty=2 wet=0.3` |

## What the proxy showed

- The three fillets with three textures: raw (pale), baked (brown), burned (black). Tooltips:
  `Raw`, `Baked`.
- Temperature band of every cell and tooltip matched the server: `WARM` right after the put-in
  (the hands warm an item past 35 °C), `CHILLY` after a night restart, when `op=auth do=peek`
  read 7.9-11.7 °C on the server.
- Canteen `GASOLINE`, canteen `VODKA` with `REMAINING: 25%`; rag `DRENCHED` + `DISINFECTED`,
  rag `2 PIECES`.

## Through SQL

Twice the authority was dropped (`op=auth do=discard`) and the box reopened from its records,
once of them across a server restart. After both, the proxy drew the same stages, liquids,
wetness, cleanness and the 250 ml quantity. On the server, `peek` after the restart:

```
#1 CarpFilletMeat mask 4  temp 9.39  stage 1 (raw)    qty 500
#2 CarpFilletMeat mask 4  temp 20.03 stage 2 (baked)  qty 500
#3 CarpFilletMeat mask 4  temp 8.23  stage 5 (burned) qty 500
#4 Canteen        mask 20 temp 8.23  liquid 8192      qty 1000
#6 Canteen        mask 21 temp 11.65 liquid 2048      qty 250
```

`mask 21` carries VARIABLE_QUANTITY: the mask `Describe` takes the quantity bit out of is put
back in the same frame, and the record still saves the quantity.

## Logs

Client: no errors; in particular no `Attempting to change variable client side`. Server: no
errors from this code. Two warnings came from the stand itself: the bridge was not ready for
the first boot exchange, and an authority made by hand was reused.

## Found on the way

- `modded class EntityAI` cannot be built: `Engine class 'EntityAI' cannot be modded` in
  3_Game, `Unknown type 'EntityAI'` in 4_World. The door is on `modded class ItemBase`.
- The tooltip prints no temperature in the neutral band (15-35 °C), and that band tints the
  cell a barely visible grey; "no temperature" there is not 0 °C.
- Stand only: `op=auth do=discard` while a watcher is attached, then `op=proxy do=open`,
  throws `NULL pointer to instance` in `OZS_Session.Join` (`OZS_Proxy.c:464`) and
  `OZS_OpenJob.Begin` (`OZS_Jobs.c:102`); the session stays `NO AUTHORITY` until the watcher
  leaves and comes back. A player cannot discard an authority, so this is the stand op's
  state, not a player's.

## Later the same night: the server side made read-only

The owner's review of the deploy risks named one write on the server: `Describe` took the
quantity bit out of the authority item's variable mask and put it back in the same frame. Had
it ever not come back, the next record would have dropped the quantity and the item would have
returned with its config's (a quarter of a canteen coming back full). `Describe` now only reads:
the variables travel whole, quantity included, and the client parks the quantity in the
store-load slot (`SetStoreLoad(true)` around `TransferVariablesFloat`, the slot emptied right
after) and keeps setting the quantity from `qty`, as before. Checked on the stand afterwards:
the vodka canteen still reads `REMAINING: 25%`, the rags `2` and `6`.

## Load: a full Large box

Stand ops: `oz_storage op=proxy do=load` (one-cell items into the grid), `do=commit` (the
record, in a call of its own), `do=attach` (an item into every free attachment slot), and
`op=frames do=start|report` (server frame lengths from `GetTickTime()` between
`MissionServer.OnUpdate` calls). Every item gets a state of its own: damage in five steps,
temperature from -30 to 99 °C (some frozen), wetness in six steps, cleanness, food stage
(raw to rotten), liquid (nine kinds), quantity, rounds.

**What fits.** A Large box is 10x100 cells. 1500 entities do not fit in one: clothing in another
container's cargo takes nothing in (vanilla), and no non-clothing container that is not a tent
gives back more cells than it takes (the first aid pouch: 3x3 holding 3x3; the core's
`classes.tsv`). The load came to 1000 roots of 186 one-cell classes plus 162 attachments; vanilla
then replaced some of them (bait turned into hooks, see below), and the box settled at
**954 roots, 1047 entities** in SQL, opened as 937 roots / 962 entities after 17 roots with a
false one-cell size in the config (`GardenPlotPolytunnel`, `GardenPlotGreenhouse`,
`PowerGeneratorStatic`) could not be placed at their cells and were parked.

**Server, per open of 962 entities, two runs:**

| | run 1 | run 2 |
|---|---|---|
| open from SQL (paced) | 3754 frames, 432 ms work, longest step 7 ms, 5.1 s wall (17 parked) | 4259 frames, 422 ms work, longest step 7 ms, 2.0 s wall |
| snapshot, ONE frame | 20.88 ms | 30.33 ms |
| of it the item state | 1.71 ms | 2.84 ms |
| rows streamed | 22.0 ms of server time over 27.0 ms | 33.0 ms over 50.0 ms |
| longest server frame | 93 ms (the run with 17 parks and their ERROR lines) | 38 ms (the frame of the open command) |

The snapshot frame on the stand also writes one `Dbg` line per entity (`handle #N given to ...`,
about 960 of them between the open and the snapshot); `DebugLog` ships off, so the 21-30 ms is
the stand's figure, not the live one. The item state is measured inside `Describe` with
`TickCount` and has no logging in it.

**Client, per build of 962 entities:** 268.0 / 258.0 ms of work over 1391 / 1541 ms; of it the
item state 15.6 / 14.7 ms. The probe's client monitor over the burst: average frame 6.4 ms,
longest 47 / 46 ms, no frame over 100 ms.

**Per row and at 1500 (linear: the snapshot is one loop):** the item state costs 1.8-3.0 us a
row on the server (about 3-4.4 ms in the snapshot frame at 1500 rows) and about 16 us a row on
the client (about 24 ms over a 1500-item build) -- 8-9 % of the snapshot, 6 % of the build.
The whole snapshot on this stand would be 33-47 ms at 1500 rows, debug logging included.

**The record write** of the stand load (1000 roots, 990 entities): 18 frames, 90 ms of work.

## Found on the way (load)

- **A whole letter could list a root that was already being deleted -- FIXED the same night
  on the owner's word.** `OZS_Commit.Whole` took the roots from `OZS_GetRoots`, which still
  lists an entity set for deletion; the paced writer reached it frames later as null and wrote
  neither its body nor its marker, so the file carried fewer roots than its header promised.
  Ten bait items that deleted themselves in the frame of the load made it `990 of 1000`, the
  bridge refused the letter and the session ended -- leaving the record at its last version,
  which after a REPAIR would bring back whatever had left. Fixed in three places:
  `OZS_Letter.Add` / `AddAt` take no root that is set for deletion; a relative letter
  (`Send`) does not rewrite one either, and sends nothing when nothing is left to send;
  `OZS_WholeJob.Step` checks every root again at its turn and, when one has gone, stops
  (`m_Vanished`) instead of writing short, and `OZS_Session.TickWhole` writes the box again
  from what it holds then, three times at most (a sort that loses a root this way becomes a
  plain rewrite). On the stand, with the fixed build: the same-frame load wrote 990 of 990 and
  was taken (`stand load, same frame`); with five roots deleted under the paced write
  (`kill=5`) the job said `root 985 of 990 left the box while the record was being written;
  writing it again from what it holds now (1 of 3)` and the second write, 949 roots, was taken;
  an ordinary put-in (`add 1`) and take-out (`drop 1`) afterwards kept SQL equal to the box
  (950/950, 949/949); no script errors, no refused turn.
- **Bait turns into hooks on the ground.** Setting health or quantity on `Bait` / `BoneBait`
  created in the authority deleted them within the frame and left `Hook` / `BoneHook` lying on
  the ground at the authority's position, in the world (12 + 12 found and deleted). Vanilla
  replaces the item, and the replacement does not land in a server-local container. Players
  cannot set state on items in a box, so this was the stand's doing, but any vanilla code that
  replaces an item inside an authority would put the new one outside the box.
