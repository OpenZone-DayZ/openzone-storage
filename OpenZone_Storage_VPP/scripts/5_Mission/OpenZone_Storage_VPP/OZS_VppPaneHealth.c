// The page «Стан і журнал» of the module «Сховище» (storage.health; board
// StorageHealth.dc.html, report ui/css2layout/ozs_vpp_health.txt): whether all is well
// between the game, the bridge and the database, the boxes the database holds open
// against what the engine says, the settings this server runs with, and the journal of
// the admins' work with the storage, in the game and on the bridge's site.
//
// Asked on show and on «Оновити»: facts (the server's own), health and journal (the
// bridge's) and the list (for the names and what the engine has). The open boxes are the
// bridge's record joined with the engine's live answer: a box the record calls open with
// no session on screen is stuck, and its row leads to the page that frees it.
//
// Members start with OzsHl (fields m_OzsHl): every glue modifies the same class.

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    protected ref OZS_VppFacts m_OzsHlFacts;
    protected ref OZS_VHealth m_OzsHlHealth;
    protected ref OZS_VJournal m_OzsHlJournal;
    protected bool m_OzsHlGotFacts;
    protected bool m_OzsHlGotHealth;
    // The journal's chip (0 all, 1 mine, 2 from the game, 3 from the site) and the typed filter.
    protected int m_OzsHlFrom;
    protected string m_OzsHlFind;
    protected ref OZ_VppFlexRows m_OzsHlOpen;
    protected ref OZ_VppFlexRows m_OzsHlServers;
    protected ref OZ_VppFlexRows m_OzsHlJr;

    // The rooms the board leaves for the two short lists.
    static const int OZS_HL_OPEN_ROWS = 3;
    static const int OZS_HL_SERVER_ROWS = 3;
    static const int OZS_HL_JOURNAL_LIMIT = 150;

    override protected void OzsCreated()
    {
        super.OzsCreated();

        m_OzsHlFacts = new OZS_VppFacts();
        m_OzsHlHealth = new OZS_VHealth();
        m_OzsHlJournal = new OZS_VJournal();
        m_OzsHlGotFacts = false;
        m_OzsHlGotHealth = false;
        m_OzsHlFrom = 0;
        m_OzsHlFind = "";

        // The rows of the open boxes stand in the panel the board draws for them (the
        // converter named neither its frame nor its ground: the inner panel is hl10).
        Widget openHost = OzsW(m_OzsHealthPane, "OzsHlOpen");
        if (!openHost)
            openHost = OzsW(m_OzsHealthPane, "hl10");
        m_OzsHlOpen = new OZ_VppFlexRows(m_Flex, openHost, OZS_LAYOUTS + "ozs_vpp_open_row.layout", "OZS_OpenRow", 537, 40);
        m_OzsHlServers = new OZ_VppFlexRows(m_Flex, OzsW(m_OzsHealthPane, "OzsHlServers"), OZS_LAYOUTS + "ozs_vpp_server_row.layout", "OZS_ServerRow", 539, 20);
        m_OzsHlJr = new OZ_VppFlexRows(m_Flex, OzsW(m_OzsHealthPane, "OzsJrListRows"), OZS_LAYOUTS + "ozs_vpp_journal_row.layout", "OZS_JrRow", 780, 36);
    }

    override protected void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_HEALTH)
            return;
        OzsHlPaintAll();
        OzsHlAsk(false);
    }

    override protected void OzsResized()
    {
        super.OzsResized();
        if (m_OzsHlOpen)
        {
            m_OzsHlOpen.Fit();
            OzsHlPlaceOpen();
        }
        if (m_OzsHlServers)
            m_OzsHlServers.Fit();
        if (m_OzsHlJr)
            m_OzsHlJr.Fit();
    }

    override protected void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown != OZS_PAGE_HEALTH)
            return;
        OzsHlPaintTiles();
        OzsHlPaintOpen();
    }

    override protected void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        if (op == OZS_VppOp.FACTS)
            OzsHlTakeFacts(ok, json);
        else if (op == OZS_VppOp.HEALTH)
            OzsHlTakeHealth(ok, json);
        else if (op == OZS_VppOp.JOURNAL)
            OzsHlTakeJournal(ok, json);
    }

    override protected bool OzsClick(Widget w)
    {
        string n = w.GetName();
        if (n == "BtnOzsHlRefresh")
        {
            OzsHlAsk(true);
            return true;
        }
        if (n == "BtnOzsHlFiles")
        {
            ShowPane("storage.files");
            return true;
        }
        if (n == "BtnOzsJr0" || n == "BtnOzsJr1" || n == "BtnOzsJr2" || n == "BtnOzsJr3")
        {
            string digit = n.Substring(n.Length() - 1, 1);
            m_OzsHlFrom = digit.ToInt();
            OzsHlPaintChips();
            OzsHlPaintJournal();
            return true;
        }
        if (m_OzsHlOpen)
        {
            int i = m_OzsHlOpen.IndexOf(w);
            if (i != -1)
            {
                OzsOpenBox(m_OzsHlOpen.Key(i));
                return true;
            }
        }
        return super.OzsClick(w);
    }

    override protected bool OzsChange(Widget w, bool finished)
    {
        if (w.GetName() == "OzsJrFind")
        {
            m_OzsHlFind = OzsEditText(m_OzsHealthPane, "OzsJrFind");
            OzsHlPaintJournal();
            return true;
        }
        return super.OzsChange(w, finished);
    }

    // ================================================== asking and taking

    // The small answers first: the journal is the big one, and whatever is asked after it
    // waits for it on the way to the game. The list only when it is old or the admin asks.
    protected void OzsHlAsk(bool force)
    {
        OzsAsk(OZS_VppOp.FACTS, "{}");
        OzsAsk(OZS_VppOp.HEALTH, "{}");
        OzsAskList(force);
        OZS_VppJson j = new OZS_VppJson();
        j.PutInt("limit", OZS_HL_JOURNAL_LIMIT);
        OzsAsk(OZS_VppOp.JOURNAL, j.Text());
    }

    protected void OzsHlTakeFacts(bool ok, string json)
    {
        if (!ok)
            return;
        OZS_VppFacts f = new OZS_VppFacts();
        string err;
        if (!JsonFileLoader<OZS_VppFacts>.LoadData(json, f, err))
        {
            OZ_Log.Warn("storage vpp: the facts did not read: " + err);
            return;
        }
        m_OzsHlFacts = f;
        m_OzsHlGotFacts = true;
        if (m_Shown == OZS_PAGE_HEALTH)
        {
            OzsHlPaintTiles();
            OzsHlPaintSettings();
        }
    }

    protected void OzsHlTakeHealth(bool ok, string json)
    {
        // A bridge that did not answer leaves nothing to show: the tiles say so.
        m_OzsHlGotHealth = false;
        m_OzsHlHealth = new OZS_VHealth();
        if (ok)
        {
            OZS_VHealth h = new OZS_VHealth();
            string err;
            if (JsonFileLoader<OZS_VHealth>.LoadData(json, h, err))
            {
                m_OzsHlHealth = h;
                m_OzsHlGotHealth = true;
            }
            else
                OZ_Log.Warn("storage vpp: the health did not read: " + err);
        }
        if (m_Shown == OZS_PAGE_HEALTH)
        {
            OzsHlPaintTiles();
            OzsHlPaintOpen();
            OzsHlPaintServers();
        }
    }

    protected void OzsHlTakeJournal(bool ok, string json)
    {
        m_OzsHlJournal = new OZS_VJournal();
        if (ok)
        {
            OZS_VJournal jr = new OZS_VJournal();
            string err;
            if (JsonFileLoader<OZS_VJournal>.LoadData(json, jr, err))
                m_OzsHlJournal = jr;
            else
                OZ_Log.Warn("storage vpp: the journal did not read: " + err);
        }
        if (m_Shown == OZS_PAGE_HEALTH)
            OzsHlPaintJournal();
    }

    // ================================================== painting

    protected void OzsHlPaintAll()
    {
        OzsHlPaintTiles();
        OzsHlPaintOpen();
        OzsHlPaintServers();
        OzsHlPaintSettings();
        OzsHlPaintChips();
        OzsHlPaintJournal();
    }

    protected void OzsHlTile(int n, string cap, string val, int colour, string sub)
    {
        string d = n.ToString();
        string capName = "OzsHlTileCap" + d;
        string valName = "OzsHlTileVal" + d;
        string subName = "OzsHlTileSub" + d;
        OzsSet(m_OzsHealthPane, capName, cap);
        OzsSetColor(m_OzsHealthPane, valName, val, colour);
        OzsSetRich(m_OzsHealthPane, subName, sub);
    }

    // What the engine has by size, as the board writes it: «малих 1, середніх 1, ...».
    protected string OzsHlSizes()
    {
        int small = 0;
        int medium = 0;
        int large = 0;
        int fridge = 0;
        int other = 0;
        for (int i = 0; i < m_OzsLive.boxes.Count(); i++)
        {
            OZS_VBox b = OzsFindBox(m_OzsLive.boxes[i].id);
            string cls = "";
            if (b)
                cls = b.cls;
            if (cls == "OZ_StorageBox_Small")
                small++;
            else if (cls == "OZ_StorageBox_Medium")
                medium++;
            else if (cls == "OZ_StorageBox_Large")
                large++;
            else if (cls == "OZ_StorageBox_Fridge")
                fridge++;
            else
                other++;
        }
        string text = "";
        text = OzsHlJoin(text, "#STR_OZS_VPP_HL_SZ_SMALL", small);
        text = OzsHlJoin(text, "#STR_OZS_VPP_HL_SZ_MEDIUM", medium);
        text = OzsHlJoin(text, "#STR_OZS_VPP_HL_SZ_LARGE", large);
        text = OzsHlJoin(text, "#STR_OZS_VPP_HL_SZ_FRIDGE", fridge);
        text = OzsHlJoin(text, "#STR_OZS_VPP_HL_SZ_OTHER", other);
        return text;
    }

    protected string OzsHlJoin(string text, string key, int n)
    {
        if (n <= 0)
            return text;
        string num = n.ToString();
        string part = OZS_VppText.Fill(key, num);
        if (text == "")
            return part;
        return text + ", " + part;
    }

    protected void OzsHlPaintTiles()
    {
        int ink = OZS_VppText.Ink();
        int muted = OZS_VppText.Muted();
        int ok = OZS_VppText.Ok();
        int bad = OZS_VppText.Bad();
        int alert = OZS_VppText.Alert();

        // The bridge: the server's own word, and the site's sign-in from the bridge.
        string capBridge = "#STR_OZS_VPP_HL_T_BRIDGE";
        if (!m_OzsHlGotFacts)
            OzsHlTile(0, capBridge, "—", muted, "");
        else
        {
            string bridgeSub = "#STR_OZS_VPP_HL_T_NO_HEALTH";
            if (m_OzsHlGotHealth)
            {
                bridgeSub = "#STR_OZS_VPP_HL_T_AUTH_OFF";
                if (m_OzsHlHealth.auth)
                    bridgeSub = "#STR_OZS_VPP_HL_T_AUTH_ON";
            }
            if (m_OzsHlFacts.bridge)
                OzsHlTile(0, capBridge, "#STR_OZS_VPP_HL_T_UP", ok, bridgeSub);
            else
                OzsHlTile(0, capBridge, "#STR_OZS_VPP_HL_T_DOWN", bad, bridgeSub);
        }

        // The exchange of records.
        string capXchg = "#STR_OZS_VPP_HL_T_XCHG";
        if (!m_OzsHlGotHealth)
            OzsHlTile(1, capXchg, "—", muted, "");
        else if (m_OzsHlHealth.xchg)
            OzsHlTile(1, capXchg, "#STR_OZS_VPP_HL_T_XCHG_ON", ok, "#STR_OZS_VPP_HL_T_XCHG_ON_SUB");
        else
            OzsHlTile(1, capXchg, "#STR_OZS_VPP_HL_T_XCHG_OFF", alert, "#STR_OZS_VPP_HL_T_XCHG_OFF_SUB");

        // The server's start, and what the game named to the bridge then.
        string capBoot = "#STR_OZS_VPP_HL_T_BOOT";
        string bootVal = "—";
        if (m_OzsList.boot != "")
            bootVal = OZS_VppText.Stamp(m_OzsList.boot);
        string bootSub = "";
        if (m_OzsHlGotFacts)
        {
            if (m_OzsHlFacts.boot)
            {
                string nb = OZS_VppText.Count(m_OzsHlFacts.boxes, "STR_OZS_VPP_HL_N_BOXES");
                string nl = OZS_VppText.Count(m_OzsHlFacts.lockers, "STR_OZS_VPP_HL_N_LOCKERS");
                bootSub = OZS_VppText.Fill("#STR_OZS_VPP_HL_T_BOOT_SUB", nb, nl);
            }
            else
                bootSub = "#STR_OZS_VPP_HL_T_NO_BOOT";
        }
        OzsHlTile(2, capBoot, bootVal, ink, bootSub);

        // The boxes and lockers the engine has now.
        string capWorld = "#STR_OZS_VPP_HL_T_WORLD";
        if (!m_OzsHlGotFacts)
            OzsHlTile(3, capWorld, "—", muted, "");
        else
        {
            string cb = m_OzsHlFacts.boxes.ToString();
            string cl = m_OzsHlFacts.lockers.ToString();
            string worldVal = OZS_VppText.Fill("#STR_OZS_VPP_HL_T_WORLD_VAL", cb, cl);
            OzsHlTile(3, capWorld, worldVal, ink, OzsHlSizes());
        }

        // The sessions on screen now.
        string capOpen = "#STR_OZS_VPP_HL_T_OPEN";
        if (!m_OzsHlGotFacts)
            OzsHlTile(4, capOpen, "—", muted, "");
        else
        {
            string ns = OZS_VppText.Count(m_OzsHlFacts.sessions, "STR_OZS_VPP_HL_N_SESSIONS");
            string np = OZS_VppText.Count(m_OzsHlFacts.watchers, "STR_OZS_VPP_HL_N_PLAYERS");
            int warm = m_OzsHlFacts.ProxyIdleSeconds / 60;
            string warmText = warm.ToString();
            string openSub = OZS_VppText.Fill("#STR_OZS_VPP_HL_T_OPEN_SUB", np, warmText);
            OzsHlTile(4, capOpen, ns, ink, openSub);
        }

        // The database and what its next clean-up takes.
        string capDb = "#STR_OZS_VPP_HL_T_DB";
        if (!m_OzsHlGotHealth)
            OzsHlTile(5, capDb, "—", muted, "");
        else
        {
            string mb = OZS_VppText.Dec(m_OzsHlHealth.dbMb);
            string dbVal = OZS_VppText.Fill("#STR_OZS_VPP_HL_T_DB_VAL", mb);
            string kv = OZS_VppText.Count(m_OzsHlHealth.keepVersions, "STR_OZS_VPP_N_VERSIONS");
            string ke = OZS_VppText.Count(m_OzsHlHealth.keepEvents, "STR_OZS_VPP_HL_N_EVENTS");
            string dbSub = OZS_VppText.Fill("#STR_OZS_VPP_HL_T_DB_SUB", kv, ke);
            OzsHlTile(5, capDb, dbVal, ink, dbSub);
        }
    }

    // Whether a session runs on a box the record calls open: someone looks at it in the
    // game (a stash has its own live entry).
    protected bool OzsHlRuns(string id)
    {
        if (OzsWatchers(id) != "")
            return true;
        return OzsLiveStash(id) != null;
    }

    // The boxes the database holds open: the stuck first, then the ones with a session.
    protected void OzsHlPaintOpen()
    {
        if (!m_OzsHlOpen)
            return;
        m_OzsHlOpen.Clear();
        int i;
        for (i = 0; i < m_OzsHlHealth.open.Count() && m_OzsHlOpen.Count() < OZS_HL_OPEN_ROWS; i++)
        {
            if (!OzsHlRuns(m_OzsHlHealth.open[i].id))
                OzsHlOpenRow(m_OzsHlHealth.open[i], false);
        }
        int k;
        for (k = 0; k < m_OzsHlHealth.open.Count() && m_OzsHlOpen.Count() < OZS_HL_OPEN_ROWS; k++)
        {
            if (OzsHlRuns(m_OzsHlHealth.open[k].id))
                OzsHlOpenRow(m_OzsHlHealth.open[k], true);
        }
        m_OzsHlOpen.Fit();
        OzsHlPlaceOpen();
    }

    protected void OzsHlOpenRow(OZS_VOpen o, bool runs)
    {
        Widget row = m_OzsHlOpen.Add(o.id);
        if (!row)
            return;

        OZS_VBox b = OzsFindBox(o.id);
        string name = OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(o.id));
        if (b && b.kind == "stash")
        {
            string owner = b.ownerName;
            if (owner == "")
                owner = OZS_VppText.Tag(o.id);
            name = OZS_VppText.Fill("#STR_OZS_VPP_STASH_OF", owner);
            OZS_VLocker lk = OzsFindLocker(b.anchor);
            if (lk && lk.name != "")
                name = name + " · " + lk.name;
        }
        else if (b)
        {
            name = OZS_VppText.Title(b);
            if (b.name != "")
                name = name + " · " + OZS_VppText.Tag(o.id);
        }

        string why;
        string seen;
        int whyColour = OZS_VppText.Bad();
        int dotColour = OZS_VppText.Bad();
        string go = "#STR_OZS_VPP_HL_GO_FIX";
        if (runs)
        {
            string who = OzsWatchers(o.id);
            why = "#STR_OZS_VPP_HL_RUNS_NOBODY";
            if (who != "")
                why = OZS_VppText.Fill("#STR_OZS_VPP_HL_RUNS", who);
            whyColour = OZS_VppText.Ok();
            dotColour = OZS_VppText.Accent();
            go = "#STR_OZS_VPP_HL_GO_OPEN";
            string stamp = OZS_VppText.Stamp(o.seen);
            seen = "—";
            if (stamp != "—")
                seen = stamp.Substring(6, 5);
        }
        else
        {
            why = "#STR_OZS_VPP_HL_STUCK_NO_SESSION";
            if (b && b.kind != "stash" && b.world == "no" && !OzsInWorldNow(o.id))
                why = OZS_VppText.Fill("#STR_OZS_VPP_HL_STUCK_ABSENT", OZS_VppText.Stamp(b.seen));
            seen = OZS_VppText.Day(o.seen);
        }

        OzsSet(row, "OpenRowName", name);
        OzsSetColor(row, "OpenRowWhy", why, whyColour);
        OzsSet(row, "OpenRowSeen", seen);
        ImageWidget dot = ImageWidget.Cast(row.FindAnyWidget("OpenRowDot"));
        if (dot)
            dot.SetColor(dotColour);
        Widget goBtn = row.FindAnyWidget("OpenRowGo");
        if (goBtn)
        {
            Widget c = goBtn.GetChildren();
            while (c)
            {
                TextWidget t = TextWidget.Cast(c);
                if (t)
                {
                    t.SetText(OZS_VppText.Tr(go));
                    break;
                }
                c = c.GetSibling();
            }
        }
    }

    // The rows of the open boxes stand one under another in their panel (a plain frame,
    // not a spacer).
    protected void OzsHlPlaceOpen()
    {
        float step = m_OzsHlOpen.RowHeight();
        for (int i = 0; i < m_OzsHlOpen.Count(); i++)
        {
            Widget row = m_OzsHlOpen.Row(i);
            if (row)
                row.SetPos(0, i * step);
        }
    }

    protected void OzsHlPaintServers()
    {
        if (!m_OzsHlServers)
            return;
        m_OzsHlServers.Clear();
        for (int i = 0; i < m_OzsHlHealth.servers.Count() && i < OZS_HL_SERVER_ROWS; i++)
        {
            OZS_VServer s = m_OzsHlHealth.servers[i];
            Widget row = m_OzsHlServers.Add(s.id);
            if (!row)
                continue;
            // On the admin's clock, like every other moment in the window.
            string at = OZS_VppText.Stamp(s.at);
            OzsSet(row, "SrvRowId", s.id);
            OzsSet(row, "SrvRowAt", OZS_VppText.Fill("#STR_OZS_VPP_HL_POLL", at));
            ImageWidget dot = ImageWidget.Cast(row.FindAnyWidget("SrvRowDot"));
            if (dot)
                dot.SetColor(OZS_VppText.Ok());
        }
        m_OzsHlServers.Fit();
    }

    protected string OzsHlYesNo(bool v)
    {
        if (v)
            return "#STR_OZS_VPP_YES";
        return "#STR_OZS_VPP_NO";
    }

    protected void OzsHlSetting(int n, string key, string val)
    {
        string d = n.ToString();
        string keyName = "OzsHlSetKey" + d;
        string valName = "OzsHlSetVal" + d;
        OzsSet(m_OzsHealthPane, keyName, key);
        OzsSet(m_OzsHealthPane, valName, val);
    }

    protected void OzsHlPaintSettings()
    {
        string none = "—";
        if (!m_OzsHlGotFacts)
        {
            array<string> names = {"ProxyIdleSeconds", "OpenItemsPerSecond", "OpenFrameBudgetMs", "ProxyRowsPerMessage", "ProxyMessagesPerFrame", "ReleaseDeletesPerFrame", "WaitForRecord", "SwitchOffWaitMs", "FakePingMs", "DebugLog"};
            for (int i = 0; i < 10; i++)
                OzsHlSetting(i, names[i], none);
            return;
        }
        OZS_VppFacts f = m_OzsHlFacts;
        OzsHlSetting(0, "ProxyIdleSeconds", f.ProxyIdleSeconds.ToString());
        OzsHlSetting(1, "OpenItemsPerSecond", f.OpenItemsPerSecond.ToString());
        OzsHlSetting(2, "OpenFrameBudgetMs", f.OpenFrameBudgetMs.ToString());
        OzsHlSetting(3, "ProxyRowsPerMessage", f.ProxyRowsPerMessage.ToString());
        OzsHlSetting(4, "ProxyMessagesPerFrame", f.ProxyMessagesPerFrame.ToString());
        OzsHlSetting(5, "ReleaseDeletesPerFrame", f.ReleaseDeletesPerFrame.ToString());
        OzsHlSetting(6, "WaitForRecord", OzsHlYesNo(f.WaitForRecord));
        OzsHlSetting(7, "SwitchOffWaitMs", f.SwitchOffWaitMs.ToString());
        OzsHlSetting(8, "FakePingMs", f.FakePingMs.ToString());
        OzsHlSetting(9, "DebugLog", OzsHlYesNo(f.DebugLog));
    }

    // ================================================== the journal

    protected void OzsHlPaintChips()
    {
        array<string> keys = {"#STR_OZS_VPP_HL_JR_ALL", "#STR_OZS_VPP_HL_JR_MINE", "#STR_OZS_VPP_HL_JR_GAME", "#STR_OZS_VPP_HL_JR_SITE"};
        for (int c = 0; c < 4; c++)
        {
            string digit = c.ToString();
            string btnName = "BtnOzsJr" + digit;
            int ink = OZS_VppText.Muted();
            int ground = OZS_VppText.Panel();
            int edge = OZS_VppText.Edge();
            if (c == m_OzsHlFrom)
            {
                ink = OZS_VppText.Ink();
                ground = OZS_VppText.Picked();
                edge = OZS_VppText.Picked();
            }
            Widget btn = OzsW(m_OzsHealthPane, btnName);
            OZ_VppFlex.Paint(btn, btnName + "Bg", ground);
            OZ_VppFlex.Paint(btn, btnName + "Edge", edge);
            OzsSetColor(m_OzsHealthPane, "BtnOzsJrText" + digit, keys[c], ink);
        }
    }

    // My name as the journal writes the admin of this window.
    protected string OzsHlMyAdmin()
    {
        Man me = GetGame().GetPlayer();
        if (!me)
            return "";
        PlayerIdentity who = me.GetIdentity();
        if (!who)
            return "";
        return who.GetName() + OZS_VppOp.ADMIN_TAIL;
    }

    // The box a line is about, as the list names it.
    protected string OzsHlBoxOf(OZS_VEvent e)
    {
        if (e.boxName != "")
            return e.boxName;
        if (e.box != "")
            return OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(e.box));
        return "—";
    }

    protected void OzsHlPaintJournal()
    {
        if (!m_OzsHlJr)
            return;
        m_OzsHlJr.Clear();

        string mine = OzsHlMyAdmin();
        string needle = m_OzsHlFind;
        needle.TrimInPlace();
        needle.ToLower();

        for (int i = 0; i < m_OzsHlJournal.events.Count() && m_OzsHlJr.Count() < OZS_HL_JOURNAL_LIMIT; i++)
        {
            OZS_VEvent e = m_OzsHlJournal.events[i];
            bool fromGame = OZS_VppText.FromGame(e.admin);
            if (m_OzsHlFrom == 1 && e.admin != mine)
                continue;
            if (m_OzsHlFrom == 2 && !fromGame)
                continue;
            if (m_OzsHlFrom == 3 && fromGame)
                continue;

            string adminName = OZS_VppText.AdminOnly(e.admin);
            string act = OZS_VppText.Kind(e.kind);
            string boxText = OzsHlBoxOf(e);
            if (needle != "")
            {
                string hay = adminName + " " + act + " " + boxText + " " + e.note;
                hay.ToLower();
                if (hay.IndexOf(needle) == -1)
                    continue;
            }

            string key = e.id.ToString();
            Widget row = m_OzsHlJr.Add(key);
            if (!row)
                continue;
            string via = "";
            if (e.admin != "")
            {
                via = "#STR_OZS_VPP_FROM_SITE";
                if (fromGame)
                    via = "#STR_OZS_VPP_FROM_GAME";
            }
            OzsSet(row, "JrRowWhen", OZS_VppText.Stamp(e.at));
            OzsSet(row, "JrRowAdmin", adminName);
            OzsSet(row, "JrRowFrom", via);
            OzsSet(row, "JrRowAct", act);
            OzsSet(row, "JrRowBox", boxText);
            OzsSet(row, "JrRowNote", e.note);
        }
        m_OzsHlJr.Fit();
    }
}

#endif
#endif
#endif
