# Testing that the box and its record cannot drift apart

Written 2026-09-25, alongside the change that made a drifted turn detectable.
It says what can go wrong, what now catches each case, and how to make each
case happen on purpose so the catching can be watched rather than trusted.

## What "drift" means here

Within a session there are three pictures of one box:

1. the **authority** — a real container on the server, the only place the items
   exist;
2. the **order** (`OZ_StorageBox.OZS_RootOrder`) — this side's list of the
   roots, which a relative letter names by position in;
3. the **record** — the rows in the bridge's SQLite, which is the only picture
   that survives the session.

The letters are positional: "rewrite root 7", "drop root 3". That is cheap and
correct exactly as long as position k means the same root in (2) and (3). When
it stops meaning that, the letters keep being accepted and keep writing the
wrong roots — and the counts can still come out right afterwards, which is why
counting was not enough.

## What catches what

| Fault | Caught by | Where |
|---|---|---|
| the order and the record disagree about a position the letter names | the bridge refuses the letter, the session answers with an absolute rewrite | `storage-store.js` `applyOps`, `OZS_Commit` `expect` |
| the box and the record disagree about totals after a turn | the session rewrites the record from the container | `OZS_Session.OnCommitted` |
| a repair that does not help | at most `OZS_Const.MAX_REPAIRS` (3) per session, then it says so once and stops | `OZS_Session.OnCommitted` |
| a refused absolute rewrite | the session ends rather than looping | `OZS_OpReply.m_Whole` |
| a turn nobody answered: the bridge restarted or stood still past ten seconds, an answer that cannot be read, a callback that never came (2026-12-02) | the wire is freed and the box is said again, whole, every `LOST_RETRY` (3 s) until the bridge takes it; after `LOST_GIVE_UP` (60 s), or once the bridge counts as down, the session ends | `OZS_Session.OnTurnLost`, `TickLost` |
| anything that drifted and was never noticed | the closing write says what the box holds, absolutely | `OZS_Session.End` |

The identity check is the load-bearing one: it fires at the moment the wrong
write would happen, so nothing wrong is ever stored. The count check is a
backstop for a fault that changes totals without touching a named position, and
the closing write is the backstop for everything else.

## Making a fault happen on purpose

`oz_storage do=drift` (stand build only) removes one entry from the order and
touches nothing else — the items are fine, the box is fine, only this side's
idea of their numbering is wrong. That is the real fault in its smallest form.

```
world_exec oz_storage {"op":"proxy","do":"open","id":"<box id>"}
world_exec oz_storage {"op":"proxy","do":"drift","id":"<box id>","at":"2"}
world_exec oz_storage {"op":"proxy","do":"move","id":"<box id>","handle":"50","row":"40","col":"0"}
world_exec oz_storage {"op":"proxy","do":"status"}
```

## The runs, and what each one must show

### 1. Control — an ordinary turn is not disturbed by the checks

Open, combine two stacks of one calibre, read the status.

Must show: `sql` roots one lower than before, the box's tree one lower, no
`ERROR` line, and `storage.mjs diff <before> <after>` naming exactly the one
stack that was merged away.

Measured 2026-09-25: `sql v3943/119r/151e`, `tree 151`, diff `- Ammo_762x39 x1`.

### 2. A drifted turn is refused, not applied

Open, `drift at=2`, then any ordinary turn.

Must show, in the server log:

```
ERROR: ... the bridge refused a turn of box <id>: ... root 33 holds Ammo_9x19,
the letter says Ammo_22: the two sides have stopped agreeing about positions
... box <id>: the record is being set to what the box holds -- 118 root(s), 150 entity(ies)
```

and afterwards `status` with **no `flying`** — the wire is free.

Must NOT show: a version whose diff against the one before the session names
anything the player did not do. Without the identity check the same injection
wrote `- Ammo_556x45, - Mag_AKM_30Rnd, + Ammo_9x19` for a combine of two
`Ammo_9x19`, with the counts matching (measured 2026-09-25, before the fix).

### 3. The session still finishes after a refusal

Same as 2, then one more ordinary turn, then `do=shut` and wait out
`ProxyIdleSeconds` (20 s).

Must show: the second turn goes through (the order was rebuilt from the
container, so it is right again), then

```
... the record is being set to what the box holds -- 118 root(s), 150 entity(ies) (the session is ending)
... session <id> ended, 150 entity(ies) released
```

This is the run that catches a leaked flight: before `OnCommitRefused` existed,
a refusal never gave its flight back, `flying` stuck at 1, and the session
never closed, never drained its queue, and never released the box.

### 4. A close writes no phantom history

Open a box with many items, close it, read `storage.mjs history <id>`.

Must show: one row per thing that was actually done, and nothing else. The
engine calls `EECargoOut` once per item as the authority is torn down; before
`OZS_Releasing` that was audited as a player taking each one, and closing a
121-item box wrote 121 `take` rows.

### 5. The repair cap, and what the player is told

`do=drift` cannot reach this any more, by design — the identity check catches a
drifted position before the counts can disagree. `do=vanish` is the injector
for this path: it takes an item out of the authority without writing a letter,
so the totals disagree while every name the letters use still matches.

