// The module «Сховище» of the OpenZone window in VPP (design
// docs/specs/2026-12-01-openzone-storage-vpp-design.md §8): the first layer of this
// module over OZ_VppAdminMenu.
//
// It makes the pages -- six on the rail, three reached from the list of boxes (the box,
// its versions and events, the recovery of a lost box: detail pages of the core's
// window, §5) -- keeps what several pages read (the list of boxes and lockers, what the
// engine has right now, who is online, the box on view), and hands the window's events
// on to the page layers through the hooks below (Ozs*). A page layer is a file
// OZS_VppPane<Page>.c: the names sort after this one, so its `override` finds the hook,
// and each calls super for what is not its own.
//
// The pages are converted from the mockup's boards (css2layout; the reports
// ui/css2layout/ozs_vpp_*.txt name every widget). They carry their own colours and
// follow the window by themselves.
//
// Guards: NO_GUI -- the server compiles Mission without UI; AVPPAdminTools -- the name
// of VPP's CfgMods class, which the engine defines where VPP is loaded: without VPP this
// file does not compile at all. In the storage mod itself since 2026-12-02 (before, the
// glue pbo OpenZone_Storage_VPP).
//
// Members of this layer start with Ozs (fields m_Ozs): every mod with pages in the
// window modifies the same class, and a name two of them have does not compile. Widget names are unique in the
// whole window. Fields are declared bare and set in OnCreate.

#ifdef AVPPAdminTools
#ifndef NO_GUI

