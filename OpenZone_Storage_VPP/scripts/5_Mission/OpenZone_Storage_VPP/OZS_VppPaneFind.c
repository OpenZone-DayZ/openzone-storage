// The page Пошук предмета of the module «Сховище» (design docs/specs/2026-12-01-openzone-storage-vpp-design.md
// §7, §8): in which boxes and stashes a class lies -- with what is nested in weapons,
// clothes and backpacks -- nearest first, and who took it last.
//
// A layer of OZ_VppAdminMenu (OZS_VppPane.c is the base): members start with OzsFd.
// The board is StorageFind.dc.html; ui/css2layout/ozs_vpp_find.txt names the widgets.

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    protected ref OZ_VppFlexRows m_OzsFdRows;
    protected ref OZ_VppFlexRows m_OzsFdPlaces;
    protected ref OZS_VFind m_OzsFdData;
    // Whether a search was answered, the order of the rows (indexes of the answer's items),
    // and each row's health share for the bar.
    protected bool m_OzsFdAsked;
    protected ref array<int> m_OzsFdOrder;
    protected ref array<float> m_OzsFdShare;

    override protected void OzsCreated()
    {
        super.OzsCreated();
        m_OzsFdData = new OZS_VFind();
        m_OzsFdAsked = false;
        m_OzsFdOrder = new array<int>();
        m_OzsFdShare = new array<float>();
        if (!m_OzsFindPane)
            return;
        m_OzsFdRows = new OZ_VppFlexRows(m_Flex, m_OzsFindPane.FindAnyWidget("OzsFdListRows"), OZS_LAYOUTS + "ozs_vpp_found_row.layout", "OZS_FoundRow", 979, 46);
        m_OzsFdPlaces = new OZ_VppFlexRows(m_Flex, m_OzsFindPane.FindAnyWidget("OzsFdPlacesRows"), OZS_LAYOUTS + "ozs_vpp_find_place.layout", "OZS_FindPlace", 344, 20);
        OzsFdBuild();
    }

    override protected void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_FIND)
            return;
        OzsAskList(false);
        OzsFdBuild();
    }

    override protected void OzsResized()
    {
        super.OzsResized();
        if (m_OzsFdRows)
            m_OzsFdRows.Fit();
        if (m_OzsFdPlaces)
            m_OzsFdPlaces.Fit();
        OzsFdShape();
    }

    override protected void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown == OZS_PAGE_FIND && m_OzsFdAsked)
            OzsFdBuild();
    }

    override protected void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        if (op != OZS_VppOp.FIND || !ok)
            return;
        OZS_VFind d = new OZS_VFind();
        string err;
        if (!JsonFileLoader<OZS_VFind>.LoadData(json, d, err))
        {
            OZ_Log.Warn("storage vpp: a find did not read: " + err);
            return;
        }
        m_OzsFdData = d;
        m_OzsFdAsked = true;
        OzsFdBuild();
    }

    // Ask for the class typed in the field.
    protected void OzsFdSearch()
    {
        if (!m_OzsFindPane)
            return;
        string t = OzsEditText(m_OzsFindPane, "OzsFdClass");
        t.TrimInPlace();
        if (t == "")
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("t", t);
        OzsAsk(OZS_VppOp.FIND, j.Text());
        OzsAskList(false);
        OzsSet(m_OzsFindPane, "OzsFdCount", "#STR_OZS_VPP_FD_WAIT");
    }

    override protected bool OzsChange(Widget w, bool finished)
    {
        if (finished && m_OzsFindPane && w && w.GetName() == "OzsFdClass")
        {
            OzsFdSearch();
            return true;
        }
        return super.OzsChange(w, finished);
    }

    override protected bool OzsClick(Widget w)
    {
        if (!m_OzsFindPane || !w)
            return super.OzsClick(w);
        string name = w.GetName();
        if (name == "BtnOzsFdGo")
        {
            OzsFdSearch();
            return true;
        }
        if (name == "BtnOzsFdLastPlayer")
        {
            if (m_OzsFdData.last.uid != "")
                OzsOpenPlayer(m_OzsFdData.last.uid);
            return true;
        }
        if (!m_OzsFdRows)
            return super.OzsClick(w);
        int at = m_OzsFdRows.IndexOf(w);
        if (at == -1)
            return super.OzsClick(w);
        string key = m_OzsFdRows.Key(at);
        int idx = key.ToInt();
        if (idx < 0 || idx >= m_OzsFdData.items.Count())
            return true;
        OZS_VFound it = m_OzsFdData.items[idx];
        string pname = "";
        Widget par = w.GetParent();
        if (par)
            pname = par.GetName();
        if (name == "FdRowOpen" || pname == "FdRowOpen")
        {
            OzsOpenBox(it.box);
            return true;
        }
        if (name == "FdRowTeleport" || pname == "FdRowTeleport")
        {
            if (!OzsFdAbsent(it))
                OzsTeleport(it.box, it.pos);
            return true;
        }
        return super.OzsClick(w);
    }

    // ================================================== what the page shows

    protected bool OzsFdStash(OZS_VFound it)
    {
        return it.kind == "stash" || it.box.IndexOf("s_") == 0;
    }

    // The engine has no such box: the record says it is out of the world, and the live
    // answer does not list it. A stash is never absent (it lives in its locker).
    protected bool OzsFdAbsent(OZS_VFound it)
    {
        if (OzsFdStash(it))
            return false;
        if (it.world != "no")
            return false;
        return !OzsInWorldNow(it.box);
    }

    protected string OzsFdOwner(string id)
    {
        int i;
        int j;
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            for (j = 0; j < l.stashes.Count(); j++)
            {
                if (l.stashes[j].id == id)
                    return l.stashes[j].ownerName;
            }
        }
        return "";
    }

    // «Склад біля ангару», «Скриня #4013», «Схрон Сокіл».
    protected string OzsFdTitle(string id, string name)
    {
        if (id.IndexOf("s_") == 0)
        {
            string owner = OzsFdOwner(id);
            if (owner == "")
                return OZS_VppText.Tr("#STR_OZS_VPP_ST_STASH");
            return OZS_VppText.Fill("#STR_OZS_VPP_STASH_OF", owner);
        }
        if (name != "")
            return name;
        OZS_VBox b = OzsFindBox(id);
        if (b)
            return OZS_VppText.Title(b);
        return OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(id));
    }

    protected string OzsFdSub(OZS_VFound it)
    {
        string cls = it.boxCls;
        if (OzsFdStash(it))
            cls = "OZ_PersonalStash";
        string tag = OZS_VppText.Tag(it.box);
        if (cls == "")
            return tag;
        string size = OZS_VppText.SizeName(cls);
        return size + " · " + tag;
    }

    // A quantity: a whole number, as the game keeps it.
    protected string OzsFdNumber(float f)
    {
        int n = Math.Round(f);
        return n.ToString();
    }

    protected string OzsFdWhere(OZS_VFound it)
    {
        if (it.loc == 2)
            return OZS_VppText.SlotName(it.slot);
        string row = it.row.ToString();
        string col = it.col.ToString();
        return row + "," + col;
    }

    protected void OzsFdBuild()
    {
        if (!m_OzsFindPane || !m_OzsFdRows || !m_OzsFdPlaces)
            return;
        int i;
        int j;
        OZS_VFound it;

        // Nearest first (the box's spot against the admin's own).
        array<int> order = new array<int>();
        array<float> dist = new array<float>();
        int total = m_OzsFdData.items.Count();
        if (total > 300)
            total = 300;
        float metres;
        int pos;
        for (i = 0; i < total; i++)
        {
            it = m_OzsFdData.items[i];
            metres = OzsMetres(it.pos);
            pos = order.Count();
            while (pos > 0 && dist[pos - 1] > metres)
                pos--;
            order.InsertAt(i, pos);
            dist.InsertAt(metres, pos);
        }
        m_OzsFdOrder = order;

        m_OzsFdRows.Clear();
        m_OzsFdShare = new array<float>();
        for (i = 0; i < order.Count(); i++)
        {
            it = m_OzsFdData.items[order[i]];
            Widget row = m_OzsFdRows.Add(order[i].ToString());
            if (!row)
            {
                m_OzsFdShare.Insert(0);
                continue;
            }
            bool stash = OzsFdStash(it);
            bool absent = OzsFdAbsent(it);
            string title = OzsFdTitle(it.box, it.boxName);
            string sub = OzsFdSub(it);
            string state = OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
            int ink = OZS_VppText.Ok();
            int ground = OZS_VppText.OkGround();
            if (stash)
                state = OZS_VppText.Tr("#STR_OZS_VPP_ST_STASH");
            else if (absent)
            {
                state = OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
                ink = OZS_VppText.Bad();
                ground = OZS_VppText.BadGround();
            }
            else if (it.status == "open")
            {
                state = OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN");
                ink = OZS_VppText.Accent();
                ground = OZS_VppText.Picked();
            }
            else if (it.status == "removed")
            {
                state = OZS_VppText.Tr("#STR_OZS_VPP_ST_REMOVED");
                ink = OZS_VppText.Bad();
                ground = OZS_VppText.BadGround();
            }
            OzsSet(row, "FdRowBox", title);
            OzsSet(row, "FdRowBoxSub", sub);
            OzsSetColor(row, "FdRowStateText", state, ink);
            OZ_VppFlex.Paint(row, "FdRowStateBg", ground);
            string where = OzsFdWhere(it);
            string qty = "—";
            if (it.qty > 0)
                qty = OzsFdNumber(it.qty);
            string away = OzsAway(it.pos);
            OzsSet(row, "FdRowCell", where);
            OzsSet(row, "FdRowQty", qty);
            OzsSet(row, "FdRowAway", away);

            // Health as the record holds it (the game's health points, -1 = the class's own,
            // a whole item): the bar is its share of the class's most, the number the points.
            float share = OZS_VppText.Share(m_OzsFdData.t, it.hp);
            string hpText = "—";
            if (it.hp >= 0)
                hpText = OzsFdNumber(it.hp);
            int hpInk = OZS_VppText.Ok();
            if (share < 0.7)
                hpInk = OZS_VppText.Alert();
            if (share < 0.3)
                hpInk = OZS_VppText.Bad();
            OzsSet(row, "FdRowHpText", hpText);
            OZ_VppFlex.Paint(row, "FdRowHpFillBg", hpInk);
            m_OzsFdShare.Insert(share);

            // An absent box has nowhere to go to: its teleport stays muted and does nothing.
            if (absent)
            {
                OZ_VppFlex.Paint(row, "FdRowTeleportBg", OZS_VppText.Panel());
                OZ_VppFlex.Paint(row, "FdRowTeleportEdge", OZS_VppText.Raised());
            }
        }
        m_OzsFdRows.Fit();
        OzsFdShape();

        OzsFdCount(order);
        OzsFdPlacesBuild(order);
        OzsFdLast();
    }

    // The health bars' fills, a share of the bar as it is sized now (after every Fit).
    protected void OzsFdShape()
    {
        if (!m_OzsFdRows)
            return;
        for (int i = 0; i < m_OzsFdRows.Count() && i < m_OzsFdShare.Count(); i++)
        {
            Widget row = m_OzsFdRows.Row(i);
            Widget bar = OzsW(row, "FdRowHp");
            Widget fill = OzsW(row, "FdRowHpFill");
            Widget inner = OzsW(row, "FdRowHpFillBg");
            if (!bar || !fill)
                continue;
            float bw;
            float bh;
            float fw;
            float fh;
            bar.GetSize(bw, bh);
            fill.GetSize(fw, fh);
            float w = bw * m_OzsFdShare[i];
            fill.SetSize(w, fh);
            if (inner)
                inner.SetSize(w, fh);
            // The state badge as wide as its word («немає у світі» is longer than the
            // board's sample).
            Widget badge = OzsW(row, "FdRowState");
            Widget badgeBg = OzsW(row, "FdRowStateBg");
            TextWidget badgeText = TextWidget.Cast(OzsW(row, "FdRowStateText"));
            float s = OZ_VppFlex.Scale();
            if (badge && badgeText)
                OZ_VppFlex.Hug(badge, badgeBg, badgeText, 6 * s);
        }
    }

    // «Знайдено N штук у M місцях: 4 скрині, 1 схрон. Порядок — від найближчого.»
    protected void OzsFdCount(array<int> order)
    {
        string t = m_OzsFdData.t;
        if (!m_OzsFdAsked)
        {
            OzsSet(m_OzsFindPane, "OzsFdCount", "#STR_OZS_VPP_FD_HINT");
            return;
        }
        if (order.Count() == 0)
        {
            string none = OZS_VppText.Fill("#STR_OZS_VPP_FD_NONE", t);
            OzsSet(m_OzsFindPane, "OzsFdCount", none);
            return;
        }
        array<string> seen = new array<string>();
        int boxes = 0;
        int stashes = 0;
        for (int i = 0; i < order.Count(); i++)
        {
            OZS_VFound it = m_OzsFdData.items[order[i]];
            if (seen.Find(it.box) != -1)
                continue;
            seen.Insert(it.box);
            if (OzsFdStash(it))
                stashes++;
            else
                boxes++;
        }
        string things = OZS_VppText.Count(order.Count(), "STR_OZS_VPP_FD_N_THINGS");
        string places = OZS_VppText.Count(seen.Count(), "STR_OZS_VPP_FD_N_PLACES");
        string kinds = "";
        if (boxes > 0)
            kinds = OZS_VppText.Count(boxes, "STR_OZS_VPP_FD_N_BOXES");
        if (stashes > 0)
        {
            if (kinds != "")
                kinds = kinds + ", ";
            kinds = kinds + OZS_VppText.Count(stashes, "STR_OZS_VPP_N_STASHES");
        }
        string line = OZS_VppText.Fill("#STR_OZS_VPP_FD_COUNT", things, places, kinds);
        OzsSet(m_OzsFindPane, "OzsFdCount", line);
    }

    // «За місцями»: each box with how many of the class it holds, nearest first.
    protected void OzsFdPlacesBuild(array<int> order)
    {
        m_OzsFdPlaces.Clear();
        array<string> ids = new array<string>();
        array<int> counts = new array<int>();
        int i;
        int at;
        OZS_VFound it;
        for (i = 0; i < order.Count(); i++)
        {
            it = m_OzsFdData.items[order[i]];
            at = ids.Find(it.box);
            if (at == -1)
            {
                ids.Insert(it.box);
                counts.Insert(1);
            }
            else
                counts[at] = counts[at] + 1;
        }
        for (i = 0; i < ids.Count(); i++)
        {
            OZS_VFound first = null;
            for (at = 0; at < order.Count(); at++)
            {
                it = m_OzsFdData.items[order[at]];
                if (it.box == ids[i])
                {
                    first = it;
                    break;
                }
            }
            if (!first)
                continue;
            string name = OzsFdTitle(first.box, first.boxName);
            if (!OzsFdStash(first))
            {
                bool lost = OzsFdAbsent(first);
                if (first.boxName != "")
                {
                    string tag = OZS_VppText.Tag(first.box);
                    name = name + " · " + tag;
                }
                if (lost)
                {
                    string gone = OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
                    name = name + " · " + gone;
                }
            }
            Widget row = m_OzsFdPlaces.Add(ids[i]);
            if (!row)
                continue;
            string n = counts[i].ToString();
            OzsSet(row, "FindPlaceName", name);
            OzsSet(row, "FindPlaceN", n);
        }
        m_OzsFdPlaces.Fit();
    }

    // The side panel's first block: who took the class last.
    protected void OzsFdLast()
    {
        OZS_VLast last = m_OzsFdData.last;
        bool took = m_OzsFdAsked && last.uid != "";
        OzsShowW(m_OzsFindPane, "BtnOzsFdLastPlayer", took);
        if (!took)
        {
            OzsSet(m_OzsFindPane, "OzsFdLastWho", "—");
            string nobody = "#STR_OZS_VPP_FD_NOBODY";
            if (!m_OzsFdAsked)
                nobody = "";
            OzsSet(m_OzsFindPane, "OzsFdLastWhen", nobody);
            return;
        }
        string who = last.name;
        if (who == "")
            who = last.uid;
        OzsSet(m_OzsFindPane, "OzsFdLastWho", who);
        string when = OZS_VppText.Stamp(last.at);
        string a = OZS_VppText.Fill("#STR_OZS_VPP_FD_LAST_A", when, m_OzsFdData.t);
        string title = OzsFdTitle(last.box, "");
        string tag = OZS_VppText.Tag(last.box);
        string b = OZS_VppText.Fill("#STR_OZS_VPP_FD_LAST_B", title, tag);
        OzsSet(m_OzsFindPane, "OzsFdLastWhen", a + b);
        string btn = OZS_VppText.Fill("#STR_OZS_VPP_FD_PLAYER", who);
        OzsSet(m_OzsFindPane, "BtnOzsFdLastPlayerText", btn);
    }
}

#endif
#endif
#endif