Run it with `OZS_Const.MAX_REPAIRS` temporarily set to 0, so the first
disagreement lands in the give-up branch (measured this way 2026-09-25).

Must show, in order:

```
ERROR: ... the box holds 117 root(s) and 149 entities, the record says 118 and 150
ERROR: ... has been put straight 0 time(s) and still disagrees; no more will be tried this session
```

in the client's log, the notice reaching the player:

```
WARNING: storage: proxy: box <id> refused #0 (#STR_OZS_DRIFT), the server is at v1
```

in `storage.mjs history <id>`, one row an admin will actually see:

```
drift  ... the box holds 117 root(s) and 149 entities, the record says 118 and 150; repairs gave up
```

and then the session **carrying on**: the next turn goes through, and the close
still writes the truth —

```
... the record is being set to what the box holds -- 117 root(s), 149 entity(ies) (the session is ending)
... session <id> ended, 149 entity(ies) released
```

That last part is the point of the branch. The box is not taken away from the
player: every item is in the authority and the authority is fine — what is in
doubt is the bookkeeping about it. Ending the session instead would discard the
authority WITH the items and write nothing (see `OZS_Session.Fail`), so a
player would lose real things over a disagreement about counting.

The cap governs the COUNT path only. The refusal path in `OZS_OpReply` repairs
whatever the count is, and must: a refused letter was never written, so without
the repair the record falls behind and stays behind, and everything done
afterwards is lost if the server goes down. A repair that is merely cosmetic
can be given up; one that is the only way back onto the wire cannot.

Put `MAX_REPAIRS` back to 3 afterwards.

### 6. A turn nobody answers does not shut the box for good

Until 2026-12-02 a turn whose request failed ended the session without giving
its flight back, so the session waited on the wire for good: it stayed in the
list, `flying 1`, and every open after it was refused with `#STR_OZS_OPENING`
("the box is not ready yet") until the server restarted, the bridge answering
everybody else all the while. The stand's log of 2026-11-26 has the whole of
it, from a bridge stopped for another check:

```
17:49:30.911 turn for 961410272-...: rewrite 0 drop 0 add 1
17:49:32.995 ERROR: a turn of box 961410272-... never reached the bridge (code 7)
17:49:32.995 ERROR: session 961410272-... ends: a turn never reached the bridge
17:50:01.198 bridge: answering again
17:51:51.911 oz_storage -> failed: open refused: #STR_OZS_OPENING
17:52:02.910 ... watchers 1 waiting 0 sql v1525/8r/14e flying 1 ... OPEN tree 16
```

Open a box, stop the bridge process, do an ordinary turn at once (the core
counts the bridge as up for a minute after its last answer), read the status,
start the bridge again within the minute.

Must show: the warning once, `... got no answer from the bridge (code 7);
whether it was written is not known, so the box is said again, whole, ...`; a
status that says `lost, said again N`; more turns asked meanwhile standing in
`waiting`; after the bridge is back `the bridge took the whole box ... s after
a turn was lost`, the waiting turns running, and `flying` gone. The record
(`storage.mjs box <id>`) holds what the box holds.

Then the same with the bridge left down: within about a minute the session
must end (`session <id> ends: ...` FOLLOWED BY `session <id> ended, ...`), and
once the bridge is back the box must open.

And a bridge that is there and silent: suspend its process for fifteen seconds
(`NtSuspendProcess`) and do a turn that carries a file, such as an `in`.

Measured 2026-12-02 on the retail stand (1.30.164423), a personal stash holding
a rifle and its magazines, `WaitForRecord` off unless said, the bridge started
out of the working tree:

| run | what happened |
|---|---|
| before the change (the published build) | the rifle out with the bridge stopped: `ends: a turn never reached the bridge`, never `ended`; `flying 1`; the magazine's turn dropped; `open refused: #STR_OZS_OPENING` with the bridge answering again; the rifle in the player's hands AND in the record |
| the same, bridge away 14 s | said again three times, taken 13.8 s after; the magazine's turn and a put-in that had queued ran; the record equals the box, nothing twice |
| the same from the client's own screen (Alt+click), bridge away 9 s | taken 8.7 s after; the screen stays open throughout, "no link to the network" once |
| bridge not coming back | ended by itself 54 s after the lost turn (`the bridge is down`); opens refused with `#STR_OZ_ERR_NO_BRIDGE` meanwhile; the stash opened once the bridge was back |
| bridge suspended, a take-out and a put-in | the turn failed at 10.05 and 10.07 s with code 8; taken 3.9 and 4.3 s after; the lost letter's file gone from the exchange directory |
| `WaitForRecord` on | the magazine stayed in the box, the player told so, the record equals the box |
| a sort, then the screen closed | the box stays unsorted, is taken 13.3 s after, the session ends with its closing write, SQL `closed` |

Not reached: an admin's `close` while a turn is lost (the stand's way to it took
the authority away together with the box).

## Before release

`do=drift` and `do=vanish`, like every other `oz_storage proxy` verb, are
stand-only and must not reach a published build.