modded class OZ_VppAdminMenu
{
    static const string OZS_MOD          = "storage";
    static const string OZS_PAGE_BOXES   = "storage.boxes";
    static const string OZS_PAGE_SHELF   = "storage.shelf";
    static const string OZS_PAGE_FIND    = "storage.find";
    static const string OZS_PAGE_PLAYERS = "storage.players";
    static const string OZS_PAGE_MAP     = "storage.map";
    static const string OZS_PAGE_HEALTH  = "storage.health";
    static const string OZS_PAGE_BOX     = "storage.box";
    static const string OZS_PAGE_HISTORY = "storage.history";
    static const string OZS_PAGE_RESCUE  = "storage.rescue";
    static const string OZS_LAYOUTS      = "OpenZone_Storage/gui/layouts/";

    // The pages, as created.
    protected Widget m_OzsBoxesPane;
    protected Widget m_OzsShelfPane;
    protected Widget m_OzsFindPane;
    protected Widget m_OzsPlayersPane;
    protected Widget m_OzsMapPane;
    protected Widget m_OzsHealthPane;
    protected Widget m_OzsBoxPane;
    protected Widget m_OzsHistoryPane;
    protected Widget m_OzsRescuePane;

    // What several pages read: the bridge's list, the engine's own answer, who is online,
    // the box the detail pages show (its id, and its answer once it came).
    protected ref OZS_VList m_OzsList;
    protected ref OZS_VppLive m_OzsLive;
    protected ref OZS_VppOnline m_OzsOnline;
    protected ref OZS_VBoxAnswer m_OzsBox;
    protected string m_OzsBoxId;
    // The pick of the list: a box's id, or "locker:" and a locker's key. The map and the
    // list share it.
    protected string m_OzsPick;
    // The player the page Гравці shows: another page sends the admin there with one.
    protected string m_OzsPlayerUid;
    // When the list was asked last (the game's ms) and how often it changed.
    protected int m_OzsListAsked;
    protected int m_OzsListRev;

    override void OnCreate(Widget RootW)
    {
        super.OnCreate(RootW);
        if (!M_SUB_WIDGET)
            return;

        m_OzsList = new OZS_VList();
        m_OzsLive = new OZS_VppLive();
        m_OzsOnline = new OZS_VppOnline();
        m_OzsBox = new OZS_VBoxAnswer();
        m_OzsBoxId = "";
        m_OzsPick = "";
        m_OzsPlayerUid = "";
        m_OzsListAsked = -100000;
        m_OzsListRev = 0;

        // The rail's order, the mockup's: Скрині й шафки, Полиця, Пошук предмета, Гравці,
        // Мапа, Стан і журнал (Файли конфігів joins last by itself).
        m_OzsBoxesPane = OzsAddPage(OZS_PAGE_BOXES, "#STR_OZS_VPP_PAGE_BOXES", "ozs_vpp_boxes", "OzsBoxesPane", "");
        m_OzsShelfPane = OzsAddPage(OZS_PAGE_SHELF, "#STR_OZS_VPP_PAGE_SHELF", "ozs_vpp_shelf", "OzsShelfPane", "");
        m_OzsFindPane = OzsAddPage(OZS_PAGE_FIND, "#STR_OZS_VPP_PAGE_FIND", "ozs_vpp_find", "OzsFindPane", "");
        m_OzsPlayersPane = OzsAddPage(OZS_PAGE_PLAYERS, "#STR_OZS_VPP_PAGE_PLAYERS", "ozs_vpp_players", "OzsPlayersPane", "");
        m_OzsMapPane = OzsAddPage(OZS_PAGE_MAP, "#STR_OZS_VPP_PAGE_MAP", "ozs_vpp_map", "OzsMapPane", "");
        m_OzsHealthPane = OzsAddPage(OZS_PAGE_HEALTH, "#STR_OZS_VPP_PAGE_HEALTH", "ozs_vpp_health", "OzsHealthPane", "");
        m_OzsBoxPane = OzsAddPage(OZS_PAGE_BOX, "#STR_OZS_VPP_PAGE_BOX", "ozs_vpp_box", "OzsBoxPane", OZS_PAGE_BOXES);
        m_OzsHistoryPane = OzsAddPage(OZS_PAGE_HISTORY, "#STR_OZS_VPP_PAGE_BOX", "ozs_vpp_history", "OzsHistoryPane", OZS_PAGE_BOXES);
        m_OzsRescuePane = OzsAddPage(OZS_PAGE_RESCUE, "#STR_OZS_VPP_PAGE_BOX", "ozs_vpp_rescue", "OzsRescuePane", OZS_PAGE_BOXES);

        OzsCreated();
    }

    // A page of the module: its layout under the window's root, on the rail -- or, with a
    // parent, a detail page off the rail (the core's RegisterDetail).
    protected Widget OzsAddPage(string id, string label, string layout, string rootName, string parent)
    {
        string path = OZS_LAYOUTS + layout + ".layout";
        Widget pane = OZ_VppFlex.Create(path, M_SUB_WIDGET, rootName);
        if (!pane)
        {
            OZ_Log.Error("storage vpp page: layout failed to load: " + path);
            return null;
        }
        if (parent == "")
            RegisterPage(OZS_MOD, "#STR_OZS_MODULE", id, label, pane, "");
        else
            RegisterDetail(OZS_MOD, "#STR_OZS_MODULE", id, parent, label, pane);
        return pane;
    }

    // A page of this module (Файли конфігів is the core's).
    protected bool OzsIsPage(string id)
    {
        return id.IndexOf("storage.") == 0 && !IsFilesPage(id);
    }

    // ================================================== the hooks of the page layers

    // Every page is made: a layer makes its lists and binds what it needs.
    protected void OzsCreated()
    {
    }

    // A page of the module is shown.
    protected void OzsShown(string id)
    {
    }

    // An answer of the section "storage", after the shared state took what it keeps.
    protected void OzsAnswer(string op, bool ok, string json, string error)
    {
    }

    // The list, what the engine has, or who is online changed.
    protected void OzsListChanged()
    {
    }

    // The window changed size: rows as wide as their lists again.
    protected void OzsResized()
    {
    }

    // Every frame while a page of the module is on screen.
    protected void OzsTicked()
    {
    }

    // A click / an edit's change / a mouse button on a page of the module: true when a
    // layer took it.
    protected bool OzsClick(Widget w)
    {
        return false;
    }

    protected bool OzsChange(Widget w, bool finished)
    {
        return false;
    }

    protected bool OzsMouseDown(Widget w, int x, int y, int button)
    {
        return false;
    }

    protected bool OzsMouseUp(Widget w, int x, int y, int button)
    {
        return false;
    }

    // The confirm strip's "yes" for an action of the module ("ozs:...").
    protected void OzsConfirm(string action)
    {
    }

    // ================================================== the window's events

    override void OnPaneShown(string id)
    {
        super.OnPaneShown(id);
        if (!M_SUB_WIDGET || !OzsIsPage(id))
            return;
        OzsShown(id);
        m_OzsTabTries = 20;
    }

    override void OnAdminResponse(string sectionId, string op, bool ok, string json, string error)
    {
        super.OnAdminResponse(sectionId, op, ok, json, error);
        if (sectionId != OZS_VppOp.SECTION || !M_SUB_WIDGET)
            return;
        OzsTake(op, ok, json);
        OzsAnswer(op, ok, json, error);
    }

    override void OnWindowResized(float w, float h)
    {
        super.OnWindowResized(w, h);
        if (!M_SUB_WIDGET)
            return;
        OzsResized();
    }

    override void Tick()
    {
        super.Tick();
        if (!M_SUB_WIDGET || !OzsIsPage(m_Shown))
            return;
        OzsTicked();
        if (m_OzsTabTries > 0)
        {
            m_OzsTabTries = m_OzsTabTries - 1;
            OzsFitTabs();
        }
    }

    // Ticks left to fit the tabs of a box's detail pages (a caption is measured after a
    // layout pass).
    protected int m_OzsTabTries;

    // The two tabs of a box's pages («Вміст», «Версії й події») as wide as their captions,
    // the second right after the first: the English captions are longer than the board's.
    protected void OzsFitTabs()
    {
        Widget p;
        string first;
        string second;
        if (m_Shown == OZS_PAGE_BOX)
        {
            p = m_OzsBoxPane;
            first = "BtnOzsTabContents";
            second = "BtnOzsTabHistory";
        }
        else if (m_Shown == OZS_PAGE_HISTORY)
        {
            p = m_OzsHistoryPane;
            first = "BtnOzsHTabContents";
            second = "BtnOzsHTabHistory";
        }
        else if (m_Shown == OZS_PAGE_RESCUE)
        {
            p = m_OzsRescuePane;
            first = "BtnOzsRTabContents";
            second = "BtnOzsRTabHistory";
        }
        if (!p)
            return;
        Widget a = OzsW(p, first);
        Widget b = OzsW(p, second);
        if (!a || !b)
            return;
        float s = OZ_VppFlex.Scale();
        float ax;
        float ay;
        a.GetPos(ax, ay);
        float aw = OzsFitTab(a, 16 * s);
        float bx;
        float by;
        b.GetPos(bx, by);
        OzsFitTab(b, 16 * s);
        b.SetPos(ax + aw + 2 * s, by);
    }

    // A tab as wide as its caption plus `pad` each side: the tab, its ground and its bar
    // take the width, the caption stands `pad` in. Returns the width.
    protected float OzsFitTab(Widget tab, float pad)
    {
        string name = tab.GetName();
        TextWidget cap = TextWidget.Cast(tab.FindAnyWidget(name + "Text"));
        float w;
        float h;
        tab.GetSize(w, h);
        if (!cap)
            return w;
        int tw = OZ_VppFlex.TextWidth(cap);
        if (tw <= 0)
            return w;
        float fit = tw + 2 * pad;
        tab.SetSize(fit, h);
        Widget ground = tab.FindAnyWidget(name + "Bg");
        Widget bar = tab.FindAnyWidget(name + "Bar");
        float gw;
        float gh;
        if (ground)
        {
            ground.GetSize(gw, gh);
            ground.SetSize(fit, gh);
        }
        if (bar)
        {
            bar.GetSize(gw, gh);
            bar.SetSize(fit, gh);
        }
        float cx;
        float cy;
        float cw;
        float ch;
        cap.GetPos(cx, cy);
        cap.GetSize(cw, ch);
        cap.SetPos(pad, cy);
        cap.SetSize(tw + 2, ch);
        return fit;
    }

    override bool OnClick(Widget w, int x, int y, int button)
    {
        if (w && M_SUB_WIDGET && OzsIsPage(m_Shown) && OzsClick(w))
            return true;
        return super.OnClick(w, x, y, button);
    }

    override bool OnChange(Widget w, int x, int y, bool finished)
    {
        if (w && M_SUB_WIDGET && OzsIsPage(m_Shown) && OzsChange(w, finished))
            return true;
        return super.OnChange(w, x, y, finished);
    }

    override bool OnMouseButtonDown(Widget w, int x, int y, int button)
    {
        if (w && M_SUB_WIDGET && OzsIsPage(m_Shown) && OzsMouseDown(w, x, y, button))
            return true;
        return super.OnMouseButtonDown(w, x, y, button);
    }

    override bool OnMouseButtonUp(Widget w, int x, int y, int button)
    {
        if (w && M_SUB_WIDGET && OzsIsPage(m_Shown) && OzsMouseUp(w, x, y, button))
            return true;
        return super.OnMouseButtonUp(w, x, y, button);
    }

    // The confirm strip's "yes". The module's actions start with "ozs:".
    override void OnConfirmed(string action)
    {
        if (action.IndexOf("ozs:") != 0)
        {
            super.OnConfirmed(action);
            return;
        }
        OzsConfirm(action);
    }

    // The section's reads are asked all the time and are not news for the journal.
    override bool IsReadOp(string op)
    {
        if (OZS_VppOp.IsRead(op))
            return true;
        return super.IsReadOp(op);
    }

    // The class fields of the module find classes while their name is typed.
    override void ClassFields(OZ_ClassPick pick)
    {
        super.ClassFields(pick);
        pick.Bind("OzsGiveClass", OZ_ClassIndex.ITEM);
        pick.Bind("OzsFdClass", OZ_ClassIndex.ITEM);
    }

    // ================================================== the shared state

    // The answers several pages read: kept here before the page layers see them.
    protected void OzsTake(string op, bool ok, string json)
    {
        if (!ok)
            return;
        string err;
        if (op == OZS_VppOp.LIST)
        {
            OZS_VList list = new OZS_VList();
            if (!JsonFileLoader<OZS_VList>.LoadData(json, list, err))
            {
                OZ_Log.Warn("storage vpp: the list did not read: " + err);
                return;
            }
            m_OzsList = list;
            m_OzsListRev++;
            OzsListChanged();
            return;
        }
        if (op == OZS_VppOp.LIVE)
        {
            OZS_VppLive live = new OZS_VppLive();
            if (!JsonFileLoader<OZS_VppLive>.LoadData(json, live, err))
                return;
            m_OzsLive = live;
            m_OzsListRev++;
            OzsListChanged();
            return;
        }
        if (op == OZS_VppOp.ONLINE)
        {
            OZS_VppOnline online = new OZS_VppOnline();
            if (!JsonFileLoader<OZS_VppOnline>.LoadData(json, online, err))
                return;
            m_OzsOnline = online;
            OzsListChanged();
            return;
        }
        if (op == OZS_VppOp.BOX)
        {
            OZS_VBoxAnswer b = new OZS_VBoxAnswer();
            if (!JsonFileLoader<OZS_VBoxAnswer>.LoadData(json, b, err))
            {
                OZ_Log.Warn("storage vpp: a box did not read: " + err);
                return;
            }
            // A late answer for a box the admin has left is dropped.
            if (!b.box || b.box.id != m_OzsBoxId)
                return;
            m_OzsBox = b;
            OzsNameBox();
        }
    }

    protected void OzsAsk(string op, string json)
    {
        Ask(OZS_VppOp.SECTION, op, json);
    }

    // The list and what the engine has, asked again unless asked a moment ago.
    // The list is the module's biggest common answer (20 KB on the stand) and a page shown
    // asks for it: a page switch takes the copy at hand while it is under 20 s old. A
    // write and «Оновити» ask with force.
    protected void OzsAskList(bool force)
    {
        // What stands and who is in it is the server's own, small: asked every time.
        OzsAsk(OZS_VppOp.LIVE, "{}");
        int now = GetGame().GetTime();
        if (!force && m_OzsListAsked > 0 && now - m_OzsListAsked < 20000)
            return;
        m_OzsListAsked = now;
        OzsAsk(OZS_VppOp.LIST, "{}");
    }

    protected void OzsAskOnline()
    {
        OzsAsk(OZS_VppOp.ONLINE, "{}");
    }

    // A box of the bridge's list (or the box on view) by its id.
    protected OZS_VBox OzsFindBox(string id)
    {
        if (id == "")
            return null;
        int i;
        for (i = 0; i < m_OzsList.boxes.Count(); i++)
        {
            if (m_OzsList.boxes[i].id == id)
                return m_OzsList.boxes[i];
        }
        if (m_OzsBox && m_OzsBox.box && m_OzsBox.box.id == id)
            return m_OzsBox.box;
        return null;
    }

    // A locker by its key (anchor) or by the engine's id of it.
    protected OZS_VLocker OzsFindLocker(string keyOrId)
    {
        if (keyOrId == "")
            return null;
        for (int i = 0; i < m_OzsList.lockers.Count(); i++)
        {
            OZS_VLocker l = m_OzsList.lockers[i];
            if (l.anchor == keyOrId || l.id == keyOrId)
                return l;
        }
        return null;
    }

    // What the engine has of a box right now; null when it has no such box.
    protected OZS_VppLiveBox OzsLiveBox(string id)
    {
        for (int i = 0; i < m_OzsLive.boxes.Count(); i++)
        {
            if (m_OzsLive.boxes[i].id == id)
                return m_OzsLive.boxes[i];
        }
        return null;
    }

    protected OZS_VppLiveStash OzsLiveStash(string id)
    {
        for (int i = 0; i < m_OzsLive.stashes.Count(); i++)
        {
            if (m_OzsLive.stashes[i].id == id)
                return m_OzsLive.stashes[i];
        }
        return null;
    }

    // Who has a box's (or a stash's) session on screen now, names joined; empty: nobody.
    protected string OzsWatchers(string id)
    {
        array<string> names;
        OZS_VppLiveBox lb = OzsLiveBox(id);
        if (lb)
            names = lb.watchers;
        OZS_VppLiveStash ls = OzsLiveStash(id);
        if (ls)
            names = ls.watchers;
        if (!names)
            return "";
        string all = "";
        for (int i = 0; i < names.Count(); i++)
        {
            if (all != "")
                all = all + ", ";
            all = all + names[i];
        }
        return all;
    }

    // Whether the engine has the box now (the record says what the last boot said).
    protected bool OzsInWorldNow(string id)
    {
        return OzsLiveBox(id) != null;
    }

    // The admin's own spot; false while he has no character.
    protected bool OzsMe(out vector at)
    {
        at = "0 0 0";
        Man me = GetGame().GetPlayer();
        if (!me)
            return false;
        at = me.GetPosition();
        return true;
    }

    // How far a spot is from the admin, as the list writes it; — when either is unknown.
    protected string OzsAway(string pos)
    {
        vector me;
        vector there;
        if (!OzsMe(me) || !OZS_VppText.Spot(pos, there))
            return "—";
        return OZS_VppText.Away(me, there);
    }

    protected float OzsMetres(string pos)
    {
        vector me;
        vector there;
        if (!OzsMe(me) || !OZS_VppText.Spot(pos, there))
            return 1000000000;
        return OZS_VppText.Metres(me, there);
    }

    // To a box or a locker the server has, else to the spot (where a lost box stood).
    protected void OzsTeleport(string id, string pos)
    {
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", id);
        j.PutStr("pos", pos);
        OzsAsk(OZS_VppOp.TELEPORT, j.Text());
    }

    // ================================================== the box on view

    // The detail pages say which box they show: its label, else its tag.
    protected void OzsNameBox()
    {
        OZS_VBox b = OzsFindBox(m_OzsBoxId);
        string label = "#STR_OZS_VPP_PAGE_BOX";
        if (b)
            label = OZS_VppText.Title(b);
        SetPageLabel(OZS_PAGE_BOX, label);
        SetPageLabel(OZS_PAGE_HISTORY, label);
        SetPageLabel(OZS_PAGE_RESCUE, label);
    }

    // A box's own page: its contents, or -- for a box the world lost or the archive --
    // the page that recovers its cargo.
    protected void OzsOpenBox(string id)
    {
        if (id == "")
            return;
        if (id != m_OzsBoxId)
        {
            m_OzsBoxId = id;
            m_OzsBox = new OZS_VBoxAnswer();
        }
        OzsNameBox();
        string page = OZS_PAGE_BOX;
        OZS_VBox b = OzsFindBox(id);
        if (b && b.kind != "stash" && !OzsInWorldNow(id))
        {
            if (b.status == "removed" || b.world == "no")
                page = OZS_PAGE_RESCUE;
        }
        ShowPane(page);
    }

    // The page Гравці, on one player.
    protected void OzsOpenPlayer(string uid)
    {
        m_OzsPlayerUid = uid;
        ShowPane(OZS_PAGE_PLAYERS);
    }

    // The map, on one box or locker (the pick the list and the map share).
    protected void OzsOpenMap(string pick)
    {
        if (pick != "")
            m_OzsPick = pick;
        ShowPane(OZS_PAGE_MAP);
    }

    // The box on view asked again (after a change: its record has a new version).
    protected void OzsAskBox()
    {
        if (m_OzsBoxId == "")
            return;
        OZS_VppJson j = new OZS_VppJson();
        j.PutStr("id", m_OzsBoxId);
        OzsAsk(OZS_VppOp.BOX, j.Text());
    }

    // ================================================== widgets

    protected Widget OzsW(Widget root, string name)
    {
        if (!root)
            return null;
        return root.FindAnyWidget(name);
    }

    // A text widget's words: a key is translated.
    protected void OzsSet(Widget root, string name, string text)
    {
        TextWidget t = TextWidget.Cast(OzsW(root, name));
        if (t)
            t.SetText(OZS_VppText.Tr(text));
    }

    protected void OzsSetColor(Widget root, string name, string text, int color)
    {
        TextWidget t = TextWidget.Cast(OzsW(root, name));
        if (!t)
            return;
        t.SetText(OZS_VppText.Tr(text));
        t.SetColor(color);
    }

    // A rich text's words (the converter makes a wrapped paragraph a RichTextWidget).
    protected void OzsSetRich(Widget root, string name, string text)
    {
        RichTextWidget r = RichTextWidget.Cast(OzsW(root, name));
        if (r)
        {
            r.SetText(OZS_VppText.Tr(text));
            return;
        }
        OzsSet(root, name, text);
    }

    // A text cut to its box with "…" when its words are wider (a class name in a narrow
    // cell clipped mid-letter on the stand). Counts characters, not bytes.
    protected void OzsFitText(Widget root, string name, string text)
    {
        TextWidget t = TextWidget.Cast(OzsW(root, name));
        if (!t)
            return;
        t.SetText(text);
        float w;
        float h;
        t.GetSize(w, h);
        if (w <= 0)
            return;
        int n = text.LengthUtf8();
        int guard = 0;
        while (OZ_VppFlex.TextWidth(t) > w && n > 1 && guard < 64)
        {
            n--;
            string cut = text.SubstringUtf8(0, n);
            t.SetText(cut + "…");
            guard++;
        }
    }

    protected void OzsShowW(Widget root, string name, bool show)
    {
        Widget w = OzsW(root, name);
        if (w)
            w.Show(show);
    }

    protected string OzsEditText(Widget root, string name)
    {
        EditBoxWidget e = EditBoxWidget.Cast(OzsW(root, name));
        if (!e)
            return "";
        return e.GetText();
    }

    protected void OzsEditSet(Widget root, string name, string text)
    {
        EditBoxWidget e = EditBoxWidget.Cast(OzsW(root, name));
        if (e)
            e.SetText(text);
    }

    // A select of the boards is a button with a caption (its options cycled by click).
    protected void OzsSelectSet(Widget root, string name, string text)
    {
        OzsSet(root, name + "Text", text);
    }

    // A refused answer, said on the journal's line in the admin's language.
    protected void OzsSayRefused(string json, string error)
    {
        Hint(OZS_VppText.Refused(json, error));
    }
}

#endif
#endif
