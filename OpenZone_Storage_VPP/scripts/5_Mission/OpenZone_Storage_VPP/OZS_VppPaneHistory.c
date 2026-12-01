// Сховище › Скриня › Версії й події (design 2026-12-01 §8.3; board StorageHistory.dc.html;
// layouts ozs_vpp_history.layout and its three row templates, report
// ui/css2layout/ozs_vpp_history.txt).
//
// One box's record: its versions (A is the current one, B the pick, «Без ходів гравців»
// hides the versions a player's move wrote), what goes and what comes on the way from A to
// B (diff, by class), a rollback to a version (the accent strip), and the box's events with
// a search typed as the admin goes. The box is m_OzsBoxId, set by whoever opened the page.
//
// A layer of OZ_VppAdminMenu after OZS_VppPane.c (the file names sort so).

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    // The row templates, in layout units (the report).
    static const float OZS_HI_VER_W = 544;
    static const float OZS_HI_VER_H = 54;
    static const float OZS_HI_DIFF_W = 354;
    static const float OZS_HI_DIFF_H = 20;
    static const float OZS_HI_EV_W = 799;
    static const float OZS_HI_EV_H = 34;
    // Rows drawn at most per list (the rest is said, or filtered by the search).
    static const int OZS_HI_CAP = 300;

    protected ref OZ_VppFlexRows m_OzsHiVerRows;
    protected ref OZ_VppFlexRows m_OzsHiGoneRows;
    protected ref OZ_VppFlexRows m_OzsHiCameRows;
    protected ref OZ_VppFlexRows m_OzsHiEvRows;

    protected ref OZS_VHistory m_OzsHiHist;
    protected ref OZS_VDiff m_OzsHiDiff;
    // The box the page drew last, the version picked as B (0: none), the filter, the
    // version A the list was drawn with, the version a rollback was asked for.
    protected string m_OzsHiBox;
    protected int m_OzsHiB;
    protected bool m_OzsHiMarks;
    protected int m_OzsHiA;
    protected int m_OzsHiRb;
    // Frames left to flow the title's words once they are on screen.
    protected int m_OzsHiFitTries;

    override void OzsCreated()
    {
        super.OzsCreated();
        m_OzsHiHist = new OZS_VHistory();
        m_OzsHiDiff = new OZS_VDiff();
        m_OzsHiBox = "";
        m_OzsHiB = 0;
        m_OzsHiMarks = true;
        m_OzsHiA = 0;
        m_OzsHiRb = 0;
        m_OzsHiFitTries = 0;
        if (!m_OzsHistoryPane)
            return;

        Widget host = m_OzsHistoryPane.FindAnyWidget("OzsVerListRows");
        if (host)
            m_OzsHiVerRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_version_row.layout", "OZS_VerRow", OZS_HI_VER_W, OZS_HI_VER_H);
        host = m_OzsHistoryPane.FindAnyWidget("OzsDiffGoneRows");
        if (host)
            m_OzsHiGoneRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_diff_row.layout", "OZS_DiffRow", OZS_HI_DIFF_W, OZS_HI_DIFF_H);
        host = m_OzsHistoryPane.FindAnyWidget("OzsDiffCameRows");
        if (host)
            m_OzsHiCameRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_diff_row.layout", "OZS_DiffRow", OZS_HI_DIFF_W, OZS_HI_DIFF_H);
        host = m_OzsHistoryPane.FindAnyWidget("OzsEvListRows");
        if (host)
            m_OzsHiEvRows = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_event_row.layout", "OZS_EvRow", OZS_HI_EV_W, OZS_HI_EV_H);
    }

    override void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_HISTORY)
            return;
        if (m_OzsHiBox != m_OzsBoxId)
        {
            m_OzsHiBox = m_OzsBoxId;
            m_OzsHiHist = new OZS_VHistory();
            m_OzsHiDiff = new OZS_VDiff();
            m_OzsHiB = 0;
            m_OzsHiMarks = true;
            m_OzsHiA = 0;
            OzsEditSet(m_OzsHistoryPane, "OzsEvFind", "");
        }
        OzsAskList(false);
        OzsAskBox();
        OzsHiAskHistory();
        OzsHiPaintAll();
        m_OzsHiFitTries = 20;
    }

    override void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown != OZS_PAGE_HISTORY)
            return;
        OzsHiBoxMoved();
    }

    override void OzsResized()
    {
        super.OzsResized();
        if (m_OzsHiVerRows)
            m_OzsHiVerRows.Fit();
        if (m_OzsHiGoneRows)
            m_OzsHiGoneRows.Fit();
        if (m_OzsHiCameRows)
            m_OzsHiCameRows.Fit();
        if (m_OzsHiEvRows)
            m_OzsHiEvRows.Fit();
        m_OzsHiFitTries = 20;
    }

    override void OzsTicked()
    {
        super.OzsTicked();
        if (m_Shown != OZS_PAGE_HISTORY || m_OzsHiFitTries <= 0)
            return;
        m_OzsHiFitTries = m_OzsHiFitTries - 1;
        OzsHiFlow();
    }

    override void OzsAnswer(string op, bool ok, string json, string error)
    {
        super.OzsAnswer(op, ok, json, error);
        if (m_Shown != OZS_PAGE_HISTORY)
            return;
        if (op == OZS_VppOp.HISTORY)
            OzsHiTakeHistory(ok, json);
        else if (op == OZS_VppOp.DIFF)
            OzsHiTakeDiff(ok, json);
        else if (op == OZS_VppOp.BOX)
            OzsHiBoxMoved();
        else if (op == OZS_VppOp.ROLLBACK)
            OzsHiTakeRollback(ok, json, error);
    }

    // ================================================== events of the window

    override bool OzsClick(Widget w)
    {
        if (m_Shown != OZS_PAGE_HISTORY)
            return super.OzsClick(w);

        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsHBack")))
        {
            ShowPane(OZS_PAGE_BOXES);
            return true;
        }
        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsHTabContents")))
        {
            ShowPane(OZS_PAGE_BOX);
            return true;
        }
        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsHTabHistory")))
            return true;
        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsHMap")))
        {
            OzsOpenMap(m_OzsBoxId);
            return true;
        }
        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsHTeleport")))
        {
            OzsHiTeleport();
            return true;
        }
        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsVerAll")))
        {
            m_OzsHiMarks = false;
            OzsHiVersions();
            return true;
        }
        if (OzsHiWithin(w, OzsW(m_OzsHistoryPane, "BtnOzsVerMarks")))
        {
            m_OzsHiMarks = true;
            OzsHiVersions();
            return true;
        }
        if (OzsHiVersionClick(w))
            return true;
        return super.OzsClick(w);
    }

    override bool OzsChange(Widget w, bool finished)
    {
        if (m_Shown == OZS_PAGE_HISTORY && w == OzsW(m_OzsHistoryPane, "OzsEvFind"))
        {
            OzsHiEvents();
            return true;
        }
        return super.OzsChange(w, finished);
    }

    override void OzsConfirm(string action)
    {
        if (action.IndexOf("ozs:hi:") != 0)
        {
            super.OzsConfirm(action);
            return;
        }
        string tail = action.Substring(7, action.Length() - 7);
        if (tail.IndexOf("rollback:") == 0)
        {
            string num = tail.Substring(9, tail.Length() - 9);
            OzsHiRollback(num.ToInt());
        }
    }

    // Whether a clicked widget is a part of target (or target itself).
    protected bool OzsHiWithin(Widget w, Widget target)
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

    // A click on a version row: its pick (B, or A shown as it is) or its rollback.
    protected bool OzsHiVersionClick(Widget w)
    {
        if (!m_OzsHiVerRows)
            return false;
        int i = m_OzsHiVerRows.IndexOf(w);
        if (i < 0)
            return false;
        Widget row = m_OzsHiVerRows.Row(i);
        string key = m_OzsHiVerRows.Key(i);
        int id = key.ToInt();
        int a = OzsHiCurrent();
        if (OzsHiWithin(w, OzsW(row, "VerRowBack")))
        {
            if (id == a)
                return true;
            m_OzsHiB = id;
            OzsHiVersions();
            OzsHiAskDiff();
            OzsHiAskRollback(id);
            return true;
        }
        if (OzsHiWithin(w, OzsW(row, "VerRowPick")))
        {
            if (id == a)
                return true;
            if (id == m_OzsHiB)
                m_OzsHiB = 0;
            else
                m_OzsHiB = id;
            OzsHiVersions();
            OzsHiAskDiff();
            return true;
        }
        return true;
    }

    // ================================================== asking

    protected void OzsHiAskHistory()
    {
        if (m_OzsBoxId == "")
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", m_OzsBoxId);
        OzsAsk(OZS_VppOp.HISTORY, j.Text());
    }

    protected void OzsHiAskDiff()
    {
        int a = OzsHiCurrent();
        m_OzsHiDiff = new OZS_VDiff();
        if (m_OzsHiB == 0 || a == 0 || a == m_OzsHiB)
        {
            OzsHiDiffDraw();
            return;
        }
        OZS_VppJson j = new OZS_VppJson();
        j.PutInt("a", a);
        j.PutInt("b", m_OzsHiB);
        OzsAsk(OZS_VppOp.DIFF, j.Text());
        OzsHiDiffDraw();
    }

    protected void OzsHiAskRollback(int version)
    {
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        string title = OZS_VppText.Title(b);
        string ver = version.ToString();
        string text = OZS_VppText.Fill("#STR_OZS_VPP_HI_C_ROLLBACK", title, ver);
        string yes = OZS_VppText.Tr("#STR_OZS_VPP_HI_C_ROLLBACK_YES");
        ConfirmApply(text, yes, "ozs:hi:rollback:" + ver);
    }

    protected void OzsHiRollback(int version)
    {
        if (m_OzsBoxId == "" || version <= 0)
            return;
        m_OzsHiRb = version;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", m_OzsBoxId);
        j.PutInt("version", version);
        OzsAsk(OZS_VppOp.ROLLBACK, j.Text());
    }

    protected void OzsHiTeleport()
    {
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        string pos = "";
        if (b)
            pos = b.pos;
        OzsTeleport(m_OzsBoxId, pos);
    }

    // ================================================== answers

    protected void OzsHiTakeHistory(bool ok, string json)
    {
        if (!ok)
            return;
        OZS_VHistory h = new OZS_VHistory();
        string err;
        if (!JsonFileLoader<OZS_VHistory>.LoadData(json, h, err))
        {
            OZ_Log.Warn("storage vpp: the history did not read: " + err);
            return;
        }
        if (h.id != m_OzsBoxId)
            return;
        m_OzsHiHist = h;
        OzsHiPaintAll();
        if (m_OzsHiB != 0)
            OzsHiAskDiff();
    }

    protected void OzsHiTakeDiff(bool ok, string json)
    {
        if (!ok)
            return;
        OZS_VDiff d = new OZS_VDiff();
        string err;
        if (!JsonFileLoader<OZS_VDiff>.LoadData(json, d, err))
            return;
        int a = OzsHiCurrent();
        if (d.a != a || d.b != m_OzsHiB)
            return;
        m_OzsHiDiff = d;
        OzsHiDiffDraw();
    }

    protected void OzsHiTakeRollback(bool ok, string json, string error)
    {
        if (!ok)
        {
            // A box that moved on while the admin looked: everything is asked again.
            OZS_VRefusalWords r = new OZS_VRefusalWords();
            string err;
            if (JsonFileLoader<OZS_VRefusalWords>.LoadData(json, r, err) && r.code == "stale")
                OzsHiReask();
            return;
        }
        OZS_VWrite done = new OZS_VWrite();
        string err2;
        JsonFileLoader<OZS_VWrite>.LoadData(json, done, err2);
        string now = done.version.ToString();
        string was = m_OzsHiRb.ToString();
        Hint(OZS_VppText.Fill("#STR_OZS_VPP_HI_ROLLED", now, was));
        m_OzsHiB = 0;
        m_OzsHiDiff = new OZS_VDiff();
        OzsHiReask();
    }

    protected void OzsHiReask()
    {
        OzsHiAskHistory();
        OzsAskBox();
        OzsAskList(true);
    }

    // The box's record or the list moved: the head and the facts again, the versions when
    // the current one is another.
    protected void OzsHiBoxMoved()
    {
        OzsHiHead();
        OzsHiFacts();
        if (OzsHiCurrent() != m_OzsHiA)
        {
            OzsHiVersions();
            if (m_OzsHiB != 0)
                OzsHiAskDiff();
        }
    }

    // ================================================== drawing

    protected void OzsHiPaintAll()
    {
        OzsHiHead();
        OzsHiFacts();
        OzsHiVersions();
        OzsHiDiffDraw();
        OzsHiEvents();
    }

    // The current version: the box's own, else the newest the history holds.
    protected int OzsHiCurrent()
    {
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        if (b && b.ver > 0)
            return b.ver;
        if (m_OzsHiHist.versions.Count() > 0)
            return m_OzsHiHist.versions[0].id;
        return 0;
    }

    // A text from the server's data (a name, a class, a note) goes as it is: a key is not read in it.
    protected void OzsHiRaw(Widget root, string name, string text)
    {
        TextWidget t = TextWidget.Cast(OzsW(root, name));
        if (t)
            t.SetText(text);
    }

    protected void OzsHiHead()
    {
        Widget p = m_OzsHistoryPane;
        if (!p)
            return;
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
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
            tint = OzsHiStateColor(b);
            state = OzsHiStateText(b);
            sub = OzsHiSubText(b);
        }
        OzsHiRaw(p, "OzsHHead", title);
        OzsHiRaw(p, "OzsHChipText", chip);
        OzsHiRaw(p, "OzsHState", state);
        OzsHiRaw(p, "OzsHSub", sub);
        Widget dot = OzsW(p, "OzsHStateDot");
        if (dot)
            dot.SetColor(tint);
        TextWidget st = TextWidget.Cast(OzsW(p, "OzsHState"));
        if (st)
            st.SetColor(tint);
        OzsHiFlow();
    }

    // The word for the box's state with its watchers: «у світі · зачинена · Сокіл».
    protected string OzsHiStateText(OZS_VBox b)
    {
        if (b.status == "removed")
            return OZS_VppText.Tr("#STR_OZS_VPP_ST_REMOVED");
        bool here = OzsInWorldNow(b.id) || b.world == "yes";
        if (!here)
        {
            if (b.world == "no")
                return OZS_VppText.Tr("#STR_OZS_VPP_ST_ABSENT");
            return OZS_VppText.Tr("#STR_OZS_VPP_ST_UNKNOWN");
        }
        string text = OZS_VppText.Tr("#STR_OZS_VPP_ST_IN_WORLD") + " · ";
        if (b.status == "open")
            text = text + OZS_VppText.Tr("#STR_OZS_VPP_ST_OPEN");
        else
            text = text + OZS_VppText.Tr("#STR_OZS_VPP_ST_CLOSED");
        string who = OzsWatchers(b.id);
        if (who != "")
            text = text + " · " + who;
        return text;
    }

    protected int OzsHiStateColor(OZS_VBox b)
    {
        if (b.status == "removed")
            return OZS_VppText.Bad();
        bool here = OzsInWorldNow(b.id) || b.world == "yes";
        if (!here)
        {
            if (b.world == "no")
                return OZS_VppText.Bad();
            return OZS_VppText.Muted();
        }
        if (b.status == "open")
            return OZS_VppText.Alert();
        return OZS_VppText.Ok();
    }

    // «Поставив Сокіл 27.09 14:20 · останній контакт 01.12 05:12 · 4690.2 339.1 10190.4 · 12 м від вас».
    protected string OzsHiSubText(OZS_VBox b)
    {
        string by = b.byName;
        if (by == "")
            by = b.by;
        if (by == "")
            by = "—";
        string placed = OZS_VppText.Stamp(b.at);
        string seen = OZS_VppText.Stamp(b.seen);
        string pos = OZS_VppText.Pos(b.pos);
        string away = OzsAway(b.pos);
        string text = OZS_VppText.Fill("#STR_OZS_VPP_HI_PLACED", by, placed);
        text = text + " · " + OZS_VppText.Fill("#STR_OZS_VPP_HI_SEEN", seen);
        text = text + " · " + pos;
        if (away != "—")
            text = text + " · " + OZS_VppText.Fill("#STR_OZS_VPP_HI_AWAY", away);
        return text;
    }

    // The title, the chip, the sign and the state follow each other, each as wide as its
    // words (a text is cut at its widget's width, and the layout sized them for the board).
    protected void OzsHiFlow()
    {
        Widget p = m_OzsHistoryPane;
        TextWidget head = TextWidget.Cast(OzsW(p, "OzsHHead"));
        Widget chip = OzsW(p, "OzsHChip");
        Widget chipBg = OzsW(p, "OzsHChipBg");
        TextWidget chipText = TextWidget.Cast(OzsW(p, "OzsHChipText"));
        Widget dot = OzsW(p, "OzsHStateDot");
        TextWidget state = TextWidget.Cast(OzsW(p, "OzsHState"));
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

    protected void OzsHiFacts()
    {
        int a = OzsHiCurrent();
        string ver = a.ToString();
        string vers = OZS_VppText.Count(m_OzsHiHist.versions.Count(), "STR_OZS_VPP_N_VERSIONS");
        string evs = OZS_VppText.Count(m_OzsHiHist.events.Count(), "STR_OZS_VPP_HI_N_EVENTS");
        OzsSet(m_OzsHistoryPane, "OzsHFacts", OZS_VppText.Fill("#STR_OZS_VPP_HI_FACTS", ver, vers, evs));
    }

    // ---------------------------------------------------------- the versions

    protected void OzsHiVersions()
    {
        if (!m_OzsHiVerRows || !m_OzsHistoryPane)
            return;
        m_OzsHiVerRows.Clear();
        int a = OzsHiCurrent();
        m_OzsHiA = a;
        int total = m_OzsHiHist.versions.Count();
        int marks = 0;
        int hidden = 0;
        int shown = 0;
        int i;
        for (i = 0; i < total; i++)
        {
            if (m_OzsHiHist.versions[i].source != "live")
                marks++;
        }
        for (i = 0; i < total; i++)
        {
            OZS_VVersion v = m_OzsHiHist.versions[i];
            bool keep = v.id == a || v.id == m_OzsHiB;
            if (m_OzsHiMarks && v.source == "live" && !keep)
            {
                hidden++;
                continue;
            }
            if (shown >= OZS_HI_CAP)
                continue;
            Widget row = m_OzsHiVerRows.Add(v.id.ToString());
            if (!row)
                continue;
            OzsHiVersionRow(row, v, a);
            shown++;
        }
        m_OzsHiVerRows.Fit();

        string all = OZS_VppText.Fill("#STR_OZS_VPP_HI_ALL", total.ToString());
        string mk = OZS_VppText.Fill("#STR_OZS_VPP_HI_MARKS", marks.ToString());
        OzsSet(m_OzsHistoryPane, "BtnOzsVerAllText", all);
        OzsSet(m_OzsHistoryPane, "BtnOzsVerMarksText", mk);
        OzsHiPill("BtnOzsVerAll", !m_OzsHiMarks);
        OzsHiPill("BtnOzsVerMarks", m_OzsHiMarks);
        string more = "";
        if (m_OzsHiMarks && hidden > 0)
            more = OZS_VppText.Fill("#STR_OZS_VPP_HI_MORE", hidden.ToString());
        OzsSet(m_OzsHistoryPane, "OzsVerMore", more);
    }

    protected void OzsHiVersionRow(Widget row, OZS_VVersion v, int a)
    {
        bool isA = v.id == a;
        bool isB = v.id == m_OzsHiB;
        string vid = v.id.ToString();
        OzsSet(row, "VerRowName", OZS_VppText.Fill("#STR_OZS_VPP_HI_VER_NAME", vid));
        OzsShowW(row, "VerRowNow", isA);
        OzsSet(row, "VerRowNowText", "#STR_OZS_VPP_HI_NOW");
        OzsSet(row, "VerRowSource", OZS_VppText.Source(v.source));
        OzsSet(row, "VerRowWhen", OZS_VppText.Stamp(v.at));
        string counts = OZS_VppText.Count(v.roots, "STR_OZS_VPP_N_ROOTS");
        string things = OZS_VppText.Count(v.items, "STR_OZS_VPP_N_ITEMS");
        string note = counts + ", " + things;
        if (v.note != "")
            note = v.note + " · " + note;
        OzsHiRaw(row, "VerRowNote", note);

        string pick = "#STR_OZS_VPP_HI_COMPARE";
        if (isA)
            pick = "A";
        else if (isB)
            pick = "B";
        OzsSet(row, "VerRowPickText", pick);
        OzsShowW(row, "VerRowBack", !isA);

        int edge = OZS_VppText.Edge();
        int ground = OZS_VppText.Raised();
        int mark = OZS_VppText.Faint();
        int ink = OZS_VppText.Ink();
        if (isA)
        {
            edge = OZS_VppText.Picked();
            ground = OZS_VppText.Hit();
            mark = OZS_VppText.Accent();
            ink = OZS_VppText.Accent();
        }
        else if (isB)
        {
            edge = OZS_VppText.Alert();
            mark = OZS_VppText.Alert();
            ink = OZS_VppText.Alert();
        }
        OZ_VppFlex.Paint(row, "OZS_VerRowEdge", edge);
        OZ_VppFlex.Paint(row, "OZS_VerRowBg", ground);
        Widget dot = OzsW(row, "VerRowDot");
        if (dot)
            dot.SetColor(mark);
        TextWidget name = TextWidget.Cast(OzsW(row, "VerRowName"));
        if (name)
            name.SetColor(ink);
    }

    // A chip of the filter, lit or plain.
    protected void OzsHiPill(string name, bool lit)
    {
        Widget btn = OzsW(m_OzsHistoryPane, name);
        if (!btn)
            return;
        int edge = OZS_VppText.Edge();
        int ground = OZS_VppText.Panel();
        int ink = OZS_VppText.Muted();
        if (lit)
        {
            edge = OZS_VppText.Accent();
            ground = OZS_VppText.Picked();
            ink = OZS_VppText.Accent();
        }
        OZ_VppFlex.Paint(btn, name + "Edge", edge);
        OZ_VppFlex.Paint(btn, name + "Bg", ground);
        TextWidget t = TextWidget.Cast(OzsW(btn, name + "Text"));
        if (t)
            t.SetColor(ink);
    }

    // ---------------------------------------------------------- the diff

    protected void OzsHiDiffDraw()
    {
        if (!m_OzsHistoryPane)
            return;
        int a = OzsHiCurrent();
        if (m_OzsHiB == 0)
        {
            OzsSet(m_OzsHistoryPane, "OzsDiffHead", "#STR_OZS_VPP_HI_DIFF_PICK");
            OzsSet(m_OzsHistoryPane, "OzsDiffSub", "");
        }
        else
        {
            string av = a.ToString();
            string bv = m_OzsHiB.ToString();
            OzsSet(m_OzsHistoryPane, "OzsDiffHead", OZS_VppText.Fill("#STR_OZS_VPP_HI_DIFF_HEAD", av, bv));
            int gone = OzsHiSum(m_OzsHiDiff.gone);
            int came = OzsHiSum(m_OzsHiDiff.came);
            string g = gone.ToString();
            string c = came.ToString();
            OzsSet(m_OzsHistoryPane, "OzsDiffSub", OZS_VppText.Fill("#STR_OZS_VPP_HI_DIFF_SUB", g, c));
        }
        OzsHiDiffList(m_OzsHiGoneRows, m_OzsHiDiff.gone, "−", OZS_VppText.Bad());
        OzsHiDiffList(m_OzsHiCameRows, m_OzsHiDiff.came, "+", OZS_VppText.Ok());
    }

    protected int OzsHiSum(array<ref OZS_VCount> list)
    {
        int sum = 0;
        for (int i = 0; i < list.Count(); i++)
            sum = sum + list[i].n;
        return sum;
    }

    protected void OzsHiDiffList(OZ_VppFlexRows rows, array<ref OZS_VCount> list, string sign, int color)
    {
        if (!rows)
            return;
        rows.Clear();
        int count = list.Count();
        if (count > OZS_HI_CAP)
            count = OZS_HI_CAP;
        if (count == 0)
        {
            Widget empty = rows.Add("-");
            if (empty)
            {
                OzsSetColor(empty, "DiffRowText", "—", OZS_VppText.Muted());
            }
            rows.Fit();
            return;
        }
        for (int i = 0; i < count; i++)
        {
            Widget row = rows.Add(i.ToString());
            if (!row)
                continue;
            string n = list[i].n.ToString();
            string line = sign + " " + list[i].t + " ×" + n;
            TextWidget t = TextWidget.Cast(OzsW(row, "DiffRowText"));
            if (t)
            {
                t.SetText(line);
                t.SetColor(color);
            }
        }
        rows.Fit();
    }

    // ---------------------------------------------------------- the events

    protected void OzsHiEvents()
    {
        if (!m_OzsHiEvRows || !m_OzsHistoryPane)
            return;
        m_OzsHiEvRows.Clear();
        string needle = OzsEditText(m_OzsHistoryPane, "OzsEvFind");
        needle.TrimInPlace();
        needle.ToLower();
        int shown = 0;
        for (int i = 0; i < m_OzsHiHist.events.Count(); i++)
        {
            if (shown >= OZS_HI_CAP)
                break;
            OZS_VEvent e = m_OzsHiHist.events[i];
            if (!OzsHiEventPasses(e, needle))
                continue;
            Widget row = m_OzsHiEvRows.Add(e.id.ToString());
            if (!row)
                continue;
            OzsHiEventRow(row, e);
            shown++;
        }
        m_OzsHiEvRows.Fit();
    }

    protected bool OzsHiEventPasses(OZS_VEvent e, string needle)
    {
        if (needle == "")
            return true;
        string words = OZS_VppText.Kind(e.kind);
        string hay = e.t + " " + e.name + " " + e.admin;
        hay = hay + " " + words + " " + e.kind;
        hay.ToLower();
        return hay.IndexOf(needle) != -1;
    }

    protected void OzsHiEventRow(Widget row, OZS_VEvent e)
    {
        bool byAdmin = e.kind.IndexOf("admin_") == 0;
        string who = e.name;
        if (e.admin != "")
            who = e.admin;
        OzsSet(row, "EvRowWhen", OZS_VppText.Stamp(e.at));
        OzsHiRaw(row, "EvRowKind", OZS_VppText.Kind(e.kind));
        OzsHiRaw(row, "EvRowWho", who);
        OzsHiRaw(row, "EvRowCls", e.t);
        OzsHiRaw(row, "EvRowQty", OzsHiQty(e.qty));
        OzsHiRaw(row, "EvRowCell", OzsHiCell(e));
        OzsHiRaw(row, "EvRowNote", e.note);
        TextWidget kind = TextWidget.Cast(OzsW(row, "EvRowKind"));
        if (kind)
        {
            if (byAdmin)
                kind.SetColor(OZS_VppText.Accent());
            else
                kind.SetColor(OZS_VppText.Ink());
        }
    }

    protected string OzsHiQty(float q)
    {
        if (q <= 0)
            return "";
        int whole = Math.Round(q);
        float gap = q - whole;
        if (gap < 0)
            gap = -gap;
        if (gap < 0.05)
            return whole.ToString();
        return OZS_VppText.Dec(q);
    }

    // «гніздо 3» for a slot, «рядок,стовпчик» for a cell of the grid.
    protected string OzsHiCell(OZS_VEvent e)
    {
        if (e.slot != "" && e.slot != "-1")
            return OZS_VppText.Fill("#STR_OZS_VPP_HI_SLOT", e.slot);
        if (e.row >= 0 && e.col >= 0)
        {
            string r = e.row.ToString();
            string c = e.col.ToString();
            return r + "," + c;
        }
        return "";
    }
}

#endif
#endif
#endif
