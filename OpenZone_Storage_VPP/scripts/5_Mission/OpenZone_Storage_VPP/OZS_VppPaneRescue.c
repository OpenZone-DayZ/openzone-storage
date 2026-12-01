// Сховище › Скриня, якої немає у світі (design 2026-12-01 §8.3; board StorageRescue.dc.html;
// layouts ozs_vpp_rescue.layout and ozs_vpp_rescue_cls_row.layout, report
// ui/css2layout/ozs_vpp_rescue.txt).
//
// The page of a box the server did not start with, or the archive's: the cargo is whole in
// the database. The admin pours it into a closed box that stands in the world (the class
// table counts how much of it goes, by the sizes the game's config gives the classes),
// puts a new box where he stands and pours everything into it, stops the database holding
// the box open, or writes it off to the archive. Reads the box answer the base keeps
// (m_OzsBox) and the list (the targets); asks the target's own box answer for its free cells.
//
// A layer of OZ_VppAdminMenu after OZS_VppPane.c (the file names sort so).

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    // The class table's row template, in layout units (the report), and the rows it shows.
    static const float OZS_RS_ROW_W = 686;
    static const float OZS_RS_ROW_H = 29;
    static const int OZS_RS_ROWS = 7;
    // The tag the target's box answer is asked with (the base does not keep such an answer).
    static const string OZS_RS_TAG = "rs-target";

    protected ref OZ_VppFlexRows m_OzsRsRows;

    // The box the page drew last and the target picked (a box's id; "" none).
    protected string m_OzsRsBox;
    protected string m_OzsRsTarget;
    // Free cells of the targets asked so far: the id, and the cells (-1: the server does
    // not know the sizes of all it holds).
    protected ref array<string> m_OzsRsFreeId;
    protected ref array<int> m_OzsRsFreeVal;
    // What the last count found: the classes (items, cells of their roots, roots, roots
    // that go), and in all how many roots there are and how many go.
    protected bool m_OzsRsDirty;
    protected bool m_OzsRsLoaded;
    protected ref array<string> m_OzsRsCls;
    protected ref array<int> m_OzsRsItems;
    protected ref array<int> m_OzsRsCells;
    protected ref array<int> m_OzsRsRoots;
    protected ref array<int> m_OzsRsGoing;
    protected int m_OzsRsRootsAll;
    protected int m_OzsRsRootsGo;
    protected int m_OzsRsFree;
    // Frames left to flow the title's words once they are on screen.
    protected int m_OzsRsFitTries;

    override void OzsCreated()
    {
        super.OzsCreated();
        m_OzsRsBox = "";
        m_OzsRsTarget = "";
        m_OzsRsFreeId = new array<string>();
        m_OzsRsFreeVal = new array<int>();
        m_OzsRsDirty = true;
        m_OzsRsLoaded = false;
        m_OzsRsCls = new array<string>();
        m_OzsRsItems = new array<int>();
        m_OzsRsCells = new array<int>();
        m_OzsRsRoots = new array<int>();
        m_OzsRsGoing = new array<int>();
        m_OzsRsRootsAll = 0;
        m_OzsRsRootsGo = 0;
        m_OzsRsFree = -2;
        m_OzsRsFitTries = 0;
        if (!m_OzsRescuePane)
            return;
        Widget host = m_OzsRescuePane.FindAnyWidget("OzsRCls");
        if (host)
            m_OzsRsRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_rescue_cls_row.layout", "OZS_RClsRow", OZS_RS_ROW_W, OZS_RS_ROW_H);
    }

    override void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_RESCUE)
            return;
        if (m_OzsRsBox != m_OzsBoxId)
        {
            m_OzsRsBox = m_OzsBoxId;
            m_OzsRsTarget = "";
            OzsRsForgetFree();
        }
        m_OzsRsDirty = true;
        OzsAskList(false);
        OzsAskBox();
        OzsRsPickTarget();
        OzsRsAskTarget();
        OzsRsRefresh();
        m_OzsRsFitTries = 20;
    }

    override void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown != OZS_PAGE_RESCUE)
            return;
        if (OzsRsPickTarget())
        {
            OzsRsAskTarget();
            m_OzsRsDirty = true;
        }
        OzsRsRefresh();
    }

    override void OzsResized()
    {
        super.OzsResized();
        if (m_OzsRsRows)
            m_OzsRsRows.Fit();
        m_OzsRsFitTries = 20;
    }

    override void OzsTicked()
    {
        super.OzsTicked();
        if (m_Shown != OZS_PAGE_RESCUE || m_OzsRsFitTries <= 0)
            return;
        m_OzsRsFitTries = m_OzsRsFitTries - 1;
        OzsRsFlow();
    }

    override void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        if (m_Shown != OZS_PAGE_RESCUE)
            return;
        if (op == OZS_VppOp.BOX)
            OzsRsTakeBox(ok, json);
        else if (op == OZS_VppOp.RESTORE || op == OZS_VppOp.PLACENEW)
            OzsRsTakePour(op, ok, json, error);
        else if (op == OZS_VppOp.UNSTICK || op == OZS_VppOp.ARCHIVE)
            OzsRsTakeMark(op, ok, json, error);
    }

    // ================================================== events of the window

    override bool OzsClick(Widget w)
    {
        if (m_Shown != OZS_PAGE_RESCUE)
            return super.OzsClick(w);

        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRBack")))
        {
            ShowPane(OZS_PAGE_BOXES);
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRTabHistory")))
        {
            ShowPane(OZS_PAGE_HISTORY);
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRTabContents")))
            return true;
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRTeleport")))
        {
            OzsRsTeleport();
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRTarget")))
        {
            OzsRsCycle();
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRPour")))
        {
            OzsRsAskPour();
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRPlaceNew")))
        {
            OzsRsAskPlaceNew();
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRUnstick")))
        {
            OzsRsAskUnstick();
            return true;
        }
        if (OzsRsWithin(w, OzsW(m_OzsRescuePane, "BtnOzsRArchive")))
        {
            OzsRsAskArchive();
            return true;
        }
        return super.OzsClick(w);
    }

    override void OzsConfirm(string action)
    {
        if (action.IndexOf("ozs:rs:") != 0)
        {
            super.OzsConfirm(action);
            return;
        }
        string tail = action.Substring(7, action.Length() - 7);
        if (tail.IndexOf("pour:") == 0)
        {
            string to = tail.Substring(5, tail.Length() - 5);
            OzsRsSendPour(to);
        }
        else if (tail == "placenew")
        {
            OzsRsSendPlaceNew();
        }
        else if (tail == "unstick")
        {
            OzsRsSendMark(OZS_VppOp.UNSTICK);
        }
        else if (tail == "archive")
        {
            OzsRsSendMark(OZS_VppOp.ARCHIVE);
        }
    }

    protected bool OzsRsWithin(Widget w, Widget target)
    {
        if (!target)
            return false;
        Widget at = w;
        while (at)
        {
            if (at == target)
                return true;
            at = at.GetParent();
        }
        return false;
    }

    // ================================================== the box and the target

    // The box of the page: its full answer once it came, else its row of the list.
    protected OZS_VBox OzsRsFullBox()
    {
        if (m_OzsBox && m_OzsBox.box && m_OzsBox.box.id == m_OzsBoxId)
            return m_OzsBox.box;
        return OzsFindBox(m_OzsBoxId);
    }

    // The closed boxes the server has now, but not this one: where a cargo may be poured.
    protected void OzsRsTargets(array<string> ids)
    {
        for (int i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            if (b.kind != "box" || b.status != "closed" || b.id == m_OzsBoxId)
                continue;
            if (OzsInWorldNow(b.id) || b.world == "yes")
                ids.Insert(b.id);
        }
    }

    // Keeps the target among the boxes there are (the first when it is gone); true when it changed.
    protected bool OzsRsPickTarget()
    {
        array<string> ids = new array<string>();
        OzsRsTargets(ids);
        string was = m_OzsRsTarget;
        if (ids.Count() == 0)
            m_OzsRsTarget = "";
        else if (ids.Find(m_OzsRsTarget) == -1)
            m_OzsRsTarget = ids[0];
        return was != m_OzsRsTarget;
    }

    protected void OzsRsCycle()
    {
        array<string> ids = new array<string>();
        OzsRsTargets(ids);
        if (ids.Count() == 0)
            return;
        int at = ids.Find(m_OzsRsTarget) + 1;
        if (at >= ids.Count())
            at = 0;
        m_OzsRsTarget = ids[at];
        OzsRsAskTarget();
        m_OzsRsDirty = true;
        OzsRsRefresh();
    }

    // The target's own box answer carries its cells: asked once, with a tag.
    protected void OzsRsAskTarget()
    {
        if (m_OzsRsTarget == "" || m_OzsRsFreeId.Find(m_OzsRsTarget) != -1)
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", m_OzsRsTarget);
        j.PutStr("tag", OZS_RS_TAG);
        OzsAsk(OZS_VppOp.BOX, j.Text());
    }

    protected void OzsRsForgetFree()
    {
        m_OzsRsFreeId.Clear();
        m_OzsRsFreeVal.Clear();
    }

    // Free cells of a target: -2 not known yet, -1 the server cannot say, else the cells.
    protected int OzsRsFreeOf(string id)
    {
        int at = m_OzsRsFreeId.Find(id);
        if (at == -1)
            return -2;
        return m_OzsRsFreeVal[at];
    }

    protected void OzsRsTakeBox(bool ok, string json)
    {
        if (!ok)
            return;
        // A box answer asked with the tag is the target's; the base did not keep it.
        if (json.IndexOf(OZS_RS_TAG) != -1)
        {
            OZS_VBoxAnswer t = new OZS_VBoxAnswer();
            string err;
            if (!JsonFileLoader<OZS_VBoxAnswer>.LoadData(json, t, err))
                return;
            if (t.tag != OZS_RS_TAG || !t.box || t.box.id == "")
                return;
            int free = t.box.cellsMax - t.box.cellsUsed;
            if (t.box.cellsMax <= 0 || t.box.cellsUnknown > 0 || free < 0)
                free = -1;
            int at = m_OzsRsFreeId.Find(t.box.id);
            if (at == -1)
            {
                m_OzsRsFreeId.Insert(t.box.id);
                m_OzsRsFreeVal.Insert(free);
            }
            else
            {
                m_OzsRsFreeVal.Set(at, free);
            }
            if (t.box.id == m_OzsRsTarget)
            {
                m_OzsRsDirty = true;
                OzsRsRefresh();
            }
            return;
        }
        m_OzsRsDirty = true;
        OzsRsRefresh();
    }

    // ================================================== the count of what goes

    // The classes of the box, the cells of their roots, and how many roots the target takes
    // in the order they lie until its free cells run out.
    protected void OzsRsCompute()
    {
        m_OzsRsDirty = false;
        m_OzsRsCls.Clear();
        m_OzsRsItems.Clear();
        m_OzsRsCells.Clear();
        m_OzsRsRoots.Clear();
        m_OzsRsGoing.Clear();
        m_OzsRsRootsAll = 0;
        m_OzsRsRootsGo = 0;
        bool loaded = false;
        if (m_OzsBox && m_OzsBox.box)
            loaded = m_OzsBox.box.id == m_OzsBoxId;
        m_OzsRsLoaded = loaded;
        m_OzsRsFree = -2;
        if (!m_OzsRsLoaded)
            return;
        m_OzsRsFree = -2;
        if (m_OzsRsTarget != "")
            m_OzsRsFree = OzsRsFreeOf(m_OzsRsTarget);
        int free = m_OzsRsFree;
        bool room = free >= 0;
        for (int i = 0; i < m_OzsBox.items.Count(); i++)
        {
            OZS_VItem it = m_OzsBox.items[i];
            int k = m_OzsRsCls.Find(it.t);
            if (k == -1)
            {
                m_OzsRsCls.Insert(it.t);
                m_OzsRsItems.Insert(0);
                m_OzsRsCells.Insert(0);
                m_OzsRsRoots.Insert(0);
                m_OzsRsGoing.Insert(0);
                k = m_OzsRsCls.Count() - 1;
            }
            m_OzsRsItems.Set(k, m_OzsRsItems[k] + 1);
            if (it.p != -1)
                continue;
            int cost = 0;
            if (it.loc != 2)
            {
                int cw;
                int ch;
                OZS_VppText.CellsOf(it.t, it.flip, cw, ch);
                cost = cw * ch;
            }
            m_OzsRsRootsAll++;
            m_OzsRsRoots.Set(k, m_OzsRsRoots[k] + 1);
            m_OzsRsCells.Set(k, m_OzsRsCells[k] + cost);
            if (!room)
                continue;
            if (cost <= free)
            {
                free = free - cost;
                m_OzsRsRootsGo++;
                m_OzsRsGoing.Set(k, m_OzsRsGoing[k] + 1);
            }
            else
            {
                room = false;
            }
        }
    }

    // ================================================== drawing

    protected void OzsRsRefresh()
    {
        if (!m_OzsRescuePane)
            return;
        if (m_OzsRsDirty)
            OzsRsCompute();
        OzsRsHead();
        OzsRsFacts();
        OzsRsNotice();
        OzsRsTargetCaption();
        OzsRsFit();
        OzsRsButtons();
        OzsRsTable();
    }

    protected void OzsRsRaw(string name, string text)
    {
        TextWidget t = TextWidget.Cast(OzsW(m_OzsRescuePane, name));
        if (t)
            t.SetText(text);
    }

    protected void OzsRsHead()
    {
        Widget p = m_OzsRescuePane;
        OZS_VBox b = OzsRsFullBox();
        string title = OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(m_OzsBoxId));
        string chip = OZS_VppText.Tag(m_OzsBoxId);
        string state = "";
        string sub = "";
        int tint = OZS_VppText.Muted();
        if (b)
        {
            title = OZS_VppText.Title(b);
            string size = OZS_VppText.SizeName(b.cls);
            string tag = OZS_VppText.Tag(b.id);
            chip = size + " · " + tag;
            tint = OzsRsStateColor(b);
            state = OzsRsStateText(b);
            sub = OzsRsSubText(b);
        }
        OzsRsRaw("OzsRHead", title);
        OzsRsRaw("OzsRChipText", chip);
        OzsRsRaw("OzsRState", state);
        OzsRsRaw("OzsRSub", sub);
        Widget dot = OzsW(p, "OzsRStateDot");
        if (dot)
            dot.SetColor(tint);
        TextWidget st = TextWidget.Cast(OzsW(p, "OzsRState"));
        if (st)
            st.SetColor(tint);
        OzsRsFlow();
    }

    protected bool OzsRsHere(OZS_VBox b)
    {
        return OzsInWorldNow(b.id) || b.world == "yes";
    }

    // «немає у світі · у базі зачинена», «прибрана»; a box that is back says so.
    protected string OzsRsStateText(OZS_VBox b)
    {
        if (b.status == "removed")
            return OZS_VppText.Tr("#STR_OZS_VPP_ST_REMOVED");
        string word = OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
        if (b.status == "open")
            word = OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN");
        if (OzsRsHere(b))
            return OZS_VppText.Tr("#STR_OZS_VPP_ST_IN_WORLD") + " · " + word;
        string basis = OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
        if (b.world != "no")
            basis = OZS_VppText.Tr("#STR_OZS_VPP_ST_UNKNOWN");
        return basis + " · " + OZS_VppText.Fill("#STR_OZS_VPP_RS_IN_DB", word);
    }

    protected int OzsRsStateColor(OZS_VBox b)
    {
        if (b.status == "removed")
            return OZS_VppText.Bad();
        if (OzsRsHere(b))
            return OZS_VppText.Ok();
        if (b.world == "no")
            return OZS_VppText.Bad();
        return OZS_VppText.Muted();
    }

    // «Поставив Survivor 19.09 23:10 · востаннє у світі 29.11 21:15 · стояла на 4665.0 339.0 10403.0».
    protected string OzsRsSubText(OZS_VBox b)
    {
        string by = b.byName;
        if (by == "")
            by = b.by;
        if (by == "")
            by = "—";
        string placed = OZS_VppText.Stamp(b.at);
        string seen = OZS_VppText.Stamp(b.seen);
        string pos = OZS_VppText.Pos(b.pos);
        string text = OZS_VppText.Fill("#STR_OZS_VPP_HI_PLACED", by, placed);
        text = text + " · " + OZS_VppText.Fill("#STR_OZS_VPP_RS_LAST", seen);
        text = text + " · " + OZS_VppText.Fill("#STR_OZS_VPP_RS_STOOD", pos);
        return text;
    }

    // The title, the chip, the sign and the state follow each other, each as wide as its words.
    protected void OzsRsFlow()
    {
        Widget p = m_OzsRescuePane;
        TextWidget head = TextWidget.Cast(OzsW(p, "OzsRHead"));
        Widget chip = OzsW(p, "OzsRChip");
        Widget chipBg = OzsW(p, "OzsRChipBg");
        TextWidget chipText = TextWidget.Cast(OzsW(p, "OzsRChipText"));
        Widget dot = OzsW(p, "OzsRStateDot");
        TextWidget state = TextWidget.Cast(OzsW(p, "OzsRState"));
        if (!head || !chip || !chipText || !dot || !state)
            return;
        int tw = OZ_VppFlex.TextWidth(head);
        if (tw <= 0)
            return;
        float s = OZ_VppFlex.Scale();
        float x;
        float y;
        float w;
        float h;
        head.GetPos(x, y);
        head.GetSize(w, h);
        head.SetSize(tw + 2, h);
        float cx = x + tw + 2 + 14 * s;
        float chx;
        float chy;
        chip.GetPos(chx, chy);
        chip.SetPos(cx, chy);
        float pad = 8 * s;
        float chw = OZ_VppFlex.Hug(chip, chipBg, chipText, pad);
        float dx;
        float dy;
        float dw;
        float dh;
        dot.GetPos(dx, dy);
        dot.GetSize(dw, dh);
        float dotX = cx + chw + 12 * s;
        dot.SetPos(dotX, dy);
        float sx;
        float sy;
        float sw;
        float sh;
        state.GetPos(sx, sy);
        state.GetSize(sw, sh);
        int stw = OZ_VppFlex.TextWidth(state);
        state.SetPos(dotX + dw + 5 * s, sy);
        state.SetSize(stw + 2, sh);
    }

    // «версія 1398 · 960 предметів · 960 коренів · 18 класів · комірки 990 з 1000».
    protected void OzsRsFacts()
    {
        OZS_VBox b = OzsRsFullBox();
        if (!b)
        {
            OzsRsRaw("OzsRFacts", "");
            return;
        }
        int itemsN = b.items;
        int rootsN = b.roots;
        if (m_OzsRsLoaded)
        {
            itemsN = m_OzsBox.items.Count();
            rootsN = m_OzsRsRootsAll;
        }
        string ver = b.ver.ToString();
        string things = OZS_VppText.Count(itemsN, "STR_OZS_VPP_N_ITEMS");
        string roots = OZS_VppText.Count(rootsN, "STR_OZS_VPP_N_ROOTS");
        string text = OZS_VppText.Fill("#STR_OZS_VPP_RS_FACTS", ver, things, roots);
        if (m_OzsRsLoaded)
            text = text + " · " + OZS_VppText.Count(m_OzsRsCls.Count(), "STR_OZS_VPP_N_CLASSES");
        if (b.cellsMax > 0)
        {
            string used = b.cellsUsed.ToString();
            string cap = b.cellsMax.ToString();
            text = text + " · " + OZS_VppText.Fill("#STR_OZS_VPP_RS_CELLS", used, cap);
        }
        OzsRsRaw("OzsRFacts", text);
    }

    protected void OzsRsNotice()
    {
        OZS_VBox b = OzsRsFullBox();
        string text = "";
        if (b)
        {
            if (b.status == "removed")
                text = OZS_VppText.Fill("#STR_OZS_VPP_RS_NOTICE_REMOVED", OZS_VppText.Stamp(b.removed));
            else if (OzsRsHere(b))
                text = OZS_VppText.Tr("#STR_OZS_VPP_RS_NOTICE_BACK");
            else
                text = OZS_VppText.Fill("#STR_OZS_VPP_RS_NOTICE_ABSENT", OZS_VppText.Stamp(b.boot));
        }
        RichTextWidget r = RichTextWidget.Cast(OzsW(m_OzsRescuePane, "OzsRNotice"));
        if (r)
            r.SetText(text);
        else
            OzsRsRaw("OzsRNotice", text);
    }

    // «Склад біля ангару · #4013 · вільно 688»; an unnamed box «Скриня #4122 · мала · вільно 230».
    protected void OzsRsTargetCaption()
    {
        string text = OZS_VppText.Tr("#STR_OZS_VPP_RS_NO_TARGET");
        OZS_VBox t = OzsFindBox(m_OzsRsTarget);
        if (t)
        {
            string tag = OZS_VppText.Tag(t.id);
            if (t.name != "")
                text = t.name + " · " + tag;
            else
                text = OZS_VppText.Title(t) + " · " + OZS_VppText.SizeName(t.cls);
            int free = OzsRsFreeOf(t.id);
            if (free >= 0)
                text = text + " · " + OZS_VppText.Fill("#STR_OZS_VPP_RS_FREE", free.ToString());
        }
        OzsRsRaw("BtnOzsRTargetText", text);
    }

    // The fit's sentence, and the pour button's words.
    protected void OzsRsFit()
    {
        string text = "";
        string pour = "#STR_OZS_VPP_RS_POUR_PLAIN";
        if (m_OzsRsTarget == "")
        {
            text = OZS_VppText.Tr("#STR_OZS_VPP_RS_FIT_NO");
        }
        else if (!m_OzsRsLoaded || m_OzsRsFree == -2)
        {
            text = OZS_VppText.Tr("#STR_OZS_VPP_RS_FIT_WAIT");
        }
        else if (m_OzsRsFree == -1)
        {
            text = OZS_VppText.Tr("#STR_OZS_VPP_RS_FIT_UNKNOWN");
        }
        else if (m_OzsRsRootsGo == 0)
        {
            text = OZS_VppText.Tr("#STR_OZS_VPP_RS_FIT_NONE");
        }
        else
        {
            string go = OZS_VppText.Count(m_OzsRsRootsGo, "STR_OZS_VPP_N_ROOTS");
            pour = OZS_VppText.Fill("#STR_OZS_VPP_RS_POUR", go);
            int left = m_OzsRsRootsAll - m_OzsRsRootsGo;
            string total = m_OzsRsRootsAll.ToString();
            string rest = left.ToString();
            if (left == 0)
                text = OZS_VppText.Fill("#STR_OZS_VPP_RS_FIT_ALL", go);
            else
                text = OZS_VppText.Fill("#STR_OZS_VPP_RS_FIT", go, total, rest);
        }
        OzsSetRich(m_OzsRescuePane, "OzsRFit", text);
        OzsSet(m_OzsRescuePane, "BtnOzsRPourText", pour);
    }

    // What shows and what is muted: the pour needs a target that takes something; the
    // «Перестати вважати відкритою» works only while the record says open; a removed box
    // has no «Архівувати».
    protected void OzsRsButtons()
    {
        OZS_VBox b = OzsRsFullBox();
        bool open = false;
        bool removed = false;
        if (b)
        {
            open = b.status == "open";
            removed = b.status == "removed";
        }
        bool canPour = m_OzsRsTarget != "";
        if (canPour && m_OzsRsFree >= 0 && m_OzsRsRootsGo == 0)
            canPour = false;
        OzsShowW(m_OzsRescuePane, "BtnOzsRPour", canPour);
        Widget unstick = OzsW(m_OzsRescuePane, "BtnOzsRUnstick");
        if (unstick)
        {
            if (open)
                unstick.SetAlpha(1);
            else
                unstick.SetAlpha(0.4);
        }
        OzsShowW(m_OzsRescuePane, "BtnOzsRArchive", !removed);
    }

    // The table: the classes with most cells first, what goes into the target by class.
    protected void OzsRsTable()
    {
        if (!m_OzsRsRows)
            return;
        m_OzsRsRows.Clear();
        string head = "#STR_OZS_VPP_RS_GOES_NONE";
        if (m_OzsRsTarget != "")
            head = OZS_VppText.Fill("#STR_OZS_VPP_RS_GOES", OZS_VppText.Tag(m_OzsRsTarget));
        OzsSet(m_OzsRescuePane, "OzsRGoesHead", head);

        int n = m_OzsRsCls.Count();
        array<int> order = new array<int>();
        int hiddenCls = 0;
        int hiddenItems = 0;
        int i;
        int j;
        for (i = 0; i < n; i++)
        {
            int at = order.Count();
            for (j = 0; j < order.Count(); j++)
            {
                int o = order[j];
                int cellsI = m_OzsRsCells[i];
                int cellsO = m_OzsRsCells[o];
                int itemsI = m_OzsRsItems[i];
                int itemsO = m_OzsRsItems[o];
                bool before = cellsI > cellsO;
                if (cellsI == cellsO && itemsI > itemsO)
                    before = true;
                if (before)
                {
                    at = j;
                    break;
                }
            }
            order.InsertAt(i, at);
        }
        bool known = m_OzsRsTarget != "" && m_OzsRsFree >= 0;
        for (i = 0; i < n; i++)
        {
            int k = order[i];
            if (i >= OZS_RS_ROWS)
            {
                hiddenCls++;
                hiddenItems = hiddenItems + m_OzsRsItems[k];
                continue;
            }
            Widget row = m_OzsRsRows.Add(m_OzsRsCls[k]);
            if (!row)
                continue;
            OzsRsClassRow(row, k, known);
        }
        m_OzsRsRows.Fit();

        string more = OZS_VppText.Tr("#STR_OZS_VPP_RS_READ_NOTE");
        if (hiddenCls > 0)
        {
            string cls = OZS_VppText.Count(hiddenCls, "STR_OZS_VPP_N_CLASSES");
            string things = OZS_VppText.Count(hiddenItems, "STR_OZS_VPP_N_ITEMS");
            more = OZS_VppText.Fill("#STR_OZS_VPP_RS_MORE", cls, things);
        }
        OzsSet(m_OzsRescuePane, "OzsRClsMore", more);
    }

    protected void OzsRsClassRow(Widget row, int k, bool known)
    {
        string items = m_OzsRsItems[k].ToString();
        string cells = m_OzsRsCells[k].ToString();
        TextWidget name = TextWidget.Cast(OzsW(row, "RClsName"));
        if (name)
            name.SetText(m_OzsRsCls[k]);
        OzsSet(row, "RClsItems", items);
        OzsSet(row, "RClsCells", cells);
        string goes = "—";
        int color = OZS_VppText.Muted();
        int all = m_OzsRsRoots[k];
        int go = m_OzsRsGoing[k];
        if (known && all == 0)
        {
            goes = "#STR_OZS_VPP_RS_NESTED";
        }
        else if (known && go == all)
        {
            goes = "#STR_OZS_VPP_RS_ALL";
            color = OZS_VppText.Ok();
        }
        else if (known && go == 0)
        {
            goes = "#STR_OZS_VPP_RS_WAIT";
        }
        else if (known)
        {
            string a = go.ToString();
            string b = all.ToString();
            goes = OZS_VppText.Fill("#STR_OZS_VPP_RS_OF", a, b);
            color = OZS_VppText.Alert();
        }
        OzsSetColor(row, "RClsGoes", goes, color);
    }

    // ================================================== the buttons

    protected void OzsRsTeleport()
    {
        OZS_VBox b = OzsRsFullBox();
        string pos = "";
        if (b)
            pos = b.pos;
        OzsTeleport("", pos);
    }

    protected string OzsRsTitle(string id)
    {
        OZS_VBox b = OzsFindBox(id);
        if (!b)
            return OZS_VppText.Fill("#STR_OZS_VPP_BOX_TAG", OZS_VppText.Tag(id));
        return OZS_VppText.Title(b);
    }

    protected void OzsRsAskPour()
    {
        if (m_OzsRsTarget == "")
            return;
        string title = OzsRsTitle(m_OzsBoxId);
        string to = OzsRsTitle(m_OzsRsTarget);
        string text = OZS_VppText.Fill("#STR_OZS_VPP_RS_C_POUR_ANY", title, to);
        if (m_OzsRsFree >= 0 && m_OzsRsRootsGo > 0)
        {
            string go = OZS_VppText.Count(m_OzsRsRootsGo, "STR_OZS_VPP_N_ROOTS");
            text = OZS_VppText.Fill("#STR_OZS_VPP_RS_C_POUR", go, title, to);
        }
        string yes = OZS_VppText.Tr("#STR_OZS_VPP_RS_C_POUR_YES");
        ConfirmApply(text, yes, "ozs:rs:pour:" + m_OzsRsTarget);
    }

    protected void OzsRsAskPlaceNew()
    {
        OZS_VBox b = OzsRsFullBox();
        if (!b)
            return;
        string size = OZS_VppText.SizeName(b.cls);
        string title = OzsRsTitle(m_OzsBoxId);
        string text = OZS_VppText.Fill("#STR_OZS_VPP_RS_C_NEW", size, title);
        string yes = OZS_VppText.Tr("#STR_OZS_VPP_RS_C_NEW_YES");
        ConfirmApply(text, yes, "ozs:rs:placenew");
    }

    protected void OzsRsAskUnstick()
    {
        OZS_VBox b = OzsRsFullBox();
        if (!b || b.status != "open")
            return;
        string text = OZS_VppText.Fill("#STR_OZS_VPP_RS_C_UNSTICK", OzsRsTitle(m_OzsBoxId));
        string yes = OZS_VppText.Tr("#STR_OZS_VPP_RS_C_UNSTICK_YES");
        ConfirmApply(text, yes, "ozs:rs:unstick");
    }

    protected void OzsRsAskArchive()
    {
        OZS_VBox b = OzsRsFullBox();
        if (!b || b.status == "removed")
            return;
        string text = OZS_VppText.Fill("#STR_OZS_VPP_RS_C_ARCHIVE", OzsRsTitle(m_OzsBoxId));
        string yes = OZS_VppText.Tr("#STR_OZS_VPP_RS_C_ARCHIVE_YES");
        Confirm(text, yes, "ozs:rs:archive");
    }

    protected void OzsRsSendPour(string to)
    {
        if (m_OzsBoxId == "" || to == "")
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", m_OzsBoxId);
        j.PutStr("to", to);
        OzsAsk(OZS_VppOp.RESTORE, j.Text());
    }

    protected void OzsRsSendPlaceNew()
    {
        OZS_VBox b = OzsRsFullBox();
        if (!b || m_OzsBoxId == "")
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("from", m_OzsBoxId);
        j.PutStr("cls", b.cls);
        OzsAsk(OZS_VppOp.PLACENEW, j.Text());
    }

    protected void OzsRsSendMark(string op)
    {
        if (m_OzsBoxId == "")
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", m_OzsBoxId);
        OzsAsk(op, j.Text());
    }

    // ================================================== what the writes answer

    protected void OzsRsAfterWrite()
    {
        OzsRsForgetFree();
        m_OzsRsDirty = true;
        OzsAskList(true);
        OzsAskBox();
        OzsRsAskTarget();
    }

    protected void OzsRsRefused(string json, string error)
    {
        OzsSayRefused(json, error);
        OZS_VRefusalWords r = new OZS_VRefusalWords();
        string err;
        if (JsonFileLoader<OZS_VRefusalWords>.LoadData(json, r, err) && r.code == "stale")
            OzsRsAfterWrite();
    }

    protected void OzsRsTakePour(string op, bool ok, string json, string error)
    {
        if (!ok)
        {
            OzsRsRefused(json, error);
            return;
        }
        OZS_VWrite done = new OZS_VWrite();
        string err;
        JsonFileLoader<OZS_VWrite>.LoadData(json, done, err);
        string poured = OZS_VppText.Count(done.roots, "STR_OZS_VPP_N_ROOTS");
        string left = OZS_VppText.Count(done.left, "STR_OZS_VPP_N_ROOTS");
        string key = "#STR_OZS_VPP_RS_POURED";
        if (op == OZS_VppOp.PLACENEW)
            key = "#STR_OZS_VPP_RS_PLACED";
        Hint(OZS_VppText.Fill(key, poured, left));
        OzsRsAfterWrite();
    }

    protected void OzsRsTakeMark(string op, bool ok, string json, string error)
    {
        if (!ok)
        {
            OzsRsRefused(json, error);
            return;
        }
        string key = "#STR_OZS_VPP_RS_UNSTUCK";
        if (op == OZS_VppOp.ARCHIVE)
            key = "#STR_OZS_VPP_RS_ARCHIVED";
        Hint(OZS_VppText.Tr(key));
        OzsRsAfterWrite();
    }
}

#endif
#endif
#endif
