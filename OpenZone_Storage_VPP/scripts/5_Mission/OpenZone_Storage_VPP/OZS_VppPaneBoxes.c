// Сховище › Скрині й шафки (design 2026-12-01 §8.3; board StorageBoxes.dc.html and its
// locker state StorageLocker.dc.html; layouts ozs_vpp_boxes.layout and
// ozs_vpp_locker_card.layout, reports ui/css2layout/ozs_vpp_boxes.txt and
// ozs_vpp_locker_card.txt).
//
// The list of the bridge's boxes and lockers with the site's filters (what the database
// holds, the world at the last start, the kind, the size), a search, and the order the
// game alone can give: nearest to the admin. The pick's card: a box (its facts, its
// label, its classes, the live commands, teleport) or a locker (its facts, its label,
// every player's stash). At the bottom the kits an admin hands out. «Скриня, на яку
// дивлюся» picks the box in front of the camera.
//
// A layer of OZ_VppAdminMenu after OZS_VppPane.c (the file names sort so).

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    // The row templates, in layout units (the reports).
    static const float OZS_BX_ROW_W = 484;
    static const float OZS_BX_ROW_H = 76;
    static const float OZS_BX_STASH_W = 809;
    static const float OZS_BX_STASH_H = 38;
    static const float OZS_BX_CARD_W = 859;
    static const float OZS_BX_CARD_H = 734;

    protected ref OZ_VppFlexRows m_OzsBxRows;
    protected ref OZ_VppFlexRows m_OzsBxStashRows;
    protected Widget m_OzsBxLockerCard;

    // The filters: the kind ("" all, "box", "locker"), the record's state (0 not removed,
    // 1 open, 2 closed, 3 removed, 4 any), the world at the last start (0 any, 1 yes,
    // 2 no, 3 unknown), the size (0 any, 1 small, 2 medium, 3 large, 4 fridge, 5 locker),
    // the order (0 nearest, 1 last contact, 2 most items, 3 newest version), the search.
    protected string m_OzsBxKind;
    protected int m_OzsBxStatus;
    protected int m_OzsBxWorld;
    protected int m_OzsBxSize;
    protected int m_OzsBxSort;
    protected string m_OzsBxFind;
    // The kit and to whom (0 into my hands, 1 at my feet, 2.. an online player).
    protected int m_OzsBxKit;
    protected int m_OzsBxKitTo;
    // The last answer of a live command, for the card's line.
    protected string m_OzsBxLine;
    protected int m_OzsBxLineColor;
    // Frames left to fit what measures its words once on screen.
    protected int m_OzsBxFitTries;

    override void OzsCreated()
    {
        super.OzsCreated();
        m_OzsBxKind = "";
        m_OzsBxStatus = 0;
        m_OzsBxWorld = 0;
        m_OzsBxSize = 0;
        m_OzsBxSort = 0;
        m_OzsBxFind = "";
        m_OzsBxKit = 0;
        m_OzsBxKitTo = 0;
        m_OzsBxLine = "";
        m_OzsBxLineColor = OZS_VppText.Muted();
        m_OzsBxFitTries = 0;
        if (!m_OzsBoxesPane)
            return;

        Widget host = m_OzsBoxesPane.FindAnyWidget("OzsListRows");
        if (host)
            m_OzsBxRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_box_row.layout", "OZS_BoxRow", OZS_BX_ROW_W, OZS_BX_ROW_H);

        // The locker's card lies in the card's place beside the box's; one of the two shows.
        Widget cardHost = m_OzsBoxesPane.FindAnyWidget("OzsCardHost");
        if (cardHost)
            m_OzsBxLockerCard = OZ_VppFlex.Create(OZS_LAYOUTS + "ozs_vpp_locker_card.layout", cardHost, "OzsLockerCard");
        if (m_OzsBxLockerCard)
        {
            Widget stashHost = m_OzsBxLockerCard.FindAnyWidget("OzsLkStashList");
            if (stashHost)
                m_OzsBxStashRows = new OZ_VppFlexRows(m_Flex, stashHost, OZS_LAYOUTS + "ozs_vpp_stash_row.layout", "OZS_StashRow", OZS_BX_STASH_W, OZS_BX_STASH_H);
        }
        else
        {
            OZ_Log.Error("storage vpp: the locker's card did not load");
        }
    }

    override void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_BOXES)
            return;
        OzsAskList(false);
        OzsAskOnline();
        OzsBxPaintFilters();
        OzsBxBuild();
        OzsBxCard();
    }

    override void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown != OZS_PAGE_BOXES)
            return;
        OzsBxBuild();
        OzsBxCard();
    }

    override void OzsResized()
    {
        super.OzsResized();
        if (m_OzsBxRows)
            m_OzsBxRows.Fit();
        OzsBxPlaceLockerCard();
        if (m_OzsBxStashRows)
            m_OzsBxStashRows.Fit();
            OzsBxStashFlow();
        m_OzsBxFitTries = 20;
    }

    override void OzsTicked()
    {
        super.OzsTicked();
        if (m_Shown != OZS_PAGE_BOXES || m_OzsBxFitTries <= 0)
            return;
        m_OzsBxFitTries = m_OzsBxFitTries - 1;
        OzsBxFit();
    }

    // ================================================== the list

    // Whether a box row passes the filters and the search.
    protected bool OzsBxBoxPasses(OZS_VBox b)
    {
        if (m_OzsBxKind == "locker")
            return false;
        if (m_OzsBxStatus == 0 && b.status == "removed")
            return false;
        if (m_OzsBxStatus == 1 && b.status != "open")
            return false;
        if (m_OzsBxStatus == 2 && b.status != "closed")
            return false;
        if (m_OzsBxStatus == 3 && b.status != "removed")
            return false;
        string world = b.world;
        if (OzsInWorldNow(b.id))
            world = "yes";
        if (m_OzsBxWorld == 1 && world != "yes")
            return false;
        if (m_OzsBxWorld == 2 && world != "no")
            return false;
        if (m_OzsBxWorld == 3 && world != "unknown")
            return false;
        if (m_OzsBxSize == 1 && b.cls != "OZ_StorageBox_Small")
            return false;
        if (m_OzsBxSize == 2 && b.cls != "OZ_StorageBox_Medium")
            return false;
        if (m_OzsBxSize == 3 && b.cls != "OZ_StorageBox_Large")
            return false;
        if (m_OzsBxSize == 4 && b.cls != "OZ_StorageBox_Fridge")
            return false;
        if (m_OzsBxSize == 5)
            return false;
        if (m_OzsBxFind == "")
            return true;
        string hay = b.id + " " + b.name + " " + b.place + " " + b.byName;
        hay = hay + " " + b.by + " " + b.pos + " " + b.cls;
        hay = OZ_VppFold.Lower(hay);
        return hay.IndexOf(m_OzsBxFind) != -1;
    }

    protected bool OzsBxLockerPasses(OZS_VLocker l)
    {
        if (m_OzsBxKind == "box")
            return false;
        if (m_OzsBxStatus == 1 || m_OzsBxStatus == 2)
            return false;
        if (m_OzsBxStatus == 0 && l.status == "removed")
            return false;
        if (m_OzsBxStatus == 3 && l.status != "removed")
            return false;
        if (m_OzsBxWorld == 1 && l.world != "yes")
            return false;
        if (m_OzsBxWorld == 2 && l.world != "no")
            return false;
        if (m_OzsBxWorld == 3 && l.world != "unknown")
            return false;
        if (m_OzsBxSize != 0 && m_OzsBxSize != 5)
            return false;
        if (m_OzsBxFind == "")
            return true;
        string hay = l.id + " " + l.anchor + " " + l.name + " " + l.place;
        hay = hay + " " + l.byName + " " + l.pos;
        for (int i = 0; i < l.stashes.Count(); i++)
        {
            OZS_VStash st = l.stashes[i];
            hay = hay + " " + st.ownerName + " " + st.owner;
        }
        hay = OZ_VppFold.Lower(hay);
        return hay.IndexOf(m_OzsBxFind) != -1;
    }

    // The order's measure of an entry: smaller comes first.
    protected float OzsBxOrder(string pos, string seen, int items, int ver)
    {
        if (m_OzsBxSort == 0)
            return OzsMetres(pos);
        if (m_OzsBxSort == 2)
            return -items;
        if (m_OzsBxSort == 3)
            return -ver;
        // Last contact, newest first: the stamp's digits as a number ("2026-12-01 05:12").
        string digits = seen;
        digits.Replace("-", "");
        digits.Replace(":", "");
        digits.Replace(" ", "");
        digits.Replace("T", "");
        if (digits.Length() > 12)
            digits = digits.Substring(2, 10);
        return -digits.ToFloat();
    }

    protected void OzsBxBuild()
    {
        if (!m_OzsBxRows)
            return;
        // The keys and their order, then the rows.
        array<string> keys = new array<string>();
        array<float> order = new array<float>();
        int i;
        int nBoxes = 0;
        int nLockers = 0;
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            if (b.status != "removed" || m_OzsBxStatus >= 3)
                nBoxes++;
            if (!OzsBxBoxPasses(b))
                continue;
            keys.Insert(b.id);
            order.Insert(OzsBxOrder(b.pos, b.seen, b.items, b.ver));
        }
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            if (l.status != "removed" || m_OzsBxStatus >= 3)
                nLockers++;
            if (!OzsBxLockerPasses(l))
                continue;
            int stashed = 0;
            for (int s = 0; s < l.stashes.Count(); s++)
                stashed = stashed + l.stashes[s].items;
            keys.Insert("locker:" + l.anchor);
            order.Insert(OzsBxOrder(l.pos, l.seen, stashed, 0));
        }
        // A plain selection order: few entries.
        int n = keys.Count();
        int a;
        int c;
        for (a = 0; a < n; a++)
        {
            int best = a;
            for (c = a + 1; c < n; c++)
            {
                float orderC = order[c];
                float orderBest = order[best];
                if (orderC < orderBest)
                    best = c;
            }
            if (best != a)
            {
                float fo = order[a];
                order[a] = order[best];
                order[best] = fo;
                string ko = keys[a];
                keys[a] = keys[best];
                keys[best] = ko;
            }
        }

        m_OzsBxRows.Clear();
        int shown = 0;
        for (a = 0; a < n && shown < 300; a++)
        {
            Widget row = m_OzsBxRows.Add(keys[a]);
            if (!row)
                continue;
            OzsBxFillRow(row, keys[a]);
            shown++;
        }
        m_OzsBxRows.Fit();
        OzsBxPaintRows();
        OzsBxChips(nBoxes, nLockers);
        m_OzsBxFitTries = 20;
    }

    protected void OzsBxFillRow(Widget row, string key)
    {
        int dot = OZS_VppText.Ok();
        int noteColor = OZS_VppText.Muted();
        string facts = "";
        string note = "";
        if (key.IndexOf("locker:") == 0)
        {
            OZS_VLocker l = OzsFindLocker(key.Substring(7, key.Length() - 7));
            if (!l)
                return;
            int items = 0;
            for (int s = 0; s < l.stashes.Count(); s++)
                items = items + l.stashes[s].items;
            int nStashes = l.stashes.Count();
            string stashes = OZS_VppText.Count(nStashes, "STR_OZS_VPP_N_STASHES");
            string held = OZS_VppText.Count(items, "STR_OZS_VPP_N_ITEMS");
            facts = OZS_VppText.Fill("#STR_OZS_VPP_BX_LOCKER_FACTS", l.anchor, stashes, held);
            note = l.place;
            if (l.status == "removed" || l.world == "no")
            {
                dot = OZS_VppText.Bad();
                noteColor = OZS_VppText.Bad();
                note = OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
            }
            string lockerName = l.name;
            if (lockerName == "")
                lockerName = OZS_VppText.Fill("#STR_OZS_VPP_BX_LOCKER_KEY", OZS_VppText.Tag(l.anchor));
            OzsSet(row, "BoxRowName", lockerName);
            OzsSet(row, "BoxRowKindText", "#STR_OZS_VPP_CHIP_LOCKER");
            OzsSet(row, "BoxRowAway", OzsAway(l.pos));
        }
        else
        {
            OZS_VBox b = OzsFindBox(key);
            if (!b)
                return;
            string count = OZS_VppText.Count(b.items, "STR_OZS_VPP_N_ITEMS");
            string tag = OZS_VppText.Tag(b.id);
            string ver = b.ver.ToString();
            facts = OZS_VppText.Fill("#STR_OZS_VPP_BX_BOX_FACTS", tag, count, ver);
            string watchers = OzsWatchers(b.id);
            if (watchers != "")
            {
                dot = OZS_VppText.Accent();
                noteColor = OZS_VppText.Accent();
                note = OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN") + " · " + OZS_VppText.Fill("#STR_OZS_VPP_WATCHING", watchers);
            }
            else if (b.status == "removed")
            {
                dot = OZS_VppText.Faint();
                note = OZS_VppText.Tr("#STR_OZS_VPP_ST_REMOVED") + " " + OZS_VppText.Day(b.removed);
            }
            else if (!OzsInWorldNow(b.id) && b.world == "no")
            {
                dot = OZS_VppText.Bad();
                noteColor = OZS_VppText.Bad();
                note = OZS_VppText.Fill("#STR_OZS_VPP_BX_ABSENT_SINCE", OZS_VppText.Stamp(b.boot));
            }
            else
            {
                note = OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
                if (b.place != "")
                    note = note + " · " + b.place;
            }
            OzsSet(row, "BoxRowName", OZS_VppText.Title(b));
            OzsSet(row, "BoxRowKindText", OZS_VppText.SizeChip(b.cls));
            string away = "—";
            if (OzsInWorldNow(b.id) || b.world != "no")
                away = OzsAway(b.pos);
            OzsSet(row, "BoxRowAway", away);
        }
        OzsSet(row, "BoxRowFacts", facts);
        OzsSetColor(row, "BoxRowNote", note, noteColor);
        ImageWidget dotW = ImageWidget.Cast(row.FindAnyWidget("BoxRowDot"));
        if (dotW)
            dotW.SetColor(dot);
    }

    // The pick lit, the others plain.
    protected void OzsBxPaintRows()
    {
        if (!m_OzsBxRows)
            return;
        for (int i = 0; i < m_OzsBxRows.Count(); i++)
        {
            Widget row = m_OzsBxRows.Row(i);
            bool picked = m_OzsBxRows.Key(i) == m_OzsPick;
            if (picked)
            {
                OZ_VppFlex.Paint(row, "OZS_BoxRowBg", OZS_VppText.Picked());
                OZ_VppFlex.Paint(row, "OZS_BoxRowEdge", OZS_VppText.Accent());
            }
            else
            {
                OZ_VppFlex.Paint(row, "OZS_BoxRowBg", OZS_VppText.Head());
                OZ_VppFlex.Paint(row, "OZS_BoxRowEdge", OZS_VppText.Head());
            }
        }
    }

    // The kind chips: «Усі · N», «Скрині · N», «Шафки · N», the lit one as the board.
    protected void OzsBxChips(int boxes, int lockers)
    {
        int total = boxes + lockers;
        string all = OZS_VppText.Tr("#STR_OZS_VPP_BX_ALL") + " · " + total.ToString();
        string bx = OZS_VppText.Tr("#STR_OZS_VPP_BX_BOXES") + " · " + boxes.ToString();
        string lk = OZS_VppText.Tr("#STR_OZS_VPP_BX_LOCKERS") + " · " + lockers.ToString();
        OzsBxChip("BtnOzsKindAll", all, m_OzsBxKind == "");
        OzsBxChip("BtnOzsKindBox", bx, m_OzsBxKind == "box");
        OzsBxChip("BtnOzsKindLocker", lk, m_OzsBxKind == "locker");
    }

    protected void OzsBxChip(string name, string text, bool lit)
    {
        if (!m_OzsBoxesPane)
            return;
        int ground = OZS_VppText.Panel();
        int edge = OZS_VppText.Edge();
        int ink = OZS_VppText.Muted();
        if (lit)
        {
            ground = OZS_VppText.Picked();
            edge = OZS_VppText.Picked();
            ink = OZS_VppText.Ink();
        }
        OZ_VppFlex.Paint(m_OzsBoxesPane, name + "Bg", ground);
        OZ_VppFlex.Paint(m_OzsBoxesPane, name + "Edge", edge);
        OzsSetColor(m_OzsBoxesPane, name + "Text", text, ink);
    }

    // The selects' captions, as the filters stand.
    protected void OzsBxPaintFilters()
    {
        if (!m_OzsBoxesPane)
            return;
        array<string> status = {"#STR_OZS_VPP_F_KEPT", "#STR_OZS_VPP_F_OPEN", "#STR_OZS_VPP_F_CLOSED", "#STR_OZS_VPP_F_REMOVED", "#STR_OZS_VPP_F_ANY"};
        array<string> world = {"#STR_OZS_VPP_F_WORLD_ANY", "#STR_OZS_VPP_F_WORLD_YES", "#STR_OZS_VPP_F_WORLD_NO", "#STR_OZS_VPP_F_WORLD_UNKNOWN"};
        array<string> size = {"#STR_OZS_VPP_F_SIZE_ANY", "#STR_OZS_VPP_F_SIZE_SMALL", "#STR_OZS_VPP_F_SIZE_MEDIUM", "#STR_OZS_VPP_F_SIZE_LARGE", "#STR_OZS_VPP_F_SIZE_FRIDGE", "#STR_OZS_VPP_F_SIZE_LOCKER"};
        array<string> sort = {"#STR_OZS_VPP_SORT_NEAR", "#STR_OZS_VPP_SORT_SEEN", "#STR_OZS_VPP_SORT_ITEMS", "#STR_OZS_VPP_SORT_VERSION"};
        OzsSelectSet(m_OzsBoxesPane, "BtnOzsStatus", status[m_OzsBxStatus]);
        OzsSelectSet(m_OzsBoxesPane, "BtnOzsWorld", world[m_OzsBxWorld]);
        OzsSelectSet(m_OzsBoxesPane, "BtnOzsSize", size[m_OzsBxSize]);
        OzsSelectSet(m_OzsBoxesPane, "BtnOzsSort", sort[m_OzsBxSort]);
        OzsBxPaintKit();
    }

    protected void OzsBxPaintKit()
    {
        array<string> kits = {"#STR_OZS_KIT_LARGE", "#STR_OZS_KIT_MEDIUM", "#STR_OZS_KIT_SMALL", "#STR_OZS_KIT_FRIDGE", "#STR_OZS_KIT_STASH"};
        if (m_OzsBxKit < 0 || m_OzsBxKit >= kits.Count())
            m_OzsBxKit = 0;
        OzsSelectSet(m_OzsBoxesPane, "BtnOzsKit", kits[m_OzsBxKit]);
        string to = "#STR_OZS_VPP_KIT_HANDS";
        if (m_OzsBxKitTo == 1)
            to = "#STR_OZS_VPP_KIT_FEET";
        else if (m_OzsBxKitTo >= 2)
        {
            int p = m_OzsBxKitTo - 2;
            if (p < m_OzsOnline.players.Count())
                to = OZS_VppText.Fill("#STR_OZS_VPP_KIT_PLAYER", m_OzsOnline.players[p].name);
            else
            {
                m_OzsBxKitTo = 0;
                to = "#STR_OZS_VPP_KIT_HANDS";
            }
        }
        OzsSelectSet(m_OzsBoxesPane, "BtnOzsKitTo", to);
    }

    // ================================================== the card

    protected void OzsBxCard()
    {
        if (!m_OzsBoxesPane)
            return;
        bool locker = m_OzsPick.IndexOf("locker:") == 0;
        OzsShowW(m_OzsBoxesPane, "OzsBoxCard", !locker && m_OzsPick != "");
        if (m_OzsBxLockerCard)
            m_OzsBxLockerCard.Show(locker);
        if (locker)
        {
            OzsBxLockerCard();
            return;
        }
        OZS_VBox b = OzsFindBox(m_OzsPick);
        if (!b)
        {
            OzsShowW(m_OzsBoxesPane, "OzsBoxCard", false);
            return;
        }
        Widget p = m_OzsBoxesPane;
        OzsSet(p, "OzsCardHead", OZS_VppText.Title(b));
        OzsSet(p, "OzsCardSub", OZS_VppText.SizeName(b.cls) + " · " + OZS_VppText.Tag(b.id));

        string watchers = OzsWatchers(b.id);
        bool here = OzsInWorldNow(b.id) || b.world != "no";
        bool absent = !here || b.status == "removed";
        bool open = watchers != "";
        string inWorld = OZS_VppText.Tr("#STR_OZS_VPP_ST_IN_WORLD");
        string closedWord = OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
        string state = inWorld + " · " + closedWord;
        int stateColor = OZS_VppText.Ok();
        if (open)
        {
            state = OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN") + " · " + OZS_VppText.Fill("#STR_OZS_VPP_WATCHING", watchers);
            stateColor = OZS_VppText.Accent();
        }
        else if (absent)
        {
            state = OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
            if (b.status == "removed")
                state = OZS_VppText.Tr("#STR_OZS_VPP_ST_REMOVED");
            stateColor = OZS_VppText.Bad();
        }
        OzsSetColor(p, "OzsCardState", state, stateColor);
        ImageWidget dot = ImageWidget.Cast(p.FindAnyWidget("OzsCardStateDot"));
        if (dot)
            dot.SetColor(stateColor);

        // The facts: the version and its moment (the box answer knows them), the cargo,
        // the cells (the box answer), who placed it, the last contact, where it stands.
        OzsSet(p, "OzsCardVersion", b.ver.ToString());
        string verWhen = "—";
        OZS_VBox full = null;
        if (m_OzsBox && m_OzsBox.box && m_OzsBox.box.id == b.id)
            full = m_OzsBox.box;
        if (full && full.verAt != "")
            verWhen = OZS_VppText.Stamp(full.verAt) + " · " + OZS_VppText.Source(full.verSource);
        OzsSet(p, "OzsCardVersionWhen", verWhen);
        OzsSet(p, "OzsCardItems", OZS_VppText.Count(b.items, "STR_OZS_VPP_N_ITEMS"));
        OzsSet(p, "OzsCardRoots", OZS_VppText.Count(b.roots, "STR_OZS_VPP_N_ROOTS"));
        string cells = "—";
        float share = 0;
        if (full && full.cellsMax > 0)
        {
            string used = full.cellsUsed.ToString();
            string most = full.cellsMax.ToString();
            cells = OZS_VppText.Fill("#STR_OZS_VPP_BX_CELLS", used, most);
            share = full.cellsUsed;
            share = share / full.cellsMax;
        }
        OzsSet(p, "OzsCardCells", cells);
        OzsBxCellsBar(share);
        string placer = b.byName;
        if (placer == "")
            placer = b.by;
        if (placer == "")
            placer = "—";
        OzsSet(p, "OzsCardPlacer", placer);
        OzsSet(p, "OzsCardPlacedWhen", OZS_VppText.Stamp(b.at));
        OzsSet(p, "OzsCardSeen", OZS_VppText.Stamp(b.seen));
        string seenWhy = "";
        if (OzsInWorldNow(b.id))
            seenWhy = OZS_VppText.Tr("#STR_OZS_VPP_BX_SEEN_NOW");
        OzsSet(p, "OzsCardSeenWhy", seenWhy);
        OzsSet(p, "OzsCardPos", OZS_VppText.Pos(b.pos));
        string away = OZS_VppText.Tr("#STR_OZS_VPP_BX_NO_DISTANCE");
        if (here)
            away = OZS_VppText.Fill("#STR_OZS_VPP_FROM_YOU", OzsAway(b.pos));
        OzsSet(p, "OzsCardAway", away);
        OzsSet(p, "OzsCardFullId", "id " + b.id);

        // The label: the edit boxes hold what the record holds unless the admin is typing.
        Widget focus = GetFocus();
        Widget nameBox = p.FindAnyWidget("OzsCardName");
        Widget placeBox = p.FindAnyWidget("OzsCardPlace");
        if (focus != nameBox && focus != placeBox)
        {
            OzsEditSet(p, "OzsCardName", b.name);
            OzsEditSet(p, "OzsCardPlace", b.place);
        }

        // The live block: what this state of the box allows.
        OzsShowW(p, "OzsCardAbsentNote", absent);
        Widget absentNote = OzsW(p, "OzsCardAbsentNote");
        if (absentNote && absentNote.GetParent())
            absentNote.GetParent().Show(absent);
        OzsShowW(p, "BtnOzsRescue", absent);
        if (absent)
        {
            string note = OZS_VppText.Fill("#STR_OZS_VPP_BX_ABSENT_NOTE", OZS_VppText.Stamp(b.boot));
            if (b.status == "removed")
                note = OZS_VppText.Fill("#STR_OZS_VPP_BX_REMOVED_NOTE", OZS_VppText.Stamp(b.removed));
            OzsSetRich(p, "OzsCardAbsentNote", note);
        }
        OzsShowW(p, "BtnOzsReport", !absent);
        OzsShowW(p, "BtnOzsCloseNow", !absent && open);
        OzsShowW(p, "BtnOzsMoveHere", !absent && !open);
        OzsShowW(p, "BtnOzsRemove", !absent && !open);
        OzsShowW(p, "OzsLiveLines", !absent);
        OzsShowW(p, "OzsCardLiveHint", !absent);
        string hint = "#STR_OZS_VPP_BX_HINT_CLOSED";
        if (open)
            hint = "#STR_OZS_VPP_BX_HINT_OPEN";
        OzsSetRich(p, "OzsCardLiveHint", hint);
        string line = m_OzsBxLine;
        if (line == "")
            line = OZS_VppText.Tr("#STR_OZS_VPP_BX_NO_ANSWER");
        OzsSetColor(p, "OzsLiveLine0", line, m_OzsBxLineColor);

        OzsBxTop(b);
        m_OzsBxFitTries = 20;
    }

    // The cells bar's fill: its share of the bar's width.
    protected void OzsBxCellsBar(float share)
    {
        Widget bar = OzsW(m_OzsBoxesPane, "OzsCardCellsBar");
        Widget fill = OzsW(m_OzsBoxesPane, "OzsCardCellsFill");
        if (!bar || !fill)
            return;
        float bw;
        float bh;
        bar.GetSize(bw, bh);
        if (share < 0)
            share = 0;
        if (share > 1)
            share = 1;
        fill.SetPos(0, 0);
        fill.SetSize(bw * share, bh);
        int colour = OZS_VppText.Accent();
        if (share >= 0.9)
            colour = OZS_VppText.Alert();
        OZ_VppFlex.Paint(m_OzsBoxesPane, "OzsCardCellsFillBg", colour);
    }

    // What is inside, by class: the eight most numerous, the rest counted.
    protected void OzsBxTop(OZS_VBox b)
    {
        Widget p = m_OzsBoxesPane;
        array<string> classes = new array<string>();
        array<int> counts = new array<int>();
        array<float> amounts = new array<float>();
        int i;
        bool known = m_OzsBox && m_OzsBox.box && m_OzsBox.box.id == b.id;
        if (known)
        {
            for (i = 0; i < m_OzsBox.items.Count(); i++)
            {
                OZS_VItem it = m_OzsBox.items[i];
                int at = classes.Find(it.t);
                if (at == -1)
                {
                    classes.Insert(it.t);
                    counts.Insert(1);
                    amounts.Insert(it.qty);
                }
                else
                {
                    counts[at] = counts[at] + 1;
                    amounts[at] = amounts[at] + it.qty;
                }
            }
        }
        // The most numerous first.
        int n = classes.Count();
        int a;
        int c;
        for (a = 0; a < n; a++)
        {
            int best = a;
            for (c = a + 1; c < n; c++)
            {
                int countC = counts[c];
                int countBest = counts[best];
                if (countC > countBest)
                    best = c;
            }
            if (best != a)
            {
                int tc = counts[a];
                counts[a] = counts[best];
                counts[best] = tc;
                float ta = amounts[a];
                amounts[a] = amounts[best];
                amounts[best] = ta;
                string tt = classes[a];
                classes[a] = classes[best];
                classes[best] = tt;
            }
        }
        int restItems = 0;
        for (i = 0; i < 8; i++)
        {
            string cell = "OzsTop" + i.ToString();
            if (i >= n)
            {
                OzsShowW(p, cell, false);
                continue;
            }
            OzsShowW(p, cell, true);
            string topName = "OzsTopCls" + i.ToString();
            string topCls = classes[i];
            OzsFitText(p, topName, topCls);
            string number = counts[i].ToString();
            if (classes[i].IndexOf("Ammo_") == 0 && OzsBxMore(amounts, counts, i))
            {
                int pieces = amounts[i];
                number = OZS_VppText.Fill("#STR_OZS_VPP_BX_PIECES", number, pieces.ToString());
            }
            OzsSet(p, "OzsTopN" + i.ToString(), number);
        }
        for (i = 8; i < n; i++)
            restItems = restItems + counts[i];
        string more = "";
        if (!known)
            more = OZS_VppText.Tr("#STR_OZS_VPP_BX_TOP_WAIT");
        else if (n == 0)
            more = OZS_VppText.Tr("#STR_OZS_VPP_BX_TOP_EMPTY");
        else if (n > 8)
        {
            string kinds = OZS_VppText.Count(n - 8, "STR_OZS_VPP_N_CLASSES");
            string held = OZS_VppText.Count(restItems, "STR_OZS_VPP_N_ITEMS");
            more = OZS_VppText.Fill("#STR_OZS_VPP_BX_MORE", kinds, held);
        }
        else
            more = OZS_VppText.Tr("#STR_OZS_VPP_BX_NO_MORE");
        OzsSet(p, "OzsCardTopMore", more);
    }

    // ================================================== the locker's card

    protected void OzsBxPlaceLockerCard()
    {
        if (!m_OzsBxLockerCard || !m_OzsBoxesPane)
            return;
        Widget host = m_OzsBoxesPane.FindAnyWidget("OzsCardHost");
        if (!host)
            return;
        float w;
        float h;
        host.GetSize(w, h);
        if (w <= 0 || h <= 0)
            return;
        float s = OZ_VppFlex.Scale();
        m_OzsBxLockerCard.SetPos(0, 0);
        m_Flex.Resize(m_OzsBxLockerCard, w, h, OZS_BX_CARD_W * s, OZS_BX_CARD_H * s);
    }

    protected void OzsBxLockerCard()
    {
        if (!m_OzsBxLockerCard)
            return;
        Widget k = m_OzsBxLockerCard;
        OzsBxPlaceLockerCard();
        OZS_VLocker l = OzsFindLocker(m_OzsPick.Substring(7, m_OzsPick.Length() - 7));
        if (!l)
        {
            k.Show(false);
            return;
        }
        string name = l.name;
        if (name == "")
            name = OZS_VppText.Fill("#STR_OZS_VPP_BX_LOCKER_KEY", OZS_VppText.Tag(l.anchor));
        OzsSet(k, "OzsLkHead", name);
        OzsSet(k, "OzsLkSub", OZS_VppText.Fill("#STR_OZS_VPP_BX_LOCKER_CHIP", l.anchor));
        int items = 0;
        for (int s = 0; s < l.stashes.Count(); s++)
            items = items + l.stashes[s].items;
        int nStashes = l.stashes.Count();
        string count = OZS_VppText.Count(nStashes, "STR_OZS_VPP_N_STASHES");
        string state = OZS_VppText.Tr("#STR_OZS_VPP_ST_IN_WORLD") + " · " + count;
        int colour = OZS_VppText.Ok();
        if (l.status == "removed" || l.world == "no")
        {
            state = OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
            colour = OZS_VppText.Bad();
        }
        OzsSetColor(k, "OzsLkState", state, colour);
        ImageWidget dot = ImageWidget.Cast(k.FindAnyWidget("OzsLkStateDot"));
        if (dot)
            dot.SetColor(colour);
        string placer = l.byName;
        if (placer == "")
            placer = l.by;
        if (placer == "")
            placer = "—";
        OzsSet(k, "OzsLkPlacer", placer);
        OzsSet(k, "OzsLkPlacedWhen", OZS_VppText.Stamp(l.at));
        OzsSet(k, "OzsLkSeen", OZS_VppText.Stamp(l.seen));
        OzsSet(k, "OzsLkPos", OZS_VppText.Pos(l.pos));
        OzsSet(k, "OzsLkAway", OZS_VppText.Fill("#STR_OZS_VPP_FROM_YOU", OzsAway(l.pos)));
        OzsSet(k, "OzsLkItems", OZS_VppText.Count(items, "STR_OZS_VPP_N_ITEMS"));
        OzsSet(k, "OzsLkStashes", count);
        string fullId = l.id;
        if (fullId == "")
            fullId = "—";
        OzsSet(k, "OzsLkFullId", "id " + fullId);
        Widget focus = GetFocus();
        Widget nameBox = k.FindAnyWidget("OzsLkName");
        Widget placeBox = k.FindAnyWidget("OzsLkPlace");
        if (focus != nameBox && focus != placeBox)
        {
            OzsEditSet(k, "OzsLkName", l.name);
            OzsEditSet(k, "OzsLkPlace", l.place);
        }

        if (!m_OzsBxStashRows)
            return;
        m_OzsBxStashRows.Clear();
        for (int i = 0; i < l.stashes.Count(); i++)
        {
            OZS_VStash st = l.stashes[i];
            Widget row = m_OzsBxStashRows.Add(st.id);
            if (!row)
                continue;
            string who = st.ownerName;
            if (who == "")
                who = st.owner;
            OzsSet(row, "StashRowWho", who);
            OzsSet(row, "StashRowUid", st.owner);
            string word = "#STR_OZS_VPP_ST_STASH_CLOSED";
            int ground = OZS_VppText.OkGround();
            int ink = OZS_VppText.Ok();
            if (OzsWatchers(st.id) != "" || st.status == "open")
            {
                word = "#STR_OZS_VPP_ST_STASH_OPEN";
                ground = OZS_VppText.Picked();
                ink = OZS_VppText.Accent();
            }
            else if (st.items == 0)
            {
                word = "#STR_OZS_VPP_ST_STASH_EMPTY";
                ground = OZS_VppText.Raised();
                ink = OZS_VppText.Muted();
            }
            OZ_VppFlex.Paint(row, "StashRowStateBg", ground);
            OzsSetColor(row, "StashRowStateText", word, ink);
            OzsSet(row, "StashRowItems", st.items.ToString());
            OzsSet(row, "StashRowRoots", st.roots.ToString());
            OzsSet(row, "StashRowSeen", OZS_VppText.Stamp(st.seen));
        }
        m_OzsBxStashRows.Fit();
        OzsBxStashFlow();
        m_OzsBxFitTries = 20;
    }

    // ================================================== measured once on screen

    // The chips of the rows and of the card as wide as their words, and the live buttons
    // standing one after another whatever is hidden among them.
    protected void OzsBxFit()
    {
        if (!m_OzsBoxesPane)
            return;
        float s = OZ_VppFlex.Scale();
        int i;
        if (m_OzsBxRows)
        {
            for (i = 0; i < m_OzsBxRows.Count(); i++)
            {
                Widget row = m_OzsBxRows.Row(i);
                OzsBxHug(row, "BoxRowKind", "BoxRowKindBg", "BoxRowKindText", 6 * s);
            }
        }
        Widget p = m_OzsBoxesPane;
        // The card's head line: the title, its chip, its state.
        OzsBxAfter(p, "OzsCardHead", "OzsCardChip", 12 * s);
        OzsBxHug(p, "OzsCardChip", "OzsCardChipBg", "OzsCardSub", 8 * s);
        OzsBxAfter(p, "OzsCardChip", "OzsCardStateDot", 12 * s);
        OzsBxAfter(p, "OzsCardStateDot", "OzsCardState", 6 * s);
        if (m_OzsBxLockerCard)
        {
            Widget k = m_OzsBxLockerCard;
            OzsBxAfter(k, "OzsLkHead", "OzsLkChip", 12 * s);
            OzsBxHug(k, "OzsLkChip", "OzsLkChipBg", "OzsLkSub", 8 * s);
            OzsBxAfter(k, "OzsLkChip", "OzsLkStateDot", 12 * s);
            OzsBxAfter(k, "OzsLkStateDot", "OzsLkState", 6 * s);
        }
        // The live buttons: the first's place, then each shown one after the other.
        array<string> live = {"BtnOzsReport", "BtnOzsCloseNow", "BtnOzsMoveHere", "BtnOzsRemove"};
        OzsBxFlow(p, live, 8 * s);
    }

    // A stash row's Steam ID right after its owner's name (the template holds the sample's
    // short name).
    protected void OzsBxStashFlow()
    {
        if (!m_OzsBxStashRows)
            return;
        float s = OZ_VppFlex.Scale();
        for (int i = 0; i < m_OzsBxStashRows.Count(); i++)
        {
            Widget row = m_OzsBxStashRows.Row(i);
            if (row)
                OzsBxAfter(row, "StashRowWho", "StashRowUid", 8 * s);
        }
    }

    // A chip as wide as its words: each widget looked up into a local first (two calls of
    // one function in one argument list hand the first the second's value).
    protected void OzsBxHug(Widget root, string box, string ground, string text, float pad)
    {
        if (!root)
            return;
        Widget b = root.FindAnyWidget(box);
        Widget g = root.FindAnyWidget(ground);
        TextWidget t = TextWidget.Cast(root.FindAnyWidget(text));
        if (b && g && t)
            OZ_VppFlex.Hug(b, g, t, pad);
    }

    // `second` placed right after the words (or the box) of `first`, on its line.
    protected void OzsBxAfter(Widget root, string first, string second, float gap)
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

    // The live buttons as wide as their words, one after another from the first one's
    // place, onto the next line where the panel ends (the board has two rows of two; the
    // English captions are longer than the Ukrainian ones the board measured).
    protected void OzsBxFlow(Widget root, array<string> names, float gap)
    {
        float s = OZ_VppFlex.Scale();
        float x0 = -1;
        float y0 = 0;
        float x = 0;
        float y = 0;
        float right = 0;
        float w;
        float h;
        for (int i = 0; i < names.Count(); i++)
        {
            Widget b = OzsW(root, names[i]);
            if (!b)
                continue;
            if (x0 < 0)
            {
                b.GetPos(x0, y0);
                x = x0;
                y = y0;
                float pw;
                float ph;
                Widget panel = b.GetParent();
                panel.GetSize(pw, ph);
                right = pw - x0;
            }
            if (!b.IsVisible())
                continue;
            b.GetSize(w, h);
            w = OzsBxFitButton(b, w, h, s);
            if (x > x0 && x + w > right)
            {
                x = x0;
                y = y + h + gap;
            }
            b.SetPos(x, y);
            x = x + w + gap;
        }
    }

    // A button of the boards (frame, ground, centred caption) as wide as its caption plus
    // 12 units each side; returns the width it took.
    protected float OzsBxFitButton(Widget b, float w, float h, float s)
    {
        TextWidget cap;
        Widget c = b.GetChildren();
        while (c)
        {
            TextWidget t = TextWidget.Cast(c);
            if (t)
                cap = t;
            c = c.GetSibling();
        }
        if (!cap)
            return w;
        int tw = OZ_VppFlex.TextWidth(cap);
        if (tw <= 0)
            return w;
        float fit = tw + 24 * s;
        b.SetSize(fit, h);
        string name = b.GetName();
        Widget edge = b.FindAnyWidget(name + "Edge");
        Widget ground = b.FindAnyWidget(name + "Bg");
        if (edge)
            edge.SetSize(fit, h);
        if (ground)
            ground.SetSize(fit - 2 * s, h - 2 * s);
        float cx;
        float cy;
        float cw;
        float ch;
        cap.GetPos(cx, cy);
        cap.GetSize(cw, ch);
        cap.SetPos(s, cy);
        cap.SetSize(fit - 2 * s, ch);
        return fit;
    }

    // ================================================== clicks and edits

    override bool OzsClick(Widget w)
    {
        if (m_Shown != OZS_PAGE_BOXES)
            return super.OzsClick(w);
        string name = w.GetName();

        int i = -1;
        if (m_OzsBxRows)
            i = m_OzsBxRows.IndexOf(w);
        if (i != -1)
        {
            OzsBxPick(m_OzsBxRows.Key(i));
            return true;
        }
        if (m_OzsBxStashRows)
        {
            int si = m_OzsBxStashRows.IndexOf(w);
            if (si != -1)
            {
                if (name == "StashRowOpen")
                    OzsOpenBox(m_OzsBxStashRows.Key(si));
                return true;
            }
        }

        if (name == "BtnOzsRefresh")
        {
            OzsAskList(true);
            OzsAskOnline();
            return true;
        }
        if (name == "BtnOzsLookAt")
        {
            OzsBxLookAt();
            return true;
        }
        if (name == "BtnOzsKindAll" || name == "BtnOzsKindBox" || name == "BtnOzsKindLocker")
        {
            m_OzsBxKind = "";
            if (name == "BtnOzsKindBox")
                m_OzsBxKind = "box";
            if (name == "BtnOzsKindLocker")
                m_OzsBxKind = "locker";
            OzsBxBuild();
            return true;
        }
        if (name == "BtnOzsStatus")
        {
            m_OzsBxStatus = (m_OzsBxStatus + 1) % 5;
            OzsBxRefilter();
            return true;
        }
        if (name == "BtnOzsWorld")
        {
            m_OzsBxWorld = (m_OzsBxWorld + 1) % 4;
            OzsBxRefilter();
            return true;
        }
        if (name == "BtnOzsSize")
        {
            m_OzsBxSize = (m_OzsBxSize + 1) % 6;
            OzsBxRefilter();
            return true;
        }
        if (name == "BtnOzsSort")
        {
            m_OzsBxSort = (m_OzsBxSort + 1) % 4;
            OzsBxRefilter();
            return true;
        }
        if (name == "BtnOzsKit")
        {
            m_OzsBxKit = (m_OzsBxKit + 1) % 5;
            OzsBxPaintKit();
            return true;
        }
        if (name == "BtnOzsKitTo")
        {
            m_OzsBxKitTo = (m_OzsBxKitTo + 1) % (2 + m_OzsOnline.players.Count());
            OzsBxPaintKit();
            return true;
        }
        if (name == "BtnOzsKitGive")
        {
            OzsBxGiveKit();
            return true;
        }

        // The box's card.
        OZS_VBox b = OzsFindBox(m_OzsPick);
        if (b)
        {
            if (name == "BtnOzsTeleport")
            {
                OzsTeleport(b.id, b.pos);
                return true;
            }
            if (name == "BtnOzsOpenBox" || name == "BtnOzsAllContents" || name == "BtnOzsRescue")
            {
                OzsOpenBox(b.id);
                return true;
            }
            if (name == "BtnOzsOnMap")
            {
                OzsOpenMap(b.id);
                return true;
            }
            if (name == "BtnOzsCopyId")
            {
                GetGame().CopyToClipboard(b.id);
                Hint(OZS_VppText.Fill("#STR_OZS_VPP_BX_COPIED", b.id));
                return true;
            }
            if (name == "BtnOzsLabelSave")
            {
                string newName = OzsEditText(m_OzsBoxesPane, "OzsCardName");
                string newPlace = OzsEditText(m_OzsBoxesPane, "OzsCardPlace");
                OzsBxLabel(b.id, newName, newPlace);
                return true;
            }
            if (name == "BtnOzsReport" || name == "BtnOzsCloseNow" || name == "BtnOzsMoveHere")
            {
                OzsBxLive(name, b.id);
                return true;
            }
            if (name == "BtnOzsRemove")
            {
                string question = OZS_VppText.Fill("#STR_OZS_VPP_BX_C_REMOVE", OZS_VppText.Title(b));
                Confirm(question, Widget.TranslateString("#STR_OZS_VPP_BX_YES_REMOVE"), "ozs:bx:remove:" + b.id);
                return true;
            }
        }

        // The locker's card.
        if (m_OzsPick.IndexOf("locker:") == 0)
        {
            OZS_VLocker l = OzsFindLocker(m_OzsPick.Substring(7, m_OzsPick.Length() - 7));
            if (l)
            {
                if (name == "BtnOzsLkTeleport")
                {
                    OzsTeleport(l.id, l.pos);
                    return true;
                }
                if (name == "BtnOzsLkOnMap")
                {
                    OzsOpenMap(m_OzsPick);
                    return true;
                }
                if (name == "BtnOzsLkCopyId")
                {
                    GetGame().CopyToClipboard(l.id);
                    Hint(OZS_VppText.Fill("#STR_OZS_VPP_BX_COPIED", l.id));
                    return true;
                }
                if (name == "BtnOzsLkLabelSave")
                {
                    string lkName = OzsEditText(m_OzsBxLockerCard, "OzsLkName");
                    string lkPlace = OzsEditText(m_OzsBxLockerCard, "OzsLkPlace");
                    OzsBxLabel("locker:" + l.anchor, lkName, lkPlace);
                    return true;
                }
            }
        }
        return super.OzsClick(w);
    }

    override bool OzsChange(Widget w, bool finished)
    {
        if (m_Shown != OZS_PAGE_BOXES || w.GetName() != "OzsFind")
            return super.OzsChange(w, finished);
        string text = OzsEditText(m_OzsBoxesPane, "OzsFind");
        text.TrimInPlace();
        m_OzsBxFind = OZ_VppFold.Lower(text);
        OzsBxBuild();
        return true;
    }

    protected void OzsBxRefilter()
    {
        OzsBxPaintFilters();
        OzsBxBuild();
    }

    // A pick of the list: the card shows it, and a box is asked for whole (its classes,
    // its cells, its version's moment) -- it becomes the box the detail pages show.
    protected void OzsBxPick(string key)
    {
        m_OzsPick = key;
        m_OzsBxLine = "";
        if (key.IndexOf("locker:") != 0)
        {
            if (key != m_OzsBoxId)
            {
                m_OzsBoxId = key;
                m_OzsBox = new OZS_VBoxAnswer();
            }
            OzsAskBox();
            OzsNameBox();
        }
        OzsBxPaintRows();
        OzsBxCard();
    }

    // «Скриня, на яку дивлюся»: the entry nearest to the camera's ray within 8 m, else the
    // nearest within 5 m of the admin. The positions come with the list.
    protected void OzsBxLookAt()
    {
        vector from = GetGame().GetCurrentCameraPosition();
        vector dir = GetGame().GetCurrentCameraDirection();
        vector me;
        bool haveMe = OzsMe(me);
        string best = "";
        float bestRay = 1.5;
        string nearKey = "";
        float nearDist = 5;
        int i;
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            // Only what stands in the world now: an absent box's last spot is no box in
            // front of anyone (the stand picked one 1.6 m from the locker in view).
            if (b.status == "removed" || !OzsInWorldNow(b.id))
                continue;
            OzsBxLookOne(b.id, b.pos, from, dir, me, haveMe, best, bestRay, nearKey, nearDist);
        }
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            if (l.status == "removed" || l.world == "no")
                continue;
            OzsBxLookOne("locker:" + l.anchor, l.pos, from, dir, me, haveMe, best, bestRay, nearKey, nearDist);
        }
        string pick = best;
        if (pick == "")
            pick = nearKey;
        if (pick == "")
        {
            Hint("#STR_OZS_VPP_BX_LOOK_NONE");
            return;
        }
        // The pick shows in the list whatever its filters say.
        m_OzsBxKind = "";
        m_OzsBxStatus = 4;
        m_OzsBxWorld = 0;
        m_OzsBxSize = 0;
        m_OzsBxFind = "";
        OzsEditSet(m_OzsBoxesPane, "OzsFind", "");
        OzsBxPaintFilters();
        OzsBxBuild();
        OzsBxPick(pick);
    }

    protected void OzsBxLookOne(string key, string pos, vector from, vector dir, vector me, bool haveMe, inout string best, inout float bestRay, inout string nearKey, inout float nearDist)
    {
        vector at;
        if (!OZS_VppText.Spot(pos, at))
            return;
        vector rel = at - from;
        float along = vector.Dot(rel, dir);
        if (along > 0 && along < 8)
        {
            vector onRay = from + dir * along;
            float off = vector.Distance(at, onRay);
            if (off < bestRay)
            {
                bestRay = off;
                best = key;
            }
        }
        if (haveMe)
        {
            float d = OZS_VppText.Metres(me, at);
            if (d < nearDist)
            {
                nearDist = d;
                nearKey = key;
            }
        }
    }

    protected void OzsBxLabel(string id, string name, string place)
    {
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", id);
        j.PutStr("name", name);
        j.PutStr("place", place);
        OzsAsk(OZS_VppOp.LABEL, j.Text());
    }

    protected void OzsBxLive(string button, string id)
    {
        string op = OZS_VppOp.REPORT;
        if (button == "BtnOzsCloseNow")
            op = OZS_VppOp.CLOSE;
        if (button == "BtnOzsMoveHere")
            op = OZS_VppOp.MOVEHERE;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", id);
        j.PutStr("tag", "bx");
        OzsAsk(op, j.Text());
    }

    protected void OzsBxGiveKit()
    {
        array<string> kits = {"OZ_StorageBoxKit_Large", "OZ_StorageBoxKit_Medium", "OZ_StorageBoxKit_Small", "OZ_StorageBoxKit_Fridge", "OZ_StashAnchorKit"};
        string to = "hands";
        if (m_OzsBxKitTo == 1)
            to = "feet";
        else if (m_OzsBxKitTo >= 2 && m_OzsBxKitTo - 2 < m_OzsOnline.players.Count())
            to = m_OzsOnline.players[m_OzsBxKitTo - 2].uid;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("kit", kits[m_OzsBxKit]);
        j.PutStr("to", to);
        OzsAsk(OZS_VppOp.KIT, j.Text());
    }

    // Whether a[i] is more than b[i], each read into a local first.
    protected bool OzsBxMore(array<float> a, array<int> b, int i)
    {
        float x = a[i];
        int y = b[i];
        return x > y;
    }

    // A kit's class in its own words (the mod's string table).
    protected string OzsBxKitKey(string cls)
    {
        if (cls == "OZ_StorageBoxKit_Small")
            return "#STR_OZS_KIT_SMALL";
        if (cls == "OZ_StorageBoxKit_Medium")
            return "#STR_OZS_KIT_MEDIUM";
        if (cls == "OZ_StorageBoxKit_Large")
            return "#STR_OZS_KIT_LARGE";
        if (cls == "OZ_StorageBoxKit_Fridge")
            return "#STR_OZS_KIT_FRIDGE";
        if (cls == "OZ_StashAnchorKit")
            return "#STR_OZS_KIT_STASH";
        return cls;
    }

    override void OzsConfirm(string action)
    {
        if (action.IndexOf("ozs:bx:remove:") == 0)
        {
            string id = action.Substring(14, action.Length() - 14);
            OZS_VppJson j = new OZS_VppJson();
            j.PutStr("id", id);
            j.PutStr("tag", "bx");
            OzsAsk(OZS_VppOp.REMOVE, j.Text());
            return;
        }
        super.OzsConfirm(action);
    }

    // ================================================== answers

    override void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        string err;
        if (op == OZS_VppOp.BOX && ok && m_Shown == OZS_PAGE_BOXES)
        {
            OzsBxCard();
            return;
        }
        if (op == OZS_VppOp.LABEL)
        {
            if (ok)
            {
                Hint("#STR_OZS_VPP_BX_LABEL_SAVED");
                OzsAskList(true);
            }
            else
                OzsSayRefused(json, error);
            return;
        }
        if (op == OZS_VppOp.REPORT || op == OZS_VppOp.CLOSE || op == OZS_VppOp.MOVEHERE || op == OZS_VppOp.REMOVE)
        {
            OzsBxLiveAnswer(op, ok, json, error);
            return;
        }
        if (op == OZS_VppOp.TELEPORT)
        {
            if (ok)
                Hint("#STR_OZS_VPP_BX_TELEPORTED");
            else
                OzsSayRefused(json, error);
            return;
        }
        if (op == OZS_VppOp.KIT)
        {
            if (!ok)
            {
                OzsSayRefused(json, error);
                return;
            }
            OZS_VppDone d = new OZS_VppDone();
            if (JsonFileLoader<OZS_VppDone>.LoadData(json, d, err))
            {
                string where = "#STR_OZS_VPP_KIT_WHERE_" + d.where;
                where.ToUpper();
                string kitName = OZS_VppText.Tr(OzsBxKitKey(d.kit));
                string whereWords = OZS_VppText.Tr(where);
                string said = OZS_VppText.Fill("#STR_OZS_VPP_KIT_GIVEN", kitName, d.who, whereWords);
                Hint(said);
            }
            return;
        }
    }

    // A live command's answer on the card's line, in the admin's words.
    protected void OzsBxLiveAnswer(string op, bool ok, string json, string error)
    {
        int h;
        int m;
        int s;
        GetHourMinuteSecond(h, m, s);
        string clock = h.ToString() + ":";
        if (m < 10)
            clock = clock + "0";
        clock = clock + m.ToString();
        string err;
        if (!ok)
        {
            m_OzsBxLine = clock + " · " + OZS_VppText.Refused(json, error);
            m_OzsBxLineColor = OZS_VppText.Bad();
            OzsBxCard();
            return;
        }
        string line = "";
        if (op == OZS_VppOp.REPORT)
        {
            OZS_VppReport r = new OZS_VppReport();
            if (JsonFileLoader<OZS_VppReport>.LoadData(json, r, err))
            {
                string session = OZS_VppText.Tr("#STR_OZS_VPP_BX_NO_SESSION");
                if (r.session)
                {
                    string names = "";
                    for (int i = 0; i < r.watchers.Count(); i++)
                    {
                        if (names != "")
                            names = names + ", ";
                        names = names + r.watchers[i];
                    }
                    session = OZS_VppText.Fill("#STR_OZS_VPP_BX_SESSION", names);
                }
                string state = OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
                if (r.state != "CLOSED" && r.state != "")
                    state = r.state;
                line = OZS_VppText.Fill("#STR_OZS_VPP_BX_REPORT", state, r.stored.ToString(), session);
            }
        }
        else
        {
            OZS_VppDone d = new OZS_VppDone();
            JsonFileLoader<OZS_VppDone>.LoadData(json, d, err);
            if (op == OZS_VppOp.CLOSE)
                line = OZS_VppText.Fill("#STR_OZS_VPP_BX_CLOSED_NOW", d.watchers.ToString());
            if (op == OZS_VppOp.MOVEHERE)
                line = OZS_VppText.Fill("#STR_OZS_VPP_BX_MOVED", OZS_VppText.Pos(d.pos));
            if (op == OZS_VppOp.REMOVE)
                line = OZS_VppText.Fill("#STR_OZS_VPP_BX_REMOVED", OZS_VppText.Pos(d.pos));
        }
        m_OzsBxLine = clock + " · " + line;
        m_OzsBxLineColor = OZS_VppText.Ok();
        Hint(line);
        if (op != OZS_VppOp.REPORT)
            OzsAskList(true);
        OzsBxCard();
    }
}

#endif
#endif
#endif
