// Admin-tunable numbers, $profile:OpenZone/OZ_Storage.json, loaded through the
// core's config service (defaults written on first boot, quarantine on a broken
// file, migration by Version). Every field has a default and a sane range;
// Validate clamps and warns rather than refusing the file.
class OZS_Settings : OZ_ConfigBase
{
    // FILLING: how much of one server frame the materialisation of a box's
    // contents into its authority may take, and how many entities per second
    // may appear -- the second limit protects the clients next to the box
    // (measured 2026-09-16: 250/s never stalled a client, one 5000-burst
    // did).
    int OpenFrameBudgetMs;
    int OpenItemsPerSecond;
    // FAKE PING, STAND ONLY. Milliseconds added to every operation on its
    // way in -- the whole round trip, on one side, because the player only
    // ever sees the moment the answer arrives. The stand and the client
    // share a machine, so without this the box is judged at a latency no
    // player will ever have. 0 is off, which is what a real server runs.
    //
    // It used to hold the OUTBOUND message back instead, and a built
    // ScriptRPC does not survive the frame it was made in: the box stopped
    // opening (measured 2026-09-25). An operation is a handful of numbers
    // and keeps as long as it likes (OZS_Session.OperateAs).
    int FakePingMs;
    // HOLD THE ITEM UNTIL THE RECORD HAS TAKEN THE TURN. Off by default, which
    // is the design's own choice (§7): the item is handed over in the same
    // frame and the letter is only on its way, so a session that fails
    // afterwards leaves the item with the player AND in the record. On, the
    // hand-out waits for the bridge's answer -- nothing can be duplicated, and
    // the price is one round trip per take-out (measured ~100 ms, and the wire
    // figure in a session's status line says what it is on this server).
    bool WaitForRecord;
    // The PROXY (design 2026-09-24). A box's contents go to one player as
    // chunked RPCs; these say how big a chunk is and how many chunks may
    // leave in one frame. ProxyIdleSeconds is how long an authoritative
    // container waits after the last watcher left before it is let go --
    // THE WARM CACHE: a player who closes the box and opens it again inside
    // that time gets it at once, with no read of the record and no refill.
    // Five minutes by the owner's word (2026-09-26); the price is the memory
    // of idle authorities and a box that stays `open` in SQL for that long,
    // which is where an admin's give or edit is refused.
    int ProxyRowsPerMessage;
    int ProxyMessagesPerFrame;
    int ProxyIdleSeconds;
    // LETTING GO, A FEW A FRAME. When a session ends its authority is
    // deleted, and a sort empties one to refill it; this is how many of its
    // entities go in one frame (OZS_Teardown). All in one frame was the last
    // one-frame burst left once the closing write was paced -- 240 entities
    // for a full large box, and the engine pays for every deletion at the
    // end of that frame.
    int ReleaseDeletesPerFrame;
    bool DebugLog;
    // SWITCHED OFF BEFORE IT GOES IN (owner, 2026-11-26). An item put into the
    // box with a working device anywhere in it -- a radio in the hands, a
    // torch in a backpack's pocket -- has that device switched off on the
    // server first, waits this many milliseconds with nothing else done, and
    // only then crosses: the clients take it off the network a whole
    // synchronisation after they saw it go quiet. A radio taken off the network
    // while it still works stays in the game client's own list of radios as a
    // dangling entry, and the player then hears themselves on it until they
    // reconnect -- a fault of the game, not of a mod (2026-11-26). The device
    // is switched on again the moment the clients no longer know the item, so
    // it lies in the box, and comes out, the way it went in (OZS_Quiet).
    // 0 turns the wait off: items go in at once, as before 2026-11-26.
    int SwitchOffWaitMs;

    // WHAT WENT ON 2026-09-26, with the old scheme: CloseFrameBudgetMs and
    // CloseDeletesPerFrame paced a close job that captured a placed box's
    // cargo into SQL; AutoCloseSeconds closed such a box when nobody touched
    // it; StashIdleSeconds and StashMaxDistance did the same for a physical
    // stash. Under the proxy the placed box never holds anything, a session
    // ends when its last watcher leaves (ProxyIdleSeconds), and the leash
    // that keeps a player near the box is OZS_Const.SESSION_LEASH. A file
    // that still carries those names is read without them. (The pace of a
    // deletion came back under its own name in v7, ReleaseDeletesPerFrame:
    // the old one paced a close job that no longer exists.)

