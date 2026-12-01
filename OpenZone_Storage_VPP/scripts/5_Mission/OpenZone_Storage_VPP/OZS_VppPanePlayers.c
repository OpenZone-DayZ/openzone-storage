// The page Гравці of the module «Сховище» (design docs/specs/2026-12-01-openzone-storage-vpp-design.md
// §7, §8): what a player put, took and placed -- his boxes, his stashes, all his moves in
// storage. The list holds who is online and who the list of boxes names; a Steam ID typed
// in full finds anyone.
//
// A layer of OZ_VppAdminMenu (OZS_VppPane.c is the base): members start with OzsPl.
// The board is StoragePlayers.dc.html; ui/css2layout/ozs_vpp_players.txt names the widgets.

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    // The list's two row templates share one host: captions and players, in the order made.
    protected ref OZ_VppFlexRows m_OzsPlCaps;
    protected ref OZ_VppFlexRows m_OzsPlRowsP;
    protected ref OZ_VppFlexRows m_OzsPlEv;
    protected ref OZS_VPlayerAnswer m_OzsPlData;
    // The player on the card, the texts of the two search fields, the kind select (0 all,
    // 1 took, 2 put, 3 placed and removed), and the box each place chip opens.
    protected string m_OzsPlUid;
    protected string m_OzsPlSeek;
    protected string m_OzsPlEvSeek;
    protected int m_OzsPlKind;
    protected ref array<string> m_OzsPlPlaceIds;
    // Ticks left to lay the card's head line out again (a text is measured after a pass).
    protected int m_OzsPlFitTries;

    override protected void OzsCreated()
    {
        super.OzsCreated();
        m_OzsPlFitTries = 0;
        m_OzsPlData = new OZS_VPlayerAnswer();
        m_OzsPlUid = "";
        m_OzsPlSeek = "";
        m_OzsPlEvSeek = "";
        m_OzsPlKind = 0;
        m_OzsPlPlaceIds = new array<string>();
        if (!m_OzsPlayersPane)
            return;
        Widget host = m_OzsPlayersPane.FindAnyWidget("OzsPlListRows");
        m_OzsPlCaps = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_player_cap.layout", "OZS_PlayerCap", 307, 22);
        m_OzsPlRowsP = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_player_row.layout", "OZS_PlayerRow", 307, 40);
        m_OzsPlEv = new OZ_VppFlexRows(m_Flex, m_OzsPlayersPane.FindAnyWidget("OzsPlEvListRows"), OZS_LAYOUTS + "ozs_vpp_player_event_row.layout", "OZS_PlEvRow", 1020, 34);
        OzsPlBuild();
    }

    override protected void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_PLAYERS)
            return;
        OzsAskOnline();
        OzsAskList(false);
        if (m_OzsPlayerUid != "")
        {
            string uid = m_OzsPlayerUid;
            m_OzsPlayerUid = "";
            OzsPlPick(uid);
            return;
        }
        if (m_OzsPlUid != "")
            OzsPlAskPlayer();
        OzsPlBuild();
    }

    // The card's head line: the name as wide as its words, the Steam ID chip after it,
    // then the state dot and the state (the template holds the board's short sample).
    override protected void OzsTicked()
    {
        super.OzsTicked();
        if (m_Shown != OZS_PAGE_PLAYERS || m_OzsPlFitTries <= 0 || !m_OzsPlayersPane)
            return;
        m_OzsPlFitTries = m_OzsPlFitTries - 1;
        float s = OZ_VppFlex.Scale();
        Widget p = m_OzsPlayersPane;
        OzsPlAfter(p, "OzsPlName", "OzsPlUidChip", 12 * s);
        Widget chip = OzsW(p, "OzsPlUidChip");
        Widget chipBg = OzsW(p, "OzsPlUidChipBg");
        TextWidget chipText = TextWidget.Cast(OzsW(p, "OzsPlUid"));
        if (chip && chipText)
            OZ_VppFlex.Hug(chip, chipBg, chipText, 8 * s);
        OzsPlAfter(p, "OzsPlUidChip", "OzsPlStateDot", 12 * s);
        OzsPlAfter(p, "OzsPlStateDot", "OzsPlState", 6 * s);
    }

    protected void OzsPlAfter(Widget root, string first, string second, float gap)
    {
        Widget a = OzsW(root, first);
        Widget b = OzsW(root, second);
        if (!a || !b)
            return;
        float ax;
        float ay;
        float aw;
        float ah;
        a.GetPos(ax, ay);
        a.GetSize(aw, ah);
        TextWidget t = TextWidget.Cast(a);
        if (t)
        {
            int tw = OZ_VppFlex.TextWidth(t);
            if (tw > 0)
            {
                aw = tw;
                t.SetSize(aw + 2, ah);
            }
        }
        float bx;
        float by;
        b.GetPos(bx, by);
        b.SetPos(ax + aw + gap, by);
    }

    override protected void OzsResized()
    {
        super.OzsResized();
        m_OzsPlFitTries = 20;
        if (m_OzsPlCaps)
            m_OzsPlCaps.Fit();
        if (m_OzsPlRowsP)
            m_OzsPlRowsP.Fit();
        if (m_OzsPlEv)
            m_OzsPlEv.Fit();
    }

    override protected void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown != OZS_PAGE_PLAYERS)
            return;
        // Nobody picked yet: the first one the list names.
        if (m_OzsPlUid == "")
        {
            string first = OzsPlFirst();
            if (first != "")
            {
                OzsPlPick(first);
                return;
            }
        }
        OzsPlBuild();
    }

    override protected void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        if (op != OZS_VppOp.PLAYER || !ok)
            return;
        OZS_VPlayerAnswer d = new OZS_VPlayerAnswer();
        string err;
        if (!JsonFileLoader<OZS_VPlayerAnswer>.LoadData(json, d, err))
        {
            OZ_Log.Warn("storage vpp: a player did not read: " + err);
            return;
        }
        // A late answer for a player the admin has left is dropped.
        if (d.uid != m_OzsPlUid)
            return;
        m_OzsPlData = d;
        OzsPlBuild();
    }

    override protected bool OzsChange(Widget w, bool finished)
    {
        if (m_OzsPlayersPane && w)
        {
            string name = w.GetName();
            if (name == "OzsPlFind")
            {
                m_OzsPlSeek = OzsEditText(m_OzsPlayersPane, "OzsPlFind");
                OzsPlBuildList();
                return true;
            }
            if (name == "OzsPlEvFind")
            {
                m_OzsPlEvSeek = OzsEditText(m_OzsPlayersPane, "OzsPlEvFind");
                OzsPlEvents();
                return true;
            }
        }
        return super.OzsChange(w, finished);
    }

    // A button (or the text on it) by its name.
    protected bool OzsPlIs(Widget w, string name)
    {
        if (w.GetName() == name)
            return true;
        Widget par = w.GetParent();
        if (!par)
            return false;
        return par.GetName() == name;
    }

    override protected bool OzsClick(Widget w)
    {
        if (!m_OzsPlayersPane || !w)
            return super.OzsClick(w);
        if (OzsPlIs(w, "BtnOzsPlRefresh"))
        {
            OzsAskOnline();
            OzsAskList(true);
            if (m_OzsPlUid != "")
                OzsPlAskPlayer();
            return true;
        }
        if (OzsPlIs(w, "BtnOzsPlCore"))
        {
            ShowPane("players");
            return true;
        }
        if (OzsPlIs(w, "BtnOzsPlKind"))
        {
            m_OzsPlKind = (m_OzsPlKind + 1) % 4;
            OzsPlKindLabel();
            OzsPlEvents();
            return true;
        }
        for (int n = 0; n < 6; n++)
        {
            string btn = "BtnOzsPlPlaceOpen" + n.ToString();
            if (OzsPlIs(w, btn))
            {
                if (n < m_OzsPlPlaceIds.Count())
                    OzsOpenBox(m_OzsPlPlaceIds[n]);
                return true;
            }
        }
        if (m_OzsPlRowsP)
        {
            int at = m_OzsPlRowsP.IndexOf(w);
            if (at != -1)
            {
                OzsPlPick(m_OzsPlRowsP.Key(at));
                return true;
            }
        }
        return super.OzsClick(w);
    }

    // ================================================== who is who

    protected void OzsPlAskPlayer()
    {
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("uid", m_OzsPlUid);
        OzsAsk(OZS_VppOp.PLAYER, j.Text());
    }

    protected void OzsPlPick(string uid)
    {
        m_OzsPlUid = uid;
        m_OzsPlData = new OZS_VPlayerAnswer();
        OzsPlAskPlayer();
        OzsPlBuild();
    }

    protected OZS_VppPlayer OzsPlOnline(string uid)
    {
        for (int i = 0; i < m_OzsOnline.players.Count(); i++)
        {
            if (m_OzsOnline.players[i].uid == uid)
                return m_OzsOnline.players[i];
        }
        return null;
    }

    // The name a player goes by: the game's, else the list's, else the answer's.
    protected string OzsPlNameOf(string uid)
    {
        OZS_VppPlayer on = OzsPlOnline(uid);
        if (on && on.name != "")
            return on.name;
        int i;
        int j;
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            if (b.by == uid && b.byName != "")
                return b.byName;
        }
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            if (l.by == uid && l.byName != "")
                return l.byName;
            for (j = 0; j < l.stashes.Count(); j++)
            {
                if (l.stashes[j].owner == uid && l.stashes[j].ownerName != "")
                    return l.stashes[j].ownerName;
            }
        }
        if (m_OzsPlData.uid == uid && m_OzsPlData.name != "")
            return m_OzsPlData.name;
        return "";
    }

    protected string OzsPlLabel(string uid)
    {
        string name = OzsPlNameOf(uid);
        if (name == "")
            return uid;
        return name;
    }

    // A player not online, once, with the name the list gave him.
    protected void OzsPlNote(array<string> us, array<string> ns, string uid, string name)
    {
        if (uid == "" || OzsPlOnline(uid))
            return;
        int at = us.Find(uid);
        if (at == -1)
        {
            us.Insert(uid);
            ns.Insert(name);
            return;
        }
        if (ns[at] == "" && name != "")
            ns.Set(at, name);
    }

    // The players the list of boxes names, not online.
    protected void OzsPlRecent(array<string> us, array<string> ns)
    {
        int i;
        int j;
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            OzsPlNote(us, ns, b.by, b.byName);
        }
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            OzsPlNote(us, ns, l.by, l.byName);
            for (j = 0; j < l.stashes.Count(); j++)
            {
                OZS_VStash st = l.stashes[j];
                OzsPlNote(us, ns, st.owner, st.ownerName);
            }
        }
    }

    // The first online player, else the first one the list names; empty when none.
    protected string OzsPlFirst()
    {
        if (m_OzsOnline.players.Count() > 0)
            return m_OzsOnline.players[0].uid;
        array<string> us = new array<string>();
        array<string> ns = new array<string>();
        OzsPlRecent(us, ns);
        if (us.Count() > 0)
            return us[0];
        return "";
    }

    protected int OzsPlBoxCount(string uid)
    {
        int n = 0;
        for (int i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            if (m_OzsList.boxes[i].by == uid)
                n++;
        }
        return n;
    }

    protected int OzsPlStashCount(string uid)
    {
        int n = 0;
        int i;
        int j;
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            for (j = 0; j < l.stashes.Count(); j++)
            {
                if (l.stashes[j].owner == uid)
                    n++;
            }
        }
        return n;
    }

    // «1 скриня · 2 схрони»; — when he has none.
    protected string OzsPlFacts(string uid)
    {
        int boxes = OzsPlBoxCount(uid);
        int stashes = OzsPlStashCount(uid);
        string line = "";
        if (boxes > 0)
            line = OZS_VppText.Count(boxes, "STR_OZS_VPP_PL_N_BOXES");
        if (stashes > 0)
        {
            if (line != "")
                line = line + " · ";
            line = line + OZS_VppText.Count(stashes, "STR_OZS_VPP_N_STASHES");
        }
        if (line == "")
            return "—";
        return line;
    }

    protected bool OzsPlMatch(string uid, string name)
    {
        string q = m_OzsPlSeek;
        q.TrimInPlace();
        q.ToLower();
        if (q == "")
            return true;
        string low = name;
        low.ToLower();
        if (low.IndexOf(q) != -1)
            return true;
        return uid.IndexOf(q) != -1;
    }

    // Seventeen digits: a Steam ID.
    protected bool OzsPlIsSteamId(string t)
    {
        if (t.Length() != 17)
            return false;
        string digits = "0123456789";
        for (int i = 0; i < 17; i++)
        {
            string ch = t.Substring(i, 1);
            if (digits.IndexOf(ch) == -1)
                return false;
        }
        return true;
    }

    // ================================================== the page

    protected void OzsPlBuild()
    {
        OzsPlBuildList();
        OzsPlCard();
    }

    // The list: «ОНЛАЙН · N» and the online players, then «НЕДАВНО В СХОВИЩІ» and the rest.
    protected void OzsPlBuildList()
    {
        if (!m_OzsPlayersPane || !m_OzsPlCaps || !m_OzsPlRowsP)
            return;
        int i;
        m_OzsPlCaps.Clear();
        m_OzsPlRowsP.Clear();

        array<string> ou = new array<string>();
        array<string> on = new array<string>();
        for (i = 0; i < m_OzsOnline.players.Count(); i++)
        {
            OZS_VppPlayer p = m_OzsOnline.players[i];
            if (OzsPlMatch(p.uid, p.name) && ou.Find(p.uid) == -1)
            {
                ou.Insert(p.uid);
                on.Insert(p.name);
            }
        }

        array<string> ru = new array<string>();
        array<string> rn = new array<string>();
        OzsPlRecent(ru, rn);
        // The card's player and a Steam ID typed in full are on the list as they are.
        if (m_OzsPlUid != "")
            OzsPlNote(ru, rn, m_OzsPlUid, OzsPlNameOf(m_OzsPlUid));
        string typed = m_OzsPlSeek;
        typed.TrimInPlace();
        if (OzsPlIsSteamId(typed))
            OzsPlNote(ru, rn, typed, OzsPlNameOf(typed));
        array<string> fu = new array<string>();
        array<string> fn = new array<string>();
        for (i = 0; i < ru.Count(); i++)
        {
            string name = rn[i];
            if (name == "")
                name = ru[i];
            if (OzsPlMatch(ru[i], name))
            {
                fu.Insert(ru[i]);
                fn.Insert(name);
            }
        }

        string cnt = ou.Count().ToString();
        Widget cap = m_OzsPlCaps.Add("online");
        if (cap)
            OzsSet(cap, "PlCapText", OZS_VppText.Fill("#STR_OZS_VPP_PL_CAP_ONLINE", cnt));
        for (i = 0; i < ou.Count() && i < 300; i++)
        {
            string onlineUid = ou[i];
            string onlineName = on[i];
            OzsPlRow(onlineUid, onlineName, true);
        }
        if (fu.Count() > 0)
        {
            Widget cap2 = m_OzsPlCaps.Add("recent");
            if (cap2)
                OzsSet(cap2, "PlCapText", "#STR_OZS_VPP_PL_CAP_RECENT");
            for (i = 0; i < fu.Count() && i < 300; i++)
            {
                string pastUid = fu[i];
                string pastName = fn[i];
                OzsPlRow(pastUid, pastName, false);
            }
        }
        m_OzsPlCaps.Fit();
        m_OzsPlRowsP.Fit();
        OzsPlPaintRows();
    }

    protected void OzsPlRow(string uid, string name, bool online)
    {
        Widget row = m_OzsPlRowsP.Add(uid);
        if (!row)
            return;
        string facts = OzsPlFacts(uid);
        if (online && facts == "—")
            facts = "";
        OzsSet(row, "PlRowName", name);
        OzsSet(row, "PlRowFacts", facts);
        Widget dot = OzsW(row, "PlRowDot");
        if (dot)
        {
            if (online)
                dot.SetColor(OZS_VppText.Ok());
            else
                dot.SetColor(OZS_VppText.Faint());
        }
    }

    // The picked player's row: accent frame and ground; the rest the plain ground.
    protected void OzsPlPaintRows()
    {
        if (!m_OzsPlRowsP)
            return;
        for (int i = 0; i < m_OzsPlRowsP.Count(); i++)
        {
            Widget row = m_OzsPlRowsP.Row(i);
            if (m_OzsPlRowsP.Key(i) == m_OzsPlUid)
            {
                OZ_VppFlex.Paint(row, "OZS_PlayerRowEdge", OZS_VppText.Accent());
                OZ_VppFlex.Paint(row, "OZS_PlayerRowBg", OZS_VppText.Picked());
            }
            else
            {
                OZ_VppFlex.Paint(row, "OZS_PlayerRowEdge", OZS_VppText.Head());
                OZ_VppFlex.Paint(row, "OZS_PlayerRowBg", OZS_VppText.Head());
            }
        }
    }

    // ---------------------------------------------------------- the card

    protected bool OzsPlTook(string kind)
    {
        return kind == "take" || kind == "out" || kind == "stack_out";
    }

    protected bool OzsPlPut(string kind)
    {
        return kind == "put" || kind == "in" || kind == "stack_in";
    }

    // «Склад біля ангару», «Скриня #4013», «Схрон Lis».
    protected string OzsPlTitle(string id)
    {
        if (id == "")
            return "—";
        if (id.IndexOf("s_") == 0)
        {
            string owner = "";
            int i;
            int j;
            for (i = 0; i < m_OzsList.lockers.Count(); i++)
            {
                OZS_VLocker l = m_OzsList.lockers[i];
                for (j = 0; j < l.stashes.Count(); j++)
                {
                    if (l.stashes[j].id == id)
                        owner = l.stashes[j].ownerName;
                }
            }
            if (owner == "")
                return OZS_VppText.Tr("#STR_OZS_VPP_ST_STASH");
            return OZS_VppText.Fill("#STR_OZS_VPP_STASH_OF", owner);
        }
        OZS_VBox b = OzsFindBox(id);
        if (b)
            return OZS_VppText.Title(b);
        return OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(id));
    }

    protected void OzsPlCard()
    {
        if (!m_OzsPlayersPane)
            return;
        string uid = m_OzsPlUid;
        bool has = uid != "";
        OzsShowW(m_OzsPlayersPane, "OzsPlUidChip", has);
        OzsShowW(m_OzsPlayersPane, "OzsPlStateDot", has);
        if (!has)
        {
            OzsSet(m_OzsPlayersPane, "OzsPlName", "#STR_OZS_VPP_PL_NONE");
            OzsSet(m_OzsPlayersPane, "OzsPlUid", "");
            OzsSet(m_OzsPlayersPane, "OzsPlState", "");
            OzsSet(m_OzsPlayersPane, "OzsPlPlaced", "—");
            OzsSet(m_OzsPlayersPane, "OzsPlPlacedSub", "");
            OzsSet(m_OzsPlayersPane, "OzsPlStashes", "—");
            OzsSet(m_OzsPlayersPane, "OzsPlStashesSub", "");
            OzsSet(m_OzsPlayersPane, "OzsPlMoves", "—");
            OzsSet(m_OzsPlayersPane, "OzsPlMovesSub", "");
            m_OzsPlPlaceIds = new array<string>();
            for (int k = 0; k < 6; k++)
                OzsShowW(m_OzsPlayersPane, "OzsPlPlace" + k.ToString(), false);
            OzsPlKindLabel();
            OzsPlEvents();
            return;
        }
        OzsSet(m_OzsPlayersPane, "OzsPlName", OzsPlLabel(uid));
        OzsSet(m_OzsPlayersPane, "OzsPlUid", uid);
        m_OzsPlFitTries = 20;

        // Online or not, and how far he is from the admin.
        OZS_VppPlayer on = OzsPlOnline(uid);
        Widget dot = OzsW(m_OzsPlayersPane, "OzsPlStateDot");
        if (on)
        {
            string away = OzsAway(on.pos);
            string state = OZS_VppText.Tr("#STR_OZS_VPP_PL_ONLINE");
            if (away != "—")
                state = OZS_VppText.Fill("#STR_OZS_VPP_PL_ONLINE_AT", away);
            OzsSetColor(m_OzsPlayersPane, "OzsPlState", state, OZS_VppText.Ok());
            if (dot)
                dot.SetColor(OZS_VppText.Ok());
        }
        else
        {
            OzsSetColor(m_OzsPlayersPane, "OzsPlState", "#STR_OZS_VPP_PL_OFFLINE", OZS_VppText.Muted());
            if (dot)
                dot.SetColor(OZS_VppText.Faint());
        }

        // Placed boxes and lockers.
        int i;
        int j;
        int placed = 0;
        string placedFirst = "—";
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            if (b.by != uid)
                continue;
            if (placed == 0)
                placedFirst = OZS_VppText.Title(b);
            placed++;
        }
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker lk = m_OzsList.lockers[i];
            if (lk.by != uid)
                continue;
            if (placed == 0)
            {
                placedFirst = lk.name;
                if (placedFirst == "")
                    placedFirst = OZS_VppText.Tr("#STR_OZS_VPP_CHIP_LOCKER");
            }
            placed++;
        }
        string placedText = placed.ToString();
        OzsSet(m_OzsPlayersPane, "OzsPlPlaced", placedText);
        OzsSet(m_OzsPlayersPane, "OzsPlPlacedSub", placedFirst);

        // His stashes: the count, the first one's locker and what is in it.
        int stashes = 0;
        string stashSub = "—";
        array<string> stashIds = new array<string>();
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l2 = m_OzsList.lockers[i];
            for (j = 0; j < l2.stashes.Count(); j++)
            {
                OZS_VStash st = l2.stashes[j];
                if (st.owner != uid)
                    continue;
                if (stashes == 0)
                {
                    string where = l2.name;
                    if (where == "")
                        where = OZS_VppText.Tr("#STR_OZS_VPP_CHIP_LOCKER");
                    string count = OZS_VppText.Count(st.items, "STR_OZS_VPP_N_ITEMS");
                    stashSub = where + " · " + count;
                }
                stashes++;
                stashIds.Insert(st.id);
            }
        }
        string stashText = stashes.ToString();
        OzsSet(m_OzsPlayersPane, "OzsPlStashes", stashText);
        OzsSet(m_OzsPlayersPane, "OzsPlStashesSub", stashSub);

        // His moves, as far as the answer reaches.
        bool known = m_OzsPlData.uid == uid;
        int took = 0;
        int put = 0;
        string lastMove = "—";
        for (i = 0; i < m_OzsPlData.events.Count(); i++)
        {
            OZS_VEvent ev = m_OzsPlData.events[i];
            bool isTook = OzsPlTook(ev.kind);
            bool isPut = OzsPlPut(ev.kind);
            if (!isTook && !isPut)
                continue;
            if (took + put == 0)
                lastMove = OZS_VppText.Stamp(ev.at);
            if (isTook)
                took++;
            else
                put++;
        }
        if (known)
        {
            int moves = took + put;
            string movesText = moves.ToString();
            string a1 = took.ToString();
            string a2 = put.ToString();
            string sub = OZS_VppText.Fill("#STR_OZS_VPP_PL_MOVES_SUB", a1, a2, lastMove);
            OzsSet(m_OzsPlayersPane, "OzsPlMoves", movesText);
            OzsSet(m_OzsPlayersPane, "OzsPlMovesSub", sub);
        }
        else
        {
            OzsSet(m_OzsPlayersPane, "OzsPlMoves", "—");
            OzsSet(m_OzsPlayersPane, "OzsPlMovesSub", "");
        }

        // The places: his boxes, his stashes, then the boxes of his moves.
        array<string> ids = new array<string>();
        array<string> roles = new array<string>();
        array<int> bits = new array<int>();
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            if (m_OzsList.boxes[i].by == uid)
            {
                ids.Insert(m_OzsList.boxes[i].id);
                roles.Insert(OZS_VppText.Tr("#STR_OZS_VPP_PL_ROLE_PLACED"));
                bits.Insert(0);
            }
        }
        for (i = 0; i < stashIds.Count(); i++)
        {
            ids.Insert(stashIds[i]);
            roles.Insert(OZS_VppText.Tr("#STR_OZS_VPP_PL_ROLE_STASH"));
            bits.Insert(0);
        }
        int firstEvent = ids.Count();
        for (i = 0; i < m_OzsPlData.events.Count(); i++)
        {
            OZS_VEvent ev2 = m_OzsPlData.events[i];
            if (ev2.box == "")
                continue;
            int at = ids.Find(ev2.box);
            if (at == -1)
            {
                ids.Insert(ev2.box);
                roles.Insert("");
                bits.Insert(0);
                at = ids.Count() - 1;
            }
            if (OzsPlTook(ev2.kind))
                bits.Set(at, bits[at] | 1);
            if (OzsPlPut(ev2.kind))
                bits.Set(at, bits[at] | 2);
        }
        for (i = firstEvent; i < ids.Count(); i++)
        {
            if (bits[i] == 3)
                roles.Set(i, OZS_VppText.Tr("#STR_OZS_VPP_PL_ROLE_BOTH"));
            else if (bits[i] == 1)
                roles.Set(i, OZS_VppText.Tr("#STR_OZS_VPP_PL_ROLE_TOOK"));
            else if (bits[i] == 2)
                roles.Set(i, OZS_VppText.Tr("#STR_OZS_VPP_PL_ROLE_PUT"));
            else
                roles.Set(i, OZS_VppText.Tr("#STR_OZS_VPP_PL_ROLE_SEEN"));
        }
        m_OzsPlPlaceIds = new array<string>();
        for (i = 0; i < 6; i++)
        {
            string chip = "OzsPlPlace" + i.ToString();
            bool used = i < ids.Count();
            OzsShowW(m_OzsPlayersPane, chip, used);
            if (!used)
                continue;
            string title = OzsPlTitle(ids[i]);
            OzsSet(m_OzsPlayersPane, "OzsPlPlaceName" + i.ToString(), title);
            OzsSet(m_OzsPlayersPane, "OzsPlPlaceRole" + i.ToString(), roles[i]);
            m_OzsPlPlaceIds.Insert(ids[i]);
        }

        OzsPlKindLabel();
        OzsPlEvents();
    }

    protected void OzsPlKindLabel()
    {
        OzsSelectSet(m_OzsPlayersPane, "BtnOzsPlKind", "#STR_OZS_VPP_PL_K" + m_OzsPlKind.ToString());
    }

    protected bool OzsPlKindOk(string kind)
    {
        if (m_OzsPlKind == 1)
            return OzsPlTook(kind);
        if (m_OzsPlKind == 2)
            return OzsPlPut(kind);
        if (m_OzsPlKind == 3)
            return kind == "placed" || kind == "removed";
        return true;
    }

    // The events list: kind and search let through, newest first as the answer comes.
    protected void OzsPlEvents()
    {
        if (!m_OzsPlayersPane || !m_OzsPlEv)
            return;
        m_OzsPlEv.Clear();
        if (m_OzsPlData.uid != m_OzsPlUid || m_OzsPlUid == "")
        {
            m_OzsPlEv.Fit();
            return;
        }
        string q = m_OzsPlEvSeek;
        q.TrimInPlace();
        q.ToLower();
        int made = 0;
        for (int i = 0; i < m_OzsPlData.events.Count() && made < 300; i++)
        {
            OZS_VEvent ev = m_OzsPlData.events[i];
            if (!OzsPlKindOk(ev.kind))
                continue;
            string where = OzsPlTitle(ev.box);
            if (q != "")
            {
                string cls = ev.t;
                cls.ToLower();
                string box = where;
                box.ToLower();
                if (cls.IndexOf(q) == -1 && box.IndexOf(q) == -1)
                    continue;
            }
            Widget row = m_OzsPlEv.Add(i.ToString());
            if (!row)
                continue;
            made++;
            int ink = OZS_VppText.Ink();
            if (OzsPlTook(ev.kind))
                ink = OZS_VppText.Alert();
            else if (OzsPlPut(ev.kind))
                ink = OZS_VppText.Ok();
            string when = OZS_VppText.Stamp(ev.at);
            string word = OZS_VppText.Kind(ev.kind);
            string qty = "";
            if (ev.qty > 0)
            {
                int n = Math.Round(ev.qty);
                qty = n.ToString();
            }
            OzsSet(row, "PlEvWhen", when);
            OzsSetColor(row, "PlEvKind", word, ink);
            OzsSet(row, "PlEvWhere", where);
            OzsSet(row, "PlEvCls", ev.t);
            OzsSet(row, "PlEvQty", qty);
            OzsSet(row, "PlEvCell", OzsPlCell(ev));
        }
        m_OzsPlEv.Fit();
    }

    // «3,9» in a cargo grid, «гніздо 3» in a slot.
    protected string OzsPlCell(OZS_VEvent ev)
    {
        if (ev.row >= 0 && ev.col >= 0)
        {
            string r = ev.row.ToString();
            string c = ev.col.ToString();
            return r + "," + c;
        }
        if (ev.slot == "")
            return "";
        int num;
        if (OZS_VppText.IntOf(ev.slot, num))
            return OZS_VppText.Fill("#STR_OZS_VPP_PL_SLOT", ev.slot);
        return ev.slot;
    }
}

#endif
#endif
#endif
