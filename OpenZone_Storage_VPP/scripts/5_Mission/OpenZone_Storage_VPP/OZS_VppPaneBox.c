// Сховище › Скриня › Вміст (design 2026-12-01 §8.3; board StorageBox.dc.html; layout
// ozs_vpp_box.layout, report ui/css2layout/ozs_vpp_box.txt): one box -- the box on view,
// `m_OzsBoxId` -- as its record holds it.
//
// The grid as the game lays the cargo out (a block per root over the cells it covers,
// sized by the class's own itemSize, turned when the record says so), the contents as a
// tree with the site's actions on each node (edit any node, put a root on the shelf or
// move it to another box), an item given into the box, the box emptied, the admins'
// label, and the live commands. Every change sends the version the page drew: a box that
// moved on meanwhile is refused by the bridge and asked again.
//
// A layer of OZ_VppAdminMenu after OZS_VppPane.c (the file names sort so).

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    static const float OZS_BO_ROW_W = 714;
    static const float OZS_BO_ROW_H = 34;
    static const float OZS_BO_EDIT_H = 143;
    static const float OZS_BO_BLOCK = 110;
    // A cell and the gap after it, in layout units (the board: 26 + 2).
    static const float OZS_BO_STEP = 28;
    static const float OZS_BO_INDENT = 22;

    protected ref OZ_VppFlexRows m_OzsBoRows;
    protected ref OZ_VppFlexRows m_OzsBoEditRows;
    protected ref array<Widget> m_OzsBoBlocks;
    // The tree: which nodes are open ("r:n"), the node being edited ("" none), the filter.
    protected ref array<string> m_OzsBoOpen;
    protected string m_OzsBoEditing;
    protected string m_OzsBoFilter;
    protected bool m_OzsBoAllOpen;
    // The rows in their order, each node's key and depth (for the indent after a fit).
    protected ref array<string> m_OzsBoKeys;
    protected ref array<int> m_OzsBoDepth;
    // Each row's health as a share of its class's most, for the bar.
    protected ref array<float> m_OzsBoShare;
    // The reset tick of the edit row.
    protected bool m_OzsBoReset;
    // The box a root is moved to: the next one each time «Перенести» is pressed.
    protected int m_OzsBoMoveAt;
    // The two last answers of the live commands, and the idle minutes the server runs.
    protected ref array<string> m_OzsBoLines;
    protected int m_OzsBoIdle;
    protected int m_OzsBoFitTries;

    override void OzsCreated()
    {
        super.OzsCreated();
        m_OzsBoBlocks = new array<Widget>();
        m_OzsBoOpen = new array<string>();
        m_OzsBoKeys = new array<string>();
        m_OzsBoDepth = new array<int>();
        m_OzsBoShare = new array<float>();
        m_OzsBoLines = new array<string>();
        m_OzsBoEditing = "";
        m_OzsBoFilter = "";
        m_OzsBoAllOpen = false;
        m_OzsBoReset = false;
        m_OzsBoMoveAt = 0;
        m_OzsBoIdle = 300;
        m_OzsBoFitTries = 0;
        if (!m_OzsBoxPane)
            return;
        Widget host = m_OzsBoxPane.FindAnyWidget("OzsTreeRows");
        if (host)
        {
            m_OzsBoRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_tree_row.layout", "OZS_TreeRow", OZS_BO_ROW_W, OZS_BO_ROW_H);
            m_OzsBoEditRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_tree_edit.layout", "OZS_TreeEdit", OZS_BO_ROW_W, OZS_BO_EDIT_H);
        }
    }

    override void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_BOX)
            return;
        if (!m_OzsBox.box || m_OzsBox.box.id != m_OzsBoxId)
        {
            m_OzsBoOpen.Clear();
            m_OzsBoEditing = "";
            m_OzsBoLines.Clear();
            m_OzsBoMoveAt = 0;
        }
        OzsAskBox();
        OzsAskList(false);
        OzsAsk(OZS_VppOp.FACTS, "{}");
        OzsBoPaint();
    }

    override void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown == OZS_PAGE_BOX)
            OzsBoHead();
    }

    override void OzsResized()
    {
        super.OzsResized();
        if (m_Shown != OZS_PAGE_BOX)
            return;
        OzsBoFitTree();
        OzsBoGrid();
    }

    override void OzsTicked()
    {
        super.OzsTicked();
        if (m_Shown != OZS_PAGE_BOX || m_OzsBoFitTries <= 0)
            return;
        m_OzsBoFitTries = m_OzsBoFitTries - 1;
        float s = OZ_VppFlex.Scale();
        Widget p = m_OzsBoxPane;
        OzsBoAfter(p, "OzsBoxHead", "OzsBoxChip", 12 * s);
        Widget chip = p.FindAnyWidget("OzsBoxChip");
        Widget chipBg = p.FindAnyWidget("OzsBoxChipBg");
        TextWidget chipText = TextWidget.Cast(p.FindAnyWidget("OzsBoxChipText"));
        if (chip && chipBg && chipText)
            OZ_VppFlex.Hug(chip, chipBg, chipText, 8 * s);
        OzsBoAfter(p, "OzsBoxChip", "OzsBoxStateDot", 12 * s);
        OzsBoAfter(p, "OzsBoxStateDot", "OzsBoxState", 6 * s);
    }

    protected void OzsBoAfter(Widget root, string first, string second, float gap)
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

    // ================================================== the whole page

    protected void OzsBoPaint()
    {
        OzsBoHead();
        OzsBoGrid();
        OzsBoTree();
        m_OzsBoFitTries = 20;
    }

    // Whether the box can be changed now: a closed record nobody is in.
    protected bool OzsBoClosed()
    {
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        if (!b)
            return false;
        if (OzsWatchers(b.id) != "")
            return false;
        return b.status == "closed";
    }

    protected void OzsBoHead()
    {
        Widget p = m_OzsBoxPane;
        if (!p)
            return;
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        if (!b)
            return;
        bool stash = b.kind == "stash";
        OzsSet(p, "OzsBoxHead", OZS_VppText.Title(b));
        string chip = OZS_VppText.SizeName(b.cls) + " · " + OZS_VppText.Tag(b.id);
        if (stash)
        {
            string owner = b.ownerName;
            if (owner == "")
                owner = b.owner;
            chip = OZS_VppText.Fill("#STR_OZS_VPP_STASH_OF", owner);
        }
        OzsSet(p, "OzsBoxChipText", chip);

        string watchers = OzsWatchers(b.id);
        string inWorld = OZS_VppText.Tr("#STR_OZS_VPP_ST_IN_WORLD");
        string closedWord = OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
        string state = inWorld + " · " + closedWord;
        int colour = OZS_VppText.Ok();
        if (watchers != "")
        {
            string openWord = OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN");
            string who = OZS_VppText.Fill("#STR_OZS_VPP_WATCHING", watchers);
            state = openWord + " · " + who;
            colour = OZS_VppText.Accent();
        }
        else if (b.status == "open")
        {
            state = OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN");
            colour = OZS_VppText.Accent();
        }
        OzsSetColor(p, "OzsBoxState", state, colour);
        OzsSet(p, "BtnOzsTabHistoryText", "#STR_OZS_VPP_TAB_HISTORY");
        ImageWidget dot = ImageWidget.Cast(p.FindAnyWidget("OzsBoxStateDot"));
        if (dot)
            dot.SetColor(colour);

        string placer = b.byName;
        if (placer == "")
            placer = b.by;
        if (placer == "")
            placer = "—";
        string where = b.pos;
        if (stash)
            where = m_OzsBox.box.lockerPos;
        string placedWhen = OZS_VppText.Stamp(b.at);
        string seenWhen = OZS_VppText.Stamp(b.seen);
        string sub = OZS_VppText.Fill("#STR_OZS_VPP_BO_SUB", placer, placedWhen, seenWhen);
        string spot = OZS_VppText.Pos(where);
        string away = OZS_VppText.Fill("#STR_OZS_VPP_FROM_YOU", OzsAway(where));
        sub = sub + " · " + spot + " · " + away;
        OzsSet(p, "OzsBoxSub", sub);

        string ver = b.ver.ToString();
        string items = OZS_VppText.Count(b.items, "STR_OZS_VPP_N_ITEMS");
        string roots = OZS_VppText.Count(b.roots, "STR_OZS_VPP_N_ROOTS");
        string facts = OZS_VppText.Fill("#STR_OZS_VPP_BO_FACTS", ver, items, roots);
        if (m_OzsBox.box && m_OzsBox.box.id == b.id && m_OzsBox.box.cellsMax > 0)
        {
            string used = m_OzsBox.box.cellsUsed.ToString();
            string most = m_OzsBox.box.cellsMax.ToString();
            facts = facts + " · " + OZS_VppText.Fill("#STR_OZS_VPP_BO_CELLS", used, most);
        }
        OzsSet(p, "OzsBoxFacts", facts);

        // The label, unless the admin is typing it.
        Widget focus = GetFocus();
        Widget nameBox = p.FindAnyWidget("OzsBoxName");
        Widget placeBox = p.FindAnyWidget("OzsBoxPlace");
        if (focus != nameBox && focus != placeBox)
        {
            OzsEditSet(p, "OzsBoxName", b.name);
            OzsEditSet(p, "OzsBoxPlace", b.place);
        }

        // The live block: a stash has no placed box to move or remove.
        bool open = watchers != "";
        OzsShowW(p, "BtnOzsBoxClose", open);
        OzsShowW(p, "BtnOzsBoxMoveHere", !open && !stash);
        OzsShowW(p, "BtnOzsBoxRemove", !open && !stash);
        OzsBoStack(p);
        string l0 = "";
        string l1 = "";
        if (m_OzsBoLines.Count() > 0)
            l0 = m_OzsBoLines[0];
        if (m_OzsBoLines.Count() > 1)
            l1 = m_OzsBoLines[1];
        if (l0 == "")
            l0 = OZS_VppText.Tr("#STR_OZS_VPP_BX_NO_ANSWER");
        OzsSetRich(p, "OzsBoxLive0", l0);
        OzsSetRich(p, "OzsBoxLive1", l1);
        int minutes = m_OzsBoIdle / 60;
        string idleMin = minutes.ToString();
        string idleSec = m_OzsBoIdle.ToString();
        OzsSetRich(p, "OzsBoxIdleNote", OZS_VppText.Fill("#STR_OZS_VPP_BO_IDLE", idleMin, idleSec));

        // A box that cannot be changed now says why where the changes are.
        bool closed = OzsBoClosed();
        OzsBoMuted(p, "BtnOzsGive", !closed);
        OzsBoMuted(p, "BtnOzsEmpty", !closed);
        m_OzsBoFitTries = 20;
    }

    // The live buttons one under another, whatever is hidden among them (the aside column).
    protected void OzsBoStack(Widget p)
    {
        array<string> names = {"BtnOzsBoxReport", "BtnOzsBoxClose", "BtnOzsBoxMoveHere", "BtnOzsBoxRemove"};
        float s = OZ_VppFlex.Scale();
        float y = -1;
        float w;
        float h;
        for (int i = 0; i < names.Count(); i++)
        {
            Widget b = OzsW(p, names[i]);
            if (!b)
                continue;
            float bx;
            float by;
            b.GetPos(bx, by);
            if (y < 0)
                y = by;
            if (!b.IsVisible())
                continue;
            b.SetPos(bx, y);
            b.GetSize(w, h);
            y = y + h + 8 * s;
        }
    }

    protected void OzsBoMuted(Widget p, string button, bool muted)
    {
        Widget b = OzsW(p, button);
        if (!b)
            return;
        float alpha = 1.0;
        if (muted)
            alpha = 0.4;
        b.SetAlpha(alpha);
    }

    // ================================================== the grid

    protected void OzsBoClearBlocks()
    {
        for (int i = 0; i < m_OzsBoBlocks.Count(); i++)
        {
            if (m_OzsBoBlocks[i])
            {
                m_Flex.Forget(m_OzsBoBlocks[i]);
                m_OzsBoBlocks[i].Unlink();
            }
        }
        m_OzsBoBlocks.Clear();
    }

    // Whether a node's class matches the filter.
    protected bool OzsBoHit(string cls)
    {
        if (m_OzsBoFilter == "")
            return false;
        string low = cls;
        low.ToLower();
        return low.IndexOf(m_OzsBoFilter) != -1;
    }

    protected void OzsBoGrid()
    {
        Widget p = m_OzsBoxPane;
        if (!p)
            return;
        OzsBoClearBlocks();
        Widget grid = p.FindAnyWidget("OzsGrid");
        Widget body = p.FindAnyWidget("OzsGridScrollBody");
        CanvasWidget lines = CanvasWidget.Cast(p.FindAnyWidget("OzsGridLines"));
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        string cls = "OZ_StorageBox_Large";
        if (b)
            cls = b.cls;
        int rows = OZS_VppText.RowsOf(cls);
        float s = OZ_VppFlex.Scale();
        float step = OZS_BO_STEP * s;
        float gw = 10 * step - 2 * s;
        float gh = rows * step - 2 * s;
        if (body)
        {
            float bw;
            float bh;
            body.GetSize(bw, bh);
            body.SetSize(bw, gh);
        }
        if (grid)
            grid.SetSize(gw, gh);
        if (lines)
        {
            lines.SetSize(gw, gh);
            lines.Clear();
            int gap = OZS_VppText.Cell();
            int k;
            for (k = 1; k < 10; k++)
            {
                float x = k * step - s;
                lines.DrawLine(x, 0, x, gh, 2 * s, gap);
            }
            for (k = 1; k < rows; k++)
            {
                float y = k * step - s;
                lines.DrawLine(0, y, gw, y, 2 * s, gap);
            }
        }
        ScrollWidget scroll = ScrollWidget.Cast(p.FindAnyWidget("OzsGridScrollScroll"));
        if (scroll)
            scroll.Update();

        string rowsWord = OZS_VppText.Fill("#STR_OZS_VPP_BO_GRID", rows.ToString());
        OzsSet(p, "OzsGridTitle", rowsWord);
        string rowsText = rows.ToString();
        OzsSet(p, "OzsGridRows", OZS_VppText.Fill("#STR_OZS_VPP_BO_GRID_ROWS", rowsText));

        // The roots: in cells, in slots, waiting for a cell.
        string slots = "";
        string waiting = "";
        int hits = 0;
        array<int> slotIds = new array<int>();
        array<string> slotCls = new array<string>();
        int i;
        for (i = 0; i < m_OzsBox.items.Count(); i++)
        {
            OZS_VItem it = m_OzsBox.items[i];
            if (OzsBoHit(it.t))
                hits++;
            if (it.p != -1)
                continue;
            if (it.loc == 2)
            {
                slotIds.Insert(it.slot);
                slotCls.Insert(it.t);
                continue;
            }
            if (it.row < 0)
            {
                if (waiting != "")
                    waiting = waiting + ", ";
                waiting = waiting + it.t;
                continue;
            }
            if (!grid)
                continue;
            int w;
            int h;
            OZS_VppText.CellsOf(it.t, it.flip, w, h);
            Widget blk = OZ_VppFlex.Create(OZS_LAYOUTS + "ozs_vpp_grid_block.layout", grid, "OZS_GridBlock");
            if (!blk)
                continue;
            m_OzsBoBlocks.Insert(blk);
            float px = it.col * step;
            float py = it.row * step;
            float sw = w * step - 2 * s;
            float sh = h * step - 2 * s;
            blk.SetPos(px, py);
            m_Flex.Resize(blk, sw, sh, OZS_BO_BLOCK * s, OZS_BO_BLOCK * s);
            string label = it.t;
            label.Replace("OZ_", "");
            if (label.Length() > 6)
                label = label.Substring(0, 6);
            bool hit = OzsBoHit(it.t);
            int ink = OZS_VppText.Muted();
            int ground = ARGB(255, 42, 42, 40);
            int edge = ARGB(255, 74, 73, 70);
            if (hit)
            {
                ink = OZS_VppText.Ink();
                ground = ARGB(255, 74, 43, 20);
                edge = OZS_VppText.Accent();
            }
            OzsSetColor(blk, "GridBlockText", label, ink);
            OZ_VppFlex.Paint(blk, "OZS_GridBlockBg", ground);
            OZ_VppFlex.Paint(blk, "OZS_GridBlockEdge", edge);
        }
        // The slots numbered 1.. in the order of the engine's slot ids.
        int n = slotIds.Count();
        int a;
        int c;
        for (a = 0; a < n; a++)
        {
            for (c = a + 1; c < n; c++)
            {
                int idC = slotIds[c];
                int idA = slotIds[a];
                if (idC < idA)
                {
                    int ti = slotIds[a];
                    slotIds[a] = slotIds[c];
                    slotIds[c] = ti;
                    string tc = slotCls[a];
                    slotCls[a] = slotCls[c];
                    slotCls[c] = tc;
                }
            }
        }
        for (a = 0; a < n; a++)
        {
            int slotId = slotIds[a];
            string slotWord = OZS_VppText.SlotText(slotId, true);
            string slotClass = slotCls[a];
            if (slots != "")
                slots = slots + "   ";
            slots = slots + slotWord + " · " + slotClass;
        }
        if (slots == "")
            slots = "—";
        OzsSet(p, "OzsGridSlots", slots);
        if (waiting == "")
            waiting = OZS_VppText.Tr("#STR_OZS_VPP_BO_NONE");
        OzsSet(p, "OzsGridUnplaced", OZS_VppText.Fill("#STR_OZS_VPP_BO_WAITING", waiting));
        string lit = "";
        if (m_OzsBoFilter != "")
            lit = OZS_VppText.Fill("#STR_OZS_VPP_BO_HITS", m_OzsBoFilter, hits.ToString());
        OzsSet(p, "OzsGridHits", lit);
    }

    // ================================================== the tree

    // A node's key, "root:node".
    protected string OzsBoKey(OZS_VItem it)
    {
        string r = it.r.ToString();
        string n = it.n.ToString();
        return r + ":" + n;
    }

    protected bool OzsBoIsOpen(string key)
    {
        if (m_OzsBoAllOpen)
            return true;
        return m_OzsBoOpen.Find(key) != -1;
    }

    protected void OzsBoTree()
    {
        if (!m_OzsBoRows || !m_OzsBoEditRows)
            return;
        m_OzsBoRows.Clear();
        m_OzsBoEditRows.Clear();
        m_OzsBoKeys.Clear();
        m_OzsBoDepth.Clear();
        m_OzsBoShare.Clear();
        int roots = 0;
        int shown = 0;
        int i;
        for (i = 0; i < m_OzsBox.items.Count(); i++)
        {
            OZS_VItem it = m_OzsBox.items[i];
            if (it.p != -1)
                continue;
            roots++;
            if (shown >= 300)
                continue;
            shown = shown + OzsBoNode(it, 0);
        }
        OzsBoFitTree();
        string more = "";
        if (m_OzsBox.items.Count() == 0)
            more = OZS_VppText.Tr("#STR_OZS_VPP_BO_EMPTY");
        else if (shown >= 300)
            more = OZS_VppText.Tr("#STR_OZS_VPP_BO_CUT");
        else
            more = OZS_VppText.Count(roots, "STR_OZS_VPP_N_ROOTS");
        OzsSet(m_OzsBoxPane, "OzsTreeMore", more);
    }

    // A node, then its children while it is open (a work list, not a recursion over an
    // object's field: dayz-modding enforce-script.md). Returns the rows it made.
    protected int OzsBoNode(OZS_VItem top, int topDepth)
    {
        array<ref OZS_VItem> todo = new array<ref OZS_VItem>();
        array<int> depths = new array<int>();
        todo.Insert(top);
        depths.Insert(topDepth);
        int made = 0;
        while (todo.Count() > 0)
        {
            OZS_VItem it = todo[0];
            int depth = depths[0];
            todo.RemoveOrdered(0);
            depths.RemoveOrdered(0);
            string key = OzsBoKey(it);
            int kids = OzsBoKids(it.r, it.n);
            Widget row = m_OzsBoRows.Add(key);
            if (!row)
                continue;
            made++;
            m_OzsBoKeys.Insert(key);
            m_OzsBoDepth.Insert(depth);
            OzsBoFillRow(row, it, kids);
            if (key == m_OzsBoEditing)
            {
                Widget edit = m_OzsBoEditRows.Add(key);
                if (edit)
                    OzsBoFillEdit(edit, it);
            }
            if (kids == 0 || !OzsBoIsOpen(key))
                continue;
            // The children go first, in their order, before what was waiting.
            int at = 0;
            for (int i = 0; i < m_OzsBox.items.Count(); i++)
            {
                OZS_VItem kid = m_OzsBox.items[i];
                if (kid.r != it.r || kid.p != it.n)
                    continue;
                todo.InsertAt(kid, at);
                depths.InsertAt(depth + 1, at);
                at++;
            }
        }
        return made;
    }

    protected int OzsBoKids(int root, int node)
    {
        int n = 0;
        for (int i = 0; i < m_OzsBox.items.Count(); i++)
        {
            OZS_VItem it = m_OzsBox.items[i];
            if (it.r == root && it.p == node)
                n++;
        }
        return n;
    }

    protected void OzsBoFillRow(Widget row, OZS_VItem it, int kids)
    {
        bool hit = OzsBoHit(it.t);
        int ink = OZS_VppText.Ink();
        if (hit)
            ink = OZS_VppText.Accent();
        OzsSetColor(row, "TreeRowCls", it.t, ink);
        OzsSet(row, "TreeRowQty", OzsBoAmount(it));
        // The bar is sized after the rows are fitted (OzsBoShape): a row read before its
        // first layout pass answers zeros.
        float share = OZS_VppText.Share(it.t, it.hp);
        m_OzsBoShare.Insert(share);
        int hpColour = OZS_VppText.Ok();
        if (share < 0.7)
            hpColour = OZS_VppText.Alert();
        if (share < 0.3)
            hpColour = OZS_VppText.Bad();
        OZ_VppFlex.Paint(row, "TreeRowHpFillBg", hpColour);
        string cell = "";
        if (it.p == -1)
        {
            if (it.loc == 2)
                cell = OZS_VppText.SlotName(it.slot);
            else if (it.row >= 0)
            {
                string r = it.row.ToString();
                string c = it.col.ToString();
                cell = r + "," + c;
            }
            else
                cell = "—";
        }
        OzsSet(row, "TreeRowCell", cell);
        OzsShowW(row, "TreeRowState", it.blob != 0);
        ImageWidget twist = ImageWidget.Cast(row.FindAnyWidget("TreeRowTwistIcon"));
        if (twist)
        {
            twist.Show(kids > 0);
            if (OzsBoIsOpen(OzsBoKey(it)))
                twist.LoadImageFile(0, "set:ozv_ui image:tri_down");
            else
                twist.LoadImageFile(0, "set:ozv_ui image:tri_right");
            twist.SetImage(0);
        }
        bool root = it.p == -1;
        OzsShowW(row, "TreeRowShelve", root);
        OzsShowW(row, "TreeRowMove", root);
        string key = OzsBoKey(it);
        int ground = OZS_VppText.Panel();
        if (key == m_OzsBoEditing)
            ground = OZS_VppText.Picked();
        else if (hit)
            ground = OZS_VppText.Hit();
        OZ_VppFlex.Paint(row, "OZS_TreeRowBg", ground);
        bool closed = OzsBoClosed();
        OzsBoMuted(row, "TreeRowEdit", !closed);
        OzsBoMuted(row, "TreeRowShelve", !closed);
        OzsBoMuted(row, "TreeRowMove", !closed);
    }

    // A node's amount as the record holds it: rounds in a magazine, else its quantity.
    protected string OzsBoAmount(OZS_VItem it)
    {
        int whole = it.ammo;
        if (whole <= 0)
        {
            float q = it.qty;
            whole = Math.Round(q);
        }
        if (whole <= 0)
            return "";
        return "×" + whole.ToString();
    }

    protected void OzsBoFillEdit(Widget edit, OZS_VItem it)
    {
        OzsSet(edit, "TreeEditCls", it.t);
        string qty = OzsBoAmount(it);
        if (qty == "")
            qty = "—";
        // Health points as the record holds them (-1: the class's own, a whole item).
        string health = OZS_VppText.Tr("#STR_OZS_VPP_BO_HP_DEFAULT");
        if (it.hp >= 0)
        {
            float h = it.hp;
            int hp = Math.Round(h);
            health = hp.ToString();
        }
        OzsSet(edit, "TreeEditNow", OZS_VppText.Fill("#STR_OZS_VPP_BO_NOW", qty, health));
        float s = OZ_VppFlex.Scale();
        OzsBoAfter(edit, "TreeEditCls", "TreeEditNow", 8 * s);
        OzsEditSet(edit, "TreeEditQty", "");
        OzsEditSet(edit, "TreeEditHp", "");
        m_OzsBoReset = false;
        OzsShowW(edit, "TreeEditResetMark", false);
    }

    // The rows as wide as the list, then each row's parts laid out.
    protected void OzsBoFitTree()
    {
        if (!m_OzsBoRows)
            return;
        m_OzsBoRows.Fit();
        if (m_OzsBoEditRows)
            m_OzsBoEditRows.Fit();
        OzsBoShape();
    }

    // A row's parts as the board's flex row lays them, 8 units apart: the indent of its depth,
    // the twist, the class as wide as its words, the amount, the health bar, the cell and the
    // saved-state mark (the template holds the sample row's places, and the fit leaves these
    // fixed parts where they are). The buttons stay at the right end.
    protected void OzsBoShape()
    {
        float s = OZ_VppFlex.Scale();
        float gap = 8 * s;
        for (int i = 0; i < m_OzsBoRows.Count(); i++)
        {
            Widget row = m_OzsBoRows.Row(i);
            if (!row)
                continue;
            int depth = 0;
            if (i < m_OzsBoDepth.Count())
                depth = m_OzsBoDepth[i];
            float x = (6 + depth * OZS_BO_INDENT) * s + gap;
            x = OzsBoPlace(row, "TreeRowTwist", x, 20 * s) + gap;
            x = OzsBoPlace(row, "TreeRowCls", x, -1) + gap;
            x = OzsBoPlace(row, "TreeRowQty", x, -1) + gap;
            x = OzsBoPlace(row, "TreeRowHp", x, 44 * s) + gap;
            x = OzsBoPlace(row, "TreeRowCell", x, 70 * s) + gap;
            OzsBoPlace(row, "TreeRowState", x + 3.5 * s, 7 * s);

            float share = 1;
            if (i < m_OzsBoShare.Count())
                share = m_OzsBoShare[i];
            Widget fill = row.FindAnyWidget("TreeRowHpFill");
            Widget fillBg = row.FindAnyWidget("TreeRowHpFillBg");
            float fw = 44 * s * share;
            float fh = 5 * s;
            if (fill)
                fill.SetSize(fw, fh);
            if (fillBg)
                fillBg.SetSize(fw, fh);
        }
    }

    // A part of a row moved to x on its own line. advance: its width in pixels, -1 = as wide
    // as its words (the text box takes that width). Returns its right end.
    protected float OzsBoPlace(Widget row, string name, float x, float advance)
    {
        Widget w = row.FindAnyWidget(name);
        if (!w)
            return x;
        float px;
        float py;
        float pw;
        float ph;
        w.GetPos(px, py);
        w.GetSize(pw, ph);
        if (advance < 0)
        {
            advance = 0;
            TextWidget t = TextWidget.Cast(w);
            if (t)
                advance = OZ_VppFlex.TextWidth(t);
            if (advance > 0)
                advance = advance + 2;
            w.SetSize(advance, ph);
        }
        w.SetPos(x, py);
        return x + advance;
    }

    // The node a click in the tree means: the row, or its edit row.
    protected OZS_VItem OzsBoNodeOf(string key)
    {
        for (int i = 0; i < m_OzsBox.items.Count(); i++)
        {
            OZS_VItem it = m_OzsBox.items[i];
            if (OzsBoKey(it) == key)
                return it;
        }
        return null;
    }

    // ================================================== clicks and edits

    override bool OzsClick(Widget w)
    {
        if (m_Shown != OZS_PAGE_BOX)
            return super.OzsClick(w);
        string name = w.GetName();
        OZS_VBox b = OzsFindBox(m_OzsBoxId);

        int i = -1;
        if (m_OzsBoRows)
            i = m_OzsBoRows.IndexOf(w);
        if (i != -1)
        {
            OzsBoRowClick(m_OzsBoRows.Key(i), name);
            return true;
        }
        int e = -1;
        if (m_OzsBoEditRows)
            e = m_OzsBoEditRows.IndexOf(w);
        if (e != -1)
        {
            OzsBoEditClick(m_OzsBoEditRows.Key(e), m_OzsBoEditRows.Row(e), name);
            return true;
        }

        if (name == "BtnOzsBack")
        {
            ShowPane(OZS_PAGE_BOXES);
            return true;
        }
        if (name == "BtnOzsTabHistory")
        {
            ShowPane(OZS_PAGE_HISTORY);
            return true;
        }
        if (!b)
            return super.OzsClick(w);
        if (name == "BtnOzsBoxMap")
        {
            string pick = b.id;
            if (b.kind == "stash")
                pick = "locker:" + b.anchor;
            OzsOpenMap(pick);
            return true;
        }
        if (name == "BtnOzsBoxTeleport")
        {
            if (b.kind == "stash")
                OzsTeleport(m_OzsBox.box.lockerId, m_OzsBox.box.lockerPos);
            else
                OzsTeleport(b.id, b.pos);
            return true;
        }
        if (name == "BtnOzsBoxLabelSave")
        {
            string newName = OzsEditText(m_OzsBoxPane, "OzsBoxName");
            string newPlace = OzsEditText(m_OzsBoxPane, "OzsBoxPlace");
            OZS_VppJson j = new OZS_VppJson();
            j.PutStr("id", b.id);
            j.PutStr("name", newName);
            j.PutStr("place", newPlace);
            OzsAsk(OZS_VppOp.LABEL, j.Text());
            return true;
        }
        if (name == "BtnOzsBoxReport" || name == "BtnOzsBoxClose" || name == "BtnOzsBoxMoveHere")
        {
            string op = OZS_VppOp.REPORT;
            if (name == "BtnOzsBoxClose")
                op = OZS_VppOp.CLOSE;
            if (name == "BtnOzsBoxMoveHere")
                op = OZS_VppOp.MOVEHERE;
            OZS_VppJson live = new OZS_VppJson();
            live.PutStr("id", b.id);
            live.PutStr("tag", "bo");
            OzsAsk(op, live.Text());
            return true;
        }
        if (name == "BtnOzsBoxRemove")
        {
            string question = OZS_VppText.Fill("#STR_OZS_VPP_BX_C_REMOVE", OZS_VppText.Title(b));
            Confirm(question, Widget.TranslateString("#STR_OZS_VPP_BX_YES_REMOVE"), "ozs:bo:remove:" + b.id);
            return true;
        }
        if (name == "BtnOzsTreeOpenAll")
        {
            m_OzsBoAllOpen = !m_OzsBoAllOpen;
            if (!m_OzsBoAllOpen)
                m_OzsBoOpen.Clear();
            OzsBoTree();
            return true;
        }
        if (name == "BtnOzsEmpty")
        {
            if (!OzsBoNeedClosed())
                return true;
            string ask = OZS_VppText.Fill("#STR_OZS_VPP_BO_C_EMPTY", OZS_VppText.Title(b));
            Confirm(ask, Widget.TranslateString("#STR_OZS_VPP_BO_YES_EMPTY"), "ozs:bo:empty:" + b.id);
            return true;
        }
        if (name == "BtnOzsGive")
        {
            OzsBoGive(b);
            return true;
        }
        return super.OzsClick(w);
    }

    // Changes need a closed box: say so, and do nothing, otherwise.
    protected bool OzsBoNeedClosed()
    {
        if (OzsBoClosed())
            return true;
        Hint("#STR_OZS_VPP_BO_CLOSED_ONLY");
        return false;
    }

    protected void OzsBoRowClick(string key, string name)
    {
        OZS_VItem it = OzsBoNodeOf(key);
        if (!it)
            return;
        if (name == "TreeRowTwist")
        {
            int at = m_OzsBoOpen.Find(key);
            if (at == -1)
                m_OzsBoOpen.Insert(key);
            else
                m_OzsBoOpen.Remove(at);
            m_OzsBoAllOpen = false;
            OzsBoTree();
            return;
        }
        if (name == "TreeRowEdit")
        {
            if (!OzsBoNeedClosed())
                return;
            if (m_OzsBoEditing == key)
                m_OzsBoEditing = "";
            else
                m_OzsBoEditing = key;
            OzsBoTree();
            return;
        }
        if (name == "TreeRowShelve")
        {
            if (!OzsBoNeedClosed())
                return;
            OZS_VppJson j = new OZS_VppJson();
            j.PutStr("id", m_OzsBoxId);
            j.PutInt("root", it.r);
            j.PutInt("version", m_OzsBox.box.ver);
            OzsAsk(OZS_VppOp.SHELVE, j.Text());
            return;
        }
        if (name == "TreeRowMove")
        {
            if (!OzsBoNeedClosed())
                return;
            OzsBoAskMove(it);
            return;
        }
        // A click on the row itself opens or closes it.
        if (OzsBoKids(it.r, it.n) > 0)
        {
            int was = m_OzsBoOpen.Find(key);
            if (was == -1)
                m_OzsBoOpen.Insert(key);
            else
                m_OzsBoOpen.Remove(was);
            m_OzsBoAllOpen = false;
            OzsBoTree();
        }
    }

    // A root moved to another closed box in the world: each press of «Перенести» offers the
    // next one, nearest first, on the strip.
    protected void OzsBoAskMove(OZS_VItem it)
    {
        array<string> targets = new array<string>();
        array<float> dists = new array<float>();
        int i;
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            OZS_VBox t = m_OzsList.boxes[i];
            if (t.id == m_OzsBoxId || t.kind != "box" || t.status != "closed")
                continue;
            if (!OzsInWorldNow(t.id) && t.world == "no")
                continue;
            targets.Insert(t.id);
            dists.Insert(OzsMetres(t.pos));
        }
        if (targets.Count() == 0)
        {
            Hint("#STR_OZS_VPP_BO_NO_TARGET");
            return;
        }
        int n = targets.Count();
        int a;
        int c;
        for (a = 0; a < n; a++)
        {
            for (c = a + 1; c < n; c++)
            {
                float farC = dists[c];
                float farA = dists[a];
                if (farC < farA)
                {
                    float tf = dists[a];
                    dists[a] = dists[c];
                    dists[c] = tf;
                    string tt = targets[a];
                    targets[a] = targets[c];
                    targets[c] = tt;
                }
            }
        }
        if (m_OzsBoMoveAt >= n)
            m_OzsBoMoveAt = 0;
        string to = targets[m_OzsBoMoveAt];
        m_OzsBoMoveAt++;
        OZS_VBox target = OzsFindBox(to);
        string toTitle = OZS_VppText.Title(target);
        string toTag = OZS_VppText.Tag(to);
        string root = it.r.ToString();
        string ver = m_OzsBox.box.ver.ToString();
        string question = OZS_VppText.Fill("#STR_OZS_VPP_BO_C_MOVE", it.t, toTitle, toTag);
        ConfirmApply(question, Widget.TranslateString("#STR_OZS_VPP_BO_YES_MOVE"), "ozs:bo:move:" + root + ":" + ver + ":" + to);
    }

    protected void OzsBoEditClick(string key, Widget edit, string name)
    {
        OZS_VItem it = OzsBoNodeOf(key);
        if (!it)
            return;
        if (name == "TreeEditClose")
        {
            m_OzsBoEditing = "";
            OzsBoTree();
            return;
        }
        if (name == "TreeEditReset")
        {
            m_OzsBoReset = !m_OzsBoReset;
            OzsShowW(edit, "TreeEditResetMark", m_OzsBoReset);
            return;
        }
        if (name == "TreeEditApply")
        {
            string qty = OzsEditText(edit, "TreeEditQty");
            string hp = OzsEditText(edit, "TreeEditHp");
            qty.TrimInPlace();
            hp.TrimInPlace();
            if (qty == "" && hp == "" && !m_OzsBoReset)
            {
                Hint("#STR_OZS_VPP_E_BAD_ARGS");
                return;
            }
            OZS_VppJson j = new OZS_VppJson();
            j.PutStr("id", m_OzsBoxId);
            j.PutInt("root", it.r);
            j.PutInt("node", it.n);
            j.PutStr("qty", qty);
            j.PutStr("hp", hp);
            j.PutBool("reset", m_OzsBoReset);
            j.PutInt("version", m_OzsBox.box.ver);
            OzsAsk(OZS_VppOp.EDIT, j.Text());
        }
    }

    protected void OzsBoGive(OZS_VBox b)
    {
        if (!OzsBoNeedClosed())
            return;
        string cls = OzsEditText(m_OzsBoxPane, "OzsGiveClass");
        cls.TrimInPlace();
        if (cls == "")
        {
            Hint("#STR_OZS_VPP_BO_GIVE_WHAT");
            return;
        }
        int qty = 0;
        string qtyText = OzsEditText(m_OzsBoxPane, "OzsGiveQty");
        if (!OZS_VppText.IntOf(qtyText, qty))
            qty = 0;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", b.id);
        j.PutStr("t", cls);
        j.PutInt("qty", qty);
        OzsAsk(OZS_VppOp.GIVE, j.Text());
    }

    override bool OzsChange(Widget w, bool finished)
    {
        if (m_Shown != OZS_PAGE_BOX || w.GetName() != "OzsTreeFilter")
            return super.OzsChange(w, finished);
        string text = OzsEditText(m_OzsBoxPane, "OzsTreeFilter");
        text.TrimInPlace();
        text.ToLower();
        m_OzsBoFilter = text;
        OzsBoGrid();
        OzsBoTree();
        return true;
    }

    override void OzsConfirm(string action)
    {
        if (action.IndexOf("ozs:bo:") != 0)
        {
            super.OzsConfirm(action);
            return;
        }
        OZS_VppJson j = new OZS_VppJson();
        if (action.IndexOf("ozs:bo:remove:") == 0)
        {
            j.PutStr("id", action.Substring(14, action.Length() - 14));
            j.PutStr("tag", "bo");
            OzsAsk(OZS_VppOp.REMOVE, j.Text());
            return;
        }
        if (action.IndexOf("ozs:bo:empty:") == 0)
        {
            j.PutStr("id", action.Substring(13, action.Length() - 13));
            OzsAsk(OZS_VppOp.EMPTY, j.Text());
            return;
        }
        if (action.IndexOf("ozs:bo:move:") == 0)
        {
            // ozs:bo:move:<root>:<version>:<target>
            string rest = action.Substring(12, action.Length() - 12);
            array<string> parts = new array<string>();
            rest.Split(":", parts);
            if (parts.Count() < 3)
                return;
            j.PutStr("id", m_OzsBoxId);
            j.PutInt("root", parts[0].ToInt());
            j.PutInt("version", parts[1].ToInt());
            j.PutStr("to", parts[2]);
            OzsAsk(OZS_VppOp.MOVE, j.Text());
        }
    }

    // ================================================== answers

    override void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        string err;
        if (op == OZS_VppOp.FACTS && ok)
        {
            OZS_VppFacts f = new OZS_VppFacts();
            if (JsonFileLoader<OZS_VppFacts>.LoadData(json, f, err) && f.ProxyIdleSeconds > 0)
                m_OzsBoIdle = f.ProxyIdleSeconds;
            if (m_Shown == OZS_PAGE_BOX)
                OzsBoHead();
            return;
        }
        if (m_Shown != OZS_PAGE_BOX)
            return;
        if (op == OZS_VppOp.BOX)
        {
            if (ok)
                OzsBoPaint();
            return;
        }
        bool write = op == OZS_VppOp.GIVE || op == OZS_VppOp.EMPTY || op == OZS_VppOp.EDIT;
        bool rootWrite = op == OZS_VppOp.SHELVE || op == OZS_VppOp.MOVE;
        if (write || rootWrite)
        {
            if (!ok)
            {
                OzsSayRefused(json, error);
                // A box that moved on: draw it as it is now.
                OzsAskBox();
                return;
            }
            OZS_VWrite r = new OZS_VWrite();
            JsonFileLoader<OZS_VWrite>.LoadData(json, r, err);
            int version = r.version;
            if (op == OZS_VppOp.MOVE)
                version = r.fromVersion;
            Hint(OZS_VppText.Fill("#STR_OZS_VPP_BO_DONE", version.ToString()));
            if (op == OZS_VppOp.EDIT)
                m_OzsBoEditing = "";
            if (rootWrite || op == OZS_VppOp.EMPTY)
            {
                m_OzsBoOpen.Clear();
                m_OzsBoEditing = "";
            }
            OzsAskBox();
            OzsAskList(true);
            return;
        }
        if (op == OZS_VppOp.LABEL && ok)
        {
            OzsAskList(true);
            return;
        }
        if (op == OZS_VppOp.REPORT || op == OZS_VppOp.CLOSE || op == OZS_VppOp.MOVEHERE || op == OZS_VppOp.REMOVE)
            OzsBoLive(op, ok, json, error);
    }

    // A live command's answer: the newest line first, two kept.
    protected void OzsBoLive(string op, bool ok, string json, string error)
    {
        int h;
        int m;
        int s;
        GetHourMinuteSecond(h, m, s);
        string clock = h.ToString() + ":";
        if (m < 10)
            clock = clock + "0";
        clock = clock + m.ToString();
        string line = "";
        string err;
        if (!ok)
            line = OZS_VppText.Refused(json, error);
        else if (op == OZS_VppOp.REPORT)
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
                string stored = r.stored.ToString();
                line = OZS_VppText.Fill("#STR_OZS_VPP_BX_REPORT", state, stored, session);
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
            OzsAskList(true);
        }
        m_OzsBoLines.InsertAt(clock + " · " + line, 0);
        while (m_OzsBoLines.Count() > 2)
            m_OzsBoLines.Remove(2);
        OzsBoHead();
        if (op == OZS_VppOp.REMOVE && ok)
            ShowPane(OZS_PAGE_BOXES);
    }
}

#endif
#endif
#endif