    private static ref OZS_Settings s_Inst;

    override int LatestVersion()
    {
        return 8;
    }

    override void LoadDefaults()
    {
        // 5 ms: the sampling profiler (script-profile.ps1, 200 Hz) merges
        // back-to-back frames of 20 ms into one "freeze" of their sum, and
        // resolves frames of 5 ms (measured 2026-09-16); the jobs need far
        // less per frame anyway (an open at 250/s takes about 2 ms).
        Version = LatestVersion();
        OpenFrameBudgetMs = 5;
        // 500/s measured 2026-09-17 with a client standing at the box: a
        // 1443-item box in 2.9 s, longest server step 2 ms, client frames
        // under 15 ms. 250/s was twice as slow for nothing; 1000/s cut it to
        // 1.5 s but produced one 54 ms server step.
        OpenItemsPerSecond = 500;
        // 40 rows per message and 4 messages a frame: the size is measured
        // (see docs/measurements/2026-09-24), the pace is 160 items a frame,
        // which puts a thousand-item box on a client inside a second without
        // a burst either end would feel.
        ProxyRowsPerMessage = 40;
        ProxyMessagesPerFrame = 4;
        ProxyIdleSeconds = 300;
        // 50 a frame: at the measured cost of a creation (about 0.07 ms an
        // entity, docs/2026-09-16-storage-box-spec.md) a deletion of the
        // same order keeps a frame's share near the 5 ms of the write; a
        // full large box is gone in five frames.
        ReleaseDeletesPerFrame = 50;
        DebugLog = false;
        FakePingMs = 0;
        WaitForRecord = false;
        // One second: the switch-off reaches a client within one network
        // update (a few hundred milliseconds at a real ping) and the client
        // then needs a frame of its own to drop the radio from its list. A
        // second covers both with room, and is still a pause a player reads
        // as the item settling rather than as lag (owner, 2026-11-26: "about
        // a second").
        SwitchOffWaitMs = 1000;
    }

    // A missing number reads as zero rather than as a default, so a field a
    // version did not know is filled here -- otherwise the first Validate
    // would clamp it and warn about a number the admin never wrote.
    override bool Migrate(int from)
    {
        if (from < 3)
        {
            ProxyRowsPerMessage = 40;
            ProxyMessagesPerFrame = 4;
            ProxyIdleSeconds = 20;
        }
        if (from < 4)
        {
            FakePingMs = 0;
            WaitForRecord = false;
        }
        // v4 -> v5 (2026-09-26): the three Viewer* knobs went with the
        // client's vicinity scan. v5 -> v6 (2026-09-26): the five knobs of
        // the old scheme went with it (see the note above). Nothing to fill
        // in either time; a file written earlier still carries the names,
        // and they sit there until the next save rewrites it without them.
        if (from < 7)
        {
            // v6 -> v7 (2026-09-26 evening): the pace of a teardown, and the
            // idle raised from 20 s to five minutes. A file still at the old
            // default takes the new one; a number an admin chose stays.
            ReleaseDeletesPerFrame = 50;
            if (ProxyIdleSeconds == 20)
                ProxyIdleSeconds = 300;
        }
        if (from < 8)
        {
            // v7 -> v8 (2026-11-26): working devices are switched off before
            // they go into the box, and wait this long.
            SwitchOffWaitMs = 1000;
        }
        Version = LatestVersion();
        return true;
    }

