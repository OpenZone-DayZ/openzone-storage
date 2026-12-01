// The page Полиця of the module «Сховище» (design docs/specs/2026-12-01-openzone-storage-vpp-design.md
// §7, §8): the roots the game could not put back into a box, and the ones an admin set
// aside. Each lies as a whole tree; from here it goes back to its box or is thrown away.
//
// A layer of OZ_VppAdminMenu (OZS_VppPane.c is the base): members start with OzsSh.
// The board is StorageShelf.dc.html; ui/css2layout/ozs_vpp_shelf.txt names the widgets.

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    protected ref OZ_VppFlexRows m_OzsShRows;
    protected ref OZ_VppFlexRows m_OzsShNodes;
    protected ref OZS_VShelf m_OzsShData;
    // The picked root's number on the shelf (-1: none), the chip's reason ("" all), the
    // text of the search field.
    protected int m_OzsShPick;
    protected string m_OzsShWhy;
    protected string m_OzsShSeek;

    override protected void OzsCreated()
    {
        super.OzsCreated();
        m_OzsShData = new OZS_VShelf();
        m_OzsShPick = -1;
        m_OzsShWhy = "";
        m_OzsShSeek = "";
        if (!m_OzsShelfPane)
            return;
        m_OzsShRows = new OZ_VppFlexRows(m_Flex, m_OzsShelfPane.FindAnyWidget("OzsShListRows"), OZS_LAYOUTS + "ozs_vpp_shelf_row.layout", "OZS_ShelfRow", 939, 46);
        m_OzsShNodes = new OZ_VppFlexRows(m_Flex, m_OzsShelfPane.FindAnyWidget("OzsShNodesRows"), OZS_LAYOUTS + "ozs_vpp_shelf_node.layout", "OZS_ShelfNode", 360, 18);
        OzsShBuild();
    }

    override protected void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_SHELF)
            return;
        OzsShAsk();
        OzsShBuild();
    }

    protected void OzsShAsk()
    {
        OzsAsk(OZS_VppOp.PARKED, "{}");
        OzsAskList(false);
    }

    override protected void OzsResized()
    {
        super.OzsResized();
        if (m_OzsShRows)
            m_OzsShRows.Fit();
        if (m_OzsShNodes)
            m_OzsShNodes.Fit();
    }

    override protected void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown == OZS_PAGE_SHELF)
            OzsShBuild();
    }

    override protected void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        if (op == OZS_VppOp.PARKED)
        {
            if (ok)
                OzsShTake(json);
            return;
        }
        if (op != OZS_VppOp.UNPARK && op != OZS_VppOp.DISCARD)
            return;
        if (!ok)
            return;
        if (m_Shown == OZS_PAGE_SHELF)
        {
            if (op == OZS_VppOp.UNPARK)
                Hint(OZS_VppText.Tr("#STR_OZS_VPP_SH_RETURNED"));
            else
                Hint(OZS_VppText.Tr("#STR_OZS_VPP_SH_DISCARDED"));
        }
        OzsAsk(OZS_VppOp.PARKED, "{}");
        OzsAskList(true);
    }

    protected void OzsShTake(string json)
    {
        OZS_VShelf d = new OZS_VShelf();
        string err;
        if (!JsonFileLoader<OZS_VShelf>.LoadData(json, d, err))
        {
            OZ_Log.Warn("storage vpp: the shelf did not read: " + err);
            return;
        }
        m_OzsShData = d;
        OzsShBuild();
    }

    override protected bool OzsClick(Widget w)
    {
        if (!m_OzsShelfPane || !w)
            return super.OzsClick(w);
        string name = w.GetName();
        if (name == "BtnOzsShRefresh")
        {
            OzsShAsk();
            return true;
        }
        if (name.IndexOf("BtnOzsShWhy") == 0 && name.Length() == 12)
        {
            string digit = name.Substring(11, 1);
            array<string> keys = {"", "missing_class", "refused", "desync", "no_room", "admin"};
            int n = digit.ToInt();
            if (n >= 0 && n < keys.Count())
            {
                m_OzsShWhy = keys[n];
                OzsShBuild();
            }
            return true;
        }
        if (m_OzsShRows)
        {
            int at = m_OzsShRows.IndexOf(w);
            if (at != -1)
            {
                string key = m_OzsShRows.Key(at);
                m_OzsShPick = key.ToInt();
                OzsShPaintRows();
                OzsShSide();
                return true;
            }
        }
        OZS_VParked pk = OzsShParked(m_OzsShPick);
        if (!pk)
            return super.OzsClick(w);
        if (name == "BtnOzsShReturn")
        {
            string idText = pk.id.ToString();
            string ask = OZS_VppText.Fill("#STR_OZS_VPP_SH_ASK_RETURN", pk.t, idText);
            string yes = OZS_VppText.Tr("#STR_OZS_VPP_SH_YES_RETURN");
            ConfirmApply(ask, yes, "ozs:sh:return:" + idText);
            return true;
        }
        if (name == "BtnOzsShDiscard")
        {
            string idText2 = pk.id.ToString();
            string ask2 = OZS_VppText.Fill("#STR_OZS_VPP_SH_ASK_DISCARD", pk.t, idText2);
            string yes2 = OZS_VppText.Tr("#STR_OZS_VPP_SH_YES_DISCARD");
            Confirm(ask2, yes2, "ozs:sh:discard:" + idText2);
            return true;
        }
        if (name == "BtnOzsShOpenBox")
        {
            OzsOpenBox(pk.box);
            return true;
        }
        if (name == "BtnOzsShTeleport")
        {
            string spot = OzsShPosOf(pk.box);
            OzsTeleport(pk.box, spot);
            return true;
        }
        return super.OzsClick(w);
    }

    override protected bool OzsChange(Widget w, bool finished)
    {
        if (m_OzsShelfPane && w && w.GetName() == "OzsShFind")
        {
            m_OzsShSeek = OzsEditText(m_OzsShelfPane, "OzsShFind");
            OzsShBuild();
            return true;
        }
        return super.OzsChange(w, finished);
    }

    override protected void OzsConfirm(string action)
    {
        if (action.IndexOf("ozs:sh:") != 0)
        {
            super.OzsConfirm(action);
            return;
        }
        string tail = action.Substring(7, action.Length() - 7);
        int cut = tail.IndexOf(":");
        if (cut < 0)
            return;
        string what = tail.Substring(0, cut);
        string arg = tail.Substring(cut + 1, tail.Length() - cut - 1);
        OZS_VppJson j = new OZS_VppJson();
        j.PutInt("parked", arg.ToInt());
        if (what == "return")
            OzsAsk(OZS_VppOp.UNPARK, j.Text());
        else if (what == "discard")
            OzsAsk(OZS_VppOp.DISCARD, j.Text());
    }

    // ================================================== what the page shows

    protected OZS_VParked OzsShParked(int id)
    {
        if (id < 0)
            return null;
        for (int i = 0; i < m_OzsShData.parked.Count(); i++)
        {
            if (m_OzsShData.parked[i].id == id)
                return m_OzsShData.parked[i];
        }
        return null;
    }

    // The owner's name of a stash by its id; empty when the list does not name it.
    protected string OzsShStashOwner(string id)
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

    // The spot of a box, or of the locker that holds a stash; empty when unknown.
    protected string OzsShPosOf(string id)
    {
        OZS_VBox b = OzsFindBox(id);
        if (b)
            return b.pos;
        int i;
        int j;
        for (i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            for (j = 0; j < l.stashes.Count(); j++)
            {
                if (l.stashes[j].id == id)
                    return l.pos;
            }
        }
        return "";
    }

    // «Склад біля ангару», «Скриня #4013», «Схрон Lis».
    protected string OzsShTitle(OZS_VParked p)
    {
        if (p.box.IndexOf("s_") == 0)
        {
            string owner = OzsShStashOwner(p.box);
            if (owner == "")
                return OZS_VppText.Tr("#STR_OZS_VPP_ST_STASH");
            return OZS_VppText.Fill("#STR_OZS_VPP_STASH_OF", owner);
        }
        OZS_VBox b = OzsFindBox(p.box);
        if (b)
            return OZS_VppText.Title(b);
        if (p.boxName != "")
            return p.boxName;
        return OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(p.box));
    }

    // «велика скриня · #4013».
    protected string OzsShSub(OZS_VParked p)
    {
        string cls = p.boxCls;
        OZS_VBox b = OzsFindBox(p.box);
        if (b && b.cls != "")
            cls = b.cls;
        if (p.box.IndexOf("s_") == 0)
            cls = "OZ_PersonalStash";
        string tag = OZS_VppText.Tag(p.box);
        if (cls == "")
            return tag;
        string size = OZS_VppText.SizeName(cls);
        return size + " · " + tag;
    }

    protected string OzsShWord(string reason)
    {
        string key = "#STR_OZS_VPP_R_" + reason;
        key.ToUpper();
        string got = Widget.TranslateString(key);
        if (got != "" && got.IndexOf("STR_") == -1)
            return got;
        return reason;
    }

    protected string OzsShExplain(string reason)
    {
        string key = "#STR_OZS_VPP_RX_" + reason;
        key.ToUpper();
        string got = Widget.TranslateString(key);
        if (got != "" && got.IndexOf("STR_") == -1)
            return got;
        return "";
    }

    // The ground of a reason's badge: missing class and no room are alerts, a refusal
    // and a desync are bad, an admin's own is the accent.
    protected int OzsShGround(string reason)
    {
        if (reason == "missing_class" || reason == "no_room")
            return OZS_VppText.AlertGround();
        if (reason == "refused" || reason == "desync")
            return OZS_VppText.BadGround();
        return OZS_VppText.Picked();
    }

    protected int OzsShInk(string reason)
    {
        if (reason == "missing_class" || reason == "no_room")
            return OZS_VppText.Alert();
        if (reason == "refused" || reason == "desync")
            return OZS_VppText.Bad();
        return OZS_VppText.Accent();
    }

    // What the search field and the chip let through.
    protected bool OzsShMatch(OZS_VParked p)
    {
        if (m_OzsShWhy != "" && p.reason != m_OzsShWhy)
            return false;
        if (m_OzsShSeek == "")
            return true;
        string q = m_OzsShSeek;
        q.TrimInPlace();
        q.ToLower();
        if (q == "")
            return true;
        string cls = p.t;
        cls.ToLower();
        if (cls.IndexOf(q) != -1)
            return true;
        string box = OzsShTitle(p);
        box.ToLower();
        return box.IndexOf(q) != -1;
    }

    protected void OzsShBuild()
    {
        if (!m_OzsShelfPane || !m_OzsShRows)
            return;
        int i;
        OZS_VParked p;

        // The chips: every reason with how many roots it holds.
        array<string> keys = {"", "missing_class", "refused", "desync", "no_room", "admin"};
        array<int> counts = {0, 0, 0, 0, 0, 0};
        counts[0] = m_OzsShData.parked.Count();
        for (i = 0; i < m_OzsShData.parked.Count(); i++)
        {
            p = m_OzsShData.parked[i];
            int at = keys.Find(p.reason);
            if (at > 0)
                counts[at] = counts[at] + 1;
        }
        for (i = 0; i < keys.Count(); i++)
        {
            string word = OZS_VppText.Tr("#STR_OZS_VPP_SH_ALL");
            if (i > 0)
                word = OzsShWord(keys[i]);
            string n = counts[i].ToString();
            string label = OZS_VppText.Fill("#STR_OZS_VPP_SH_CHIP", word, n);
            string widgetName = "BtnOzsShWhy" + i.ToString();
            Widget chip = OzsW(m_OzsShelfPane, widgetName);
            OzsSet(m_OzsShelfPane, "BtnOzsShWhyText" + i.ToString(), label);
            if (keys[i] == m_OzsShWhy)
            {
                OZ_VppFlex.Paint(chip, widgetName + "Edge", OZS_VppText.Picked());
                OZ_VppFlex.Paint(chip, widgetName + "Bg", OZS_VppText.Picked());
            }
            else
            {
                OZ_VppFlex.Paint(chip, widgetName + "Edge", OZS_VppText.Edge());
                OZ_VppFlex.Paint(chip, widgetName + "Bg", OZS_VppText.Panel());
            }
        }

        // The pick must be on the list: else the first row is.
        OZS_VParked pk = OzsShParked(m_OzsShPick);
        bool shown = false;
        if (pk)
            shown = OzsShMatch(pk);
        if (!shown)
        {
            m_OzsShPick = -1;
            for (i = 0; i < m_OzsShData.parked.Count(); i++)
            {
                if (OzsShMatch(m_OzsShData.parked[i]))
                {
                    m_OzsShPick = m_OzsShData.parked[i].id;
                    break;
                }
            }
        }

        m_OzsShRows.Clear();
        int made = 0;
        for (i = 0; i < m_OzsShData.parked.Count() && made < 300; i++)
        {
            p = m_OzsShData.parked[i];
            if (!OzsShMatch(p))
                continue;
            Widget row = m_OzsShRows.Add(p.id.ToString());
            if (!row)
                continue;
            made++;
            string idText = p.id.ToString();
            string box = OzsShTitle(p);
            string sub = OzsShSub(p);
            string when = OZS_VppText.Stamp(p.at);
            string reasonWord = OzsShWord(p.reason);
            string tree = OzsShTreeLine(p);
            string from = p.from.ToString();
            OzsSet(row, "ShRowId", idText);
            OzsSet(row, "ShRowBox", box);
            OzsSet(row, "ShRowBoxSub", sub);
            OzsSet(row, "ShRowWhen", when);
            OzsSetColor(row, "ShRowWhyText", reasonWord, OzsShInk(p.reason));
            OZ_VppFlex.Paint(row, "ShRowWhyBg", OzsShGround(p.reason));
            OzsSet(row, "ShRowCls", p.t);
            OzsSet(row, "ShRowTree", tree);
            OzsSet(row, "ShRowFrom", from);
        }
        m_OzsShRows.Fit();
        OzsShPaintRows();
        OzsShSide();
    }

    // The nested classes of a root as one line.
    protected string OzsShTreeLine(OZS_VParked p)
    {
        if (p.tree == "")
            return OZS_VppText.Tr("#STR_OZS_VPP_SH_NO_NESTED");
        return p.tree;
    }

    // The picked row has its ground and its bar.
    protected void OzsShPaintRows()
    {
        if (!m_OzsShRows)
            return;
        for (int i = 0; i < m_OzsShRows.Count(); i++)
        {
            Widget row = m_OzsShRows.Row(i);
            bool picked = m_OzsShRows.Key(i) == m_OzsShPick.ToString();
            if (picked)
                OZ_VppFlex.Paint(row, "OZS_ShelfRowBg", OZS_VppText.Picked());
            else
                OZ_VppFlex.Paint(row, "OZS_ShelfRowBg", OZS_VppText.Panel());
            OzsShowW(row, "OZS_ShelfRowBar", picked);
        }
    }

    // The side panel: the picked root, its tree, why it is here, what can be done.
    protected void OzsShSide()
    {
        if (!m_OzsShelfPane || !m_OzsShNodes)
            return;
        OZS_VParked p = OzsShParked(m_OzsShPick);
        m_OzsShNodes.Clear();
        bool has = p != null;
        OzsShowW(m_OzsShelfPane, "OzsShHeadWhy", has);
        OzsShowW(m_OzsShelfPane, "BtnOzsShReturn", has);
        OzsShowW(m_OzsShelfPane, "BtnOzsShDiscard", has);
        OzsShowW(m_OzsShelfPane, "BtnOzsShOpenBox", has);
        if (!has)
        {
            OzsSet(m_OzsShelfPane, "OzsShHead", "—");
            OzsSetRich(m_OzsShelfPane, "OzsShWhere", "#STR_OZS_VPP_SH_EMPTY");
            OzsSetRich(m_OzsShelfPane, "OzsShExplain", "");
            OzsShowW(m_OzsShelfPane, "BtnOzsShTeleport", false);
            m_OzsShNodes.Fit();
            return;
        }
        OzsSet(m_OzsShelfPane, "OzsShHead", p.t);
        OzsSetColor(m_OzsShelfPane, "OzsShHeadWhyText", OzsShWord(p.reason), OzsShInk(p.reason));
        OZ_VppFlex.Paint(m_OzsShelfPane, "OzsShHeadWhyBg", OzsShGround(p.reason));

        string idText = p.id.ToString();
        string box = OzsShTitle(p);
        string sub = OzsShSub(p);
        string when = OZS_VppText.Stamp(p.at);
        string from = p.from.ToString();
        string a = OZS_VppText.Fill("#STR_OZS_VPP_SH_WHERE_A", idText, box, sub);
        string b = OZS_VppText.Fill("#STR_OZS_VPP_SH_WHERE_B", when, from);
        OzsSetRich(m_OzsShelfPane, "OzsShWhere", a + b);
        OzsSetRich(m_OzsShelfPane, "OzsShExplain", OzsShExplain(p.reason));

        // The tree: the root, then each class of the summary one step in.
        Widget root = m_OzsShNodes.Add("0");
        if (root)
            OzsSetColor(root, "ShelfNodeText", p.t, OZS_VppText.Ink());
        array<string> parts = new array<string>();
        OzsShSplit(p.tree, parts);
        for (int i = 0; i < parts.Count(); i++)
        {
            string text = "    " + parts[i];
            Widget node = m_OzsShNodes.Add((i + 1).ToString());
            if (node)
                OzsSetColor(node, "ShelfNodeText", text, OZS_VppText.Muted());
        }
        m_OzsShNodes.Fit();

        string spot = OzsShPosOf(p.box);
        vector at;
        bool known = OZS_VppText.Spot(spot, at);
        OzsShowW(m_OzsShelfPane, "BtnOzsShTeleport", known);
    }

    // "Rag ×6, Morphine" into its entries.
    protected void OzsShSplit(string s, array<string> o)
    {
        string rest = s;
        int cut = rest.IndexOf(", ");
        while (cut != -1)
        {
            o.Insert(rest.Substring(0, cut));
            rest = rest.Substring(cut + 2, rest.Length() - cut - 2);
            cut = rest.IndexOf(", ");
        }
        if (rest != "")
            o.Insert(rest);
    }
}

#endif
#endif
#endif