    override void Validate(out int warnings)
    {
        warnings = 0;
        if (OpenFrameBudgetMs < 1 || OpenFrameBudgetMs > 100)
        {
            OZ_Log.Warn("storage settings: OpenFrameBudgetMs " + OpenFrameBudgetMs + " is outside 1..100, using 5");
            OpenFrameBudgetMs = 5;
            warnings++;
        }
        if (OpenItemsPerSecond < 10 || OpenItemsPerSecond > 5000)
        {
            OZ_Log.Warn("storage settings: OpenItemsPerSecond " + OpenItemsPerSecond + " is outside 10..5000, using 500");
            OpenItemsPerSecond = 500;
            warnings++;
        }
        if (FakePingMs < 0 || FakePingMs > 2000)
        {
            OZ_Log.Warn("storage settings: FakePingMs " + FakePingMs + " is outside 0..2000, using 0");
            FakePingMs = 0;
            warnings++;
        }
        if (FakePingMs > 0)
            OZ_Log.Warn("storage settings: FakePingMs is " + FakePingMs + " -- every operation is delayed on purpose. This is a stand setting; a live server leaves it at 0");
        if (ProxyRowsPerMessage < 1 || ProxyRowsPerMessage > 200)
        {
            OZ_Log.Warn("storage settings: ProxyRowsPerMessage " + ProxyRowsPerMessage + " is outside 1..200, using 40");
            ProxyRowsPerMessage = 40;
            warnings++;
        }
        if (ProxyMessagesPerFrame < 1 || ProxyMessagesPerFrame > 100)
        {
            OZ_Log.Warn("storage settings: ProxyMessagesPerFrame " + ProxyMessagesPerFrame + " is outside 1..100, using 4");
            ProxyMessagesPerFrame = 4;
            warnings++;
        }
        if (ProxyIdleSeconds < 1 || ProxyIdleSeconds > 3600)
        {
            OZ_Log.Warn("storage settings: ProxyIdleSeconds " + ProxyIdleSeconds + " is outside 1..3600, using 300");
            ProxyIdleSeconds = 300;
            warnings++;
        }
        if (ReleaseDeletesPerFrame < 1 || ReleaseDeletesPerFrame > 5000)
        {
            OZ_Log.Warn("storage settings: ReleaseDeletesPerFrame " + ReleaseDeletesPerFrame + " is outside 1..5000, using 50");
            ReleaseDeletesPerFrame = 50;
            warnings++;
        }
        if (SwitchOffWaitMs < 0 || SwitchOffWaitMs > 10000)
        {
            OZ_Log.Warn("storage settings: SwitchOffWaitMs " + SwitchOffWaitMs + " is outside 0..10000, using 1000");
            SwitchOffWaitMs = 1000;
            warnings++;
        }
        if (SwitchOffWaitMs == 0)
            OZ_Log.Warn("storage settings: SwitchOffWaitMs is 0 -- a working radio put into a box can leave its owner hearing themselves until they reconnect");
    }

    // Defaults until Load() ran (the client never loads the file and never
    // needs anything but the defaults).
    static OZS_Settings Get()
    {
        if (!s_Inst)
        {
            s_Inst = new OZS_Settings();
            s_Inst.LoadDefaults();
        }
        return s_Inst;
    }

    // Server, once, from MissionServer.OnInit.
    static void Load()
    {
        s_Inst = new OZS_Settings();
        s_Inst.LoadDefaults();
        OZ_ConfigLoader<OZS_Settings>.Load(OZS_Const.SETTINGS, OZS_Const.SETTINGS_TAG, s_Inst);
        OZ_Log.SetDebug(s_Inst.DebugLog || OZ_Log.IsDebug());
        string s = "storage settings: budget=" + s_Inst.OpenFrameBudgetMs + "ms rate=" + s_Inst.OpenItemsPerSecond + "/s";
        s = s + " proxy=" + s_Inst.ProxyRowsPerMessage + "x" + s_Inst.ProxyMessagesPerFrame + "/frame idle=" + s_Inst.ProxyIdleSeconds + "s";
        s = s + " release=" + s_Inst.ReleaseDeletesPerFrame + "/frame";
        s = s + " wait_for_record=" + s_Inst.WaitForRecord + " fake_ping=" + s_Inst.FakePingMs + "ms";
        s = s + " switch_off_wait=" + s_Inst.SwitchOffWaitMs + "ms";
        OZ_Log.Info(s);
    }
}
