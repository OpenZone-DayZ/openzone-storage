// The page «Мапа» of the module «Сховище» (storage.map; board StorageMap.dc.html, report
// ui/css2layout/ozs_vpp_map.txt): the game's own map with the boxes and lockers of the list,
// and the admin among them; a click on a mark picks it, the card on the right says what it
// is and leads to the box, the list or the spot.
//
// The map is a MapWidget made once inside the frame OzsMap (layout ozs_vpp_mapwidget).
// Three facts of the engine rule this file (skill dayz-modding, gui-layouts.md):
//  - nothing can be drawn over a MapWidget (§19): the chips, the zoom and the scale stand
//    above and below it, the marks are the map's own (AddUserMark);
//  - a MapWidget never fires OnClick (§21): a click is the pair OnMouseButtonDown/Up, and a
//    move of a few pixels between them is a drag of the map, not a click;
//  - SetMapPos on the tick a pane is shown can miss (§28): it is re-issued on every tick of a
//    short settling window, and the window ends at the first press on the map, so a drag is
//    never pulled back.
//
// Members start with OzsMp (fields m_OzsMp): every glue modifies the same class.

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

// One mark of the map: a box or a locker, with the spot the map shows it at.
class OZS_VppMapPin
{
    // The pick it is: a box id, or "locker:" and the anchor.
    string key;
    // 0 a closed box, 1 a locker, 2 an open box, 3 a box the engine lacks.
    int kind;
    string name;
    // The engine's id (a box's, a locker's); empty when the engine has none.
    string id;
    string anchor;
    string posText;
    vector pos;
    // Whether the engine has it now.
    bool here;
}

modded class OZ_VppAdminMenu
{
    protected MapWidget m_OzsMpMap;
    protected ref array<ref OZS_VppMapPin> m_OzsMpPins;
    // Whether the chips Show0..3 (boxes, lockers, open, absent) are on: 1 or 0.
    protected ref array<int> m_OzsMpOn;
    protected ref array<int> m_OzsMpCount;
    protected ref OZ_VppFlexRows m_OzsMpNear;
    protected float m_OzsMpScale;
    protected int m_OzsMpDownX;
    protected int m_OzsMpDownY;
    // What the marks were drawn from (the list's revision, the chips, the pick, the admin).
    protected string m_OzsMpSig;
    protected string m_OzsMpPickDrawn;
    // The settling window after a show or «Мапа на мені»: until when SetMapPos is re-issued,
    // whether the scale is still to be set, and whom the map is aimed at.
    protected int m_OzsMpSettleUntil;
    protected bool m_OzsMpNeedScale;
    protected bool m_OzsMpAimMe;
    protected int m_OzsMpSlow;
    protected int m_OzsMpAsked;
    protected string m_OzsMpCursorText;
    protected string m_OzsMpScaleText;
    protected string m_OzsMpOffText;

    static const float OZS_MP_PICK_PX = 14.0;
    static const int OZS_MP_DRAG_PX = 12;
    static const int OZS_MP_NEAR_M = 500;
    static const int OZS_MP_MAX_PINS = 600;
    static const string OZS_MP_ICON_BOX = "\\DZ\\gear\\navigation\\data\\map_tsign_ca.paa";
    static const string OZS_MP_ICON_LOCKER = "\\DZ\\gear\\navigation\\data\\map_tshelter_ca.paa";
    static const string OZS_MP_ICON_ME = "\\DZ\\gear\\navigation\\data\\map_transmitter_ca.paa";

    override protected void OzsCreated()
    {
        super.OzsCreated();

        m_OzsMpPins = new array<ref OZS_VppMapPin>();
        m_OzsMpOn = new array<int>();
        m_OzsMpCount = new array<int>();
        for (int c = 0; c < 4; c++)
        {
            m_OzsMpOn.Insert(1);
            m_OzsMpCount.Insert(0);
        }
        m_OzsMpScale = 0.25;
        m_OzsMpDownX = -1;
        m_OzsMpDownY = -1;
        m_OzsMpSig = "";
        m_OzsMpPickDrawn = "";
        m_OzsMpSettleUntil = 0;
        m_OzsMpNeedScale = false;
        m_OzsMpAimMe = false;
        m_OzsMpSlow = 0;
        m_OzsMpAsked = 0;
        m_OzsMpCursorText = "";
        m_OzsMpScaleText = "";
        m_OzsMpOffText = "";

        // The map is made on the page's first show (OzsMpMake): made while its page was
        // hidden, it drew nothing on the stand (2026-12-01).

        Widget host = OzsW(m_OzsMapPane, "OzsMapNear");
        m_OzsMpNear = new OZ_VppFlexRows(m_Flex, host, OZS_LAYOUTS + "ozs_vpp_map_near_row.layout", "OZS_MapNearRow", 343, 34);
    }

    override protected void OzsShown(string id)
    {
        super.OzsShown(id);
        if (id != OZS_PAGE_MAP)
            return;

        OzsAskList(false);
        OzsMpMake();
        OzsMpFitMap();
        m_OzsMpAsked = GetGame().GetTime();
        m_OzsMpAimMe = false;
        OzsMpSettle(2500);
        m_OzsMpSig = "";
        m_OzsMpSlow = 0;
        OzsMpRefresh();
    }

    override protected void OzsListChanged()
    {
        super.OzsListChanged();
        if (m_Shown == OZS_PAGE_MAP)
            OzsMpRefresh();
    }

    // The map widget, made once, while the page is shown.
    protected void OzsMpMake()
    {
        if (m_OzsMpMap)
            return;
        Widget frame = OzsW(m_OzsMapPane, "OzsMap");
        if (!frame)
            return;
        // The frame clips nothing: the map is the only thing in it that is drawn.
        frame.ClearFlags(WidgetFlags.CLIPCHILDREN);
        Widget made = OZ_VppFlex.Create(OZS_LAYOUTS + "ozs_vpp_mapwidget.layout", frame, "OzsMapWidget");
        m_OzsMpMap = MapWidget.Cast(made);
        if (!m_OzsMpMap)
            OZ_Log.Error("storage vpp map: the map widget did not load");
    }

    // The map as large as its frame, in pixels: a MapWidget sized relative to its parent drew
    // nothing on the stand (2026-12-01), the PDA's map page sizes its map exactly.
    protected void OzsMpFitMap()
    {
        if (!m_OzsMpMap)
            return;
        Widget frame = OzsW(m_OzsMapPane, "OzsMap");
        if (!frame)
            return;
        float w;
        float h;
        frame.GetSize(w, h);
        if (w <= 0 || h <= 0)
            return;
        float s = OZ_VppFlex.Scale();
        m_OzsMpMap.SetPos(s, s);
        m_OzsMpMap.SetSize(w - 2 * s, h - 2 * s);
        m_OzsMpMap.Show(true);
        m_OzsMpMap.Update();
    }

    override protected void OzsResized()
    {
        super.OzsResized();
        OzsMpFitMap();
        if (m_OzsMpNear)
        {
            m_OzsMpNear.Fit();
            OzsMpPlaceNear();
        }
    }

    override protected void OzsTicked()
    {
        super.OzsTicked();
        if (m_Shown != OZS_PAGE_MAP || !m_OzsMpMap)
            return;

        int now = GetGame().GetTime();
        if (now < m_OzsMpSettleUntil)
            OzsMpAim();

        OzsMpCursor();

        // The rest changes slowly: four times a second.
        if (now >= m_OzsMpSlow)
        {
            m_OzsMpSlow = now + 250;
            OzsMpRefresh();
            OzsMpScaleBar();
            OzsMpOffView();
        }
        // The list is asked again now and then: a box opens, a box goes.
        if (now - m_OzsMpAsked > 8000)
        {
            m_OzsMpAsked = now;
            OzsAskList(false);
        }
    }

    override protected bool OzsMouseDown(Widget w, int x, int y, int button)
    {
        if (m_OzsMpMap && w == m_OzsMpMap)
        {
            m_OzsMpDownX = x;
            m_OzsMpDownY = y;
            // A hand on the map ends the settling: the map is the admin's now.
            m_OzsMpSettleUntil = 0;
            return true;
        }
        return super.OzsMouseDown(w, x, y, button);
    }

    override protected bool OzsMouseUp(Widget w, int x, int y, int button)
    {
        if (!m_OzsMpMap || w != m_OzsMpMap)
            return super.OzsMouseUp(w, x, y, button);

        int downX = m_OzsMpDownX;
        int downY = m_OzsMpDownY;
        m_OzsMpDownX = -1;
        m_OzsMpDownY = -1;
        if (button != MouseState.LEFT || downX < 0)
            return true;
        // A pan of the map ends with an up too.
        int moved = Math.AbsInt(x - downX) + Math.AbsInt(y - downY);
        if (moved > OZS_MP_DRAG_PX)
            return true;

        string hit = OzsMpHit(x, y);
        if (hit != "")
            OzsMpPick(hit);
        return true;
    }

    override protected bool OzsClick(Widget w)
    {
        string n = w.GetName();
        if (n == "BtnOzsMapShow0" || n == "BtnOzsMapShow1" || n == "BtnOzsMapShow2" || n == "BtnOzsMapShow3")
        {
            string digit = n.Substring(n.Length() - 1, 1);
            int k = digit.ToInt();
            if (m_OzsMpOn[k] == 0)
                m_OzsMpOn[k] = 1;
            else
                m_OzsMpOn[k] = 0;
            m_OzsMpSig = "";
            OzsMpRefresh();
            return true;
        }
        if (n == "BtnOzsMapZoomIn")
        {
            OzsMpZoom(0.6);
            return true;
        }
        if (n == "BtnOzsMapZoomOut")
        {
            OzsMpZoom(1.6);
            return true;
        }
        if (n == "BtnOzsMapMe")
        {
            m_OzsMpAimMe = true;
            OzsMpSettle(1500);
            return true;
        }
        if (n == "BtnOzsMapTeleport")
        {
            OzsMpTeleport();
            return true;
        }
        if (n == "BtnOzsMapOpen")
        {
            OzsMpOpen();
            return true;
        }
        if (n == "BtnOzsMapList")
        {
            OzsMpToList();
            return true;
        }
        if (m_OzsMpNear)
        {
            int i = m_OzsMpNear.IndexOf(w);
            if (i != -1)
            {
                OzsMpPick(m_OzsMpNear.Key(i));
                return true;
            }
        }
        return super.OzsClick(w);
    }

    // ================================================== the map

    // The map is aimed anew for a while: the scale first, then the spot, the spot on
    // every tick (gui-layouts.md §28).
    protected void OzsMpSettle(int ms)
    {
        m_OzsMpSettleUntil = GetGame().GetTime() + ms;
        m_OzsMpNeedScale = true;
    }

    protected void OzsMpAim()
    {
        vector at;
        if (!OzsMpTarget(at))
            return;
        if (m_OzsMpNeedScale)
        {
            m_OzsMpMap.SetScale(m_OzsMpScale);
            m_OzsMpNeedScale = false;
        }
        m_OzsMpMap.SetMapPos(at);
    }

    // Where the map is aimed: the pick (when it has a mark and «на мені» was not asked),
    // else the admin.
    protected bool OzsMpTarget(out vector at)
    {
        at = "0 0 0";
        if (!m_OzsMpAimMe)
        {
            OZS_VppMapPin p = OzsMpPinOf(OzsMpKey());
            if (p)
            {
                at = p.pos;
                return true;
            }
        }
        return OzsMe(at);
    }

    protected void OzsMpZoom(float factor)
    {
        if (!m_OzsMpMap)
            return;
        m_OzsMpScale = m_OzsMpScale * factor;
        if (m_OzsMpScale < 0.02)
            m_OzsMpScale = 0.02;
        if (m_OzsMpScale > 1.0)
            m_OzsMpScale = 1.0;
        m_OzsMpMap.SetScale(m_OzsMpScale);
        m_OzsMpScaleText = "";
    }

    // The mark nearest to a screen spot within the pick radius; its key, else "".
    protected string OzsMpHit(int x, int y)
    {
        float best = OZS_MP_PICK_PX * OZ_VppFlex.Scale();
        string hit = "";
        for (int i = 0; i < m_OzsMpPins.Count(); i++)
        {
            OZS_VppMapPin p = m_OzsMpPins[i];
            if (!OzsMpVisible(p))
                continue;
            vector sp = m_OzsMpMap.MapToScreen(p.pos);
            float dx = sp[0] - x;
            float dy = sp[1] - y;
            float d = Math.Sqrt(dx * dx + dy * dy);
            if (d <= best)
            {
                best = d;
                hit = p.key;
            }
        }
        return hit;
    }

    // The coordinates under the mouse, while it is over the map.
    protected void OzsMpCursor()
    {
        int mx;
        int my;
        GetMousePos(mx, my);
        float px;
        float py;
        float pw;
        float ph;
        m_OzsMpMap.GetScreenPos(px, py);
        m_OzsMpMap.GetScreenSize(pw, ph);
        string text = m_OzsMpCursorText;
        if (mx >= px && mx <= px + pw && my >= py && my <= py + ph)
        {
            vector at = m_OzsMpMap.ScreenToMap(Vector(mx, my, 0));
            int ax = Math.Round(at[0]);
            int az = Math.Round(at[2]);
            string sx = ax.ToString();
            string sz = az.ToString();
            text = OZS_VppText.Fill("#STR_OZS_VPP_MP_CURSOR", sx, sz);
        }
        if (text != m_OzsMpCursorText)
        {
            m_OzsMpCursorText = text;
            OzsSet(m_OzsMapPane, "OzsMapCursor", text);
        }
    }

    // What the bar of the scale measures: a round number of metres near its length.
    protected void OzsMpScaleBar()
    {
        float px;
        float py;
        float pw;
        float ph;
        m_OzsMpMap.GetScreenPos(px, py);
        m_OzsMpMap.GetScreenSize(pw, ph);
        if (pw < 10)
            return;
        float cx = px + pw * 0.5;
        float cy = py + ph * 0.5;
        vector a = m_OzsMpMap.ScreenToMap(Vector(cx, cy, 0));
        vector b = m_OzsMpMap.ScreenToMap(Vector(cx + 100, cy, 0));
        float per100 = Math.AbsFloat(b[0] - a[0]);
        if (per100 <= 0)
            return;
        float bar = per100 / 100.0 * 53.0 * OZ_VppFlex.Scale();
        float nice = OzsMpNice(bar);
        string text;
        if (nice < 1000)
        {
            int whole = Math.Round(nice);
            string m = whole.ToString();
            text = OZS_VppText.Fill("#STR_OZS_VPP_U_M", m);
        }
        else
        {
            string km = OZS_VppText.Dec(nice / 1000.0);
            text = OZS_VppText.Fill("#STR_OZS_VPP_U_KM", km);
        }
        if (text != m_OzsMpScaleText)
        {
            m_OzsMpScaleText = text;
            OzsSet(m_OzsMapPane, "OzsMapScale", text);
        }
    }

    // 1, 2 or 5 times a power of ten, the nearest.
    protected float OzsMpNice(float v)
    {
        if (v < 1)
            return 1;
        float p = 1;
        while (p * 10 <= v)
            p = p * 10;
        float f = v / p;
        if (f < 1.5)
            return p;
        if (f < 3.5)
            return p * 2;
        if (f < 7.5)
            return p * 5;
        return p * 10;
    }

    // What lies outside the view: the three nearest to the admin, name and distance.
    protected void OzsMpOffView()
    {
        float px;
        float py;
        float pw;
        float ph;
        m_OzsMpMap.GetScreenPos(px, py);
        m_OzsMpMap.GetScreenSize(pw, ph);
        string text = "";
        if (pw >= 10)
        {
            vector me;
            bool have = OzsMe(me);
            array<int> outs = new array<int>();
            array<float> dist = new array<float>();
            int i;
            for (i = 0; i < m_OzsMpPins.Count(); i++)
            {
                OZS_VppMapPin p = m_OzsMpPins[i];
                if (!OzsMpVisible(p))
                    continue;
                vector sp = m_OzsMpMap.MapToScreen(p.pos);
                if (sp[0] >= px && sp[0] <= px + pw && sp[1] >= py && sp[1] <= py + ph)
                    continue;
                float d = 0;
                if (have)
                    d = OZS_VppText.Metres(me, p.pos);
                outs.Insert(i);
                dist.Insert(d);
            }
            // The three nearest, by picking the least three times.
            string joined = "";
            for (int pass = 0; pass < 3 && outs.Count() > 0; pass++)
            {
                int least = 0;
                for (int j = 1; j < outs.Count(); j++)
                {
                    float dj = dist[j];
                    float dl = dist[least];
                    if (dj < dl)
                        least = j;
                }
                OZS_VppMapPin q = m_OzsMpPins[outs[least]];
                string away = "—";
                if (have)
                    away = OZS_VppText.Away(me, q.pos);
                if (joined != "")
                    joined = joined + ", ";
                joined = joined + q.name + " · " + away;
                outs.Remove(least);
                dist.Remove(least);
            }
            if (joined != "")
                text = OZS_VppText.Fill("#STR_OZS_VPP_MP_OFF", joined);
        }
        if (text != m_OzsMpOffText)
        {
            m_OzsMpOffText = text;
            OzsSet(m_OzsMapPane, "OzsMapOff", text);
        }
    }

    // ================================================== the marks

    // The pick the map reads: a stash resolves to its locker.
    protected string OzsMpKey()
    {
        if (m_OzsPick == "")
            return "";
        OZS_VBox b = OzsFindBox(m_OzsPick);
        if (b && b.kind == "stash" && b.anchor != "")
            return "locker:" + b.anchor;
        return m_OzsPick;
    }

    protected OZS_VppMapPin OzsMpPinOf(string key)
    {
        if (key == "")
            return null;
        for (int i = 0; i < m_OzsMpPins.Count(); i++)
        {
            if (m_OzsMpPins[i].key == key)
                return m_OzsMpPins[i];
        }
        return null;
    }

    protected bool OzsMpVisible(OZS_VppMapPin p)
    {
        if (m_OzsMpOn[p.kind] != 0)
            return true;
        return p.key == OzsMpKey();
    }

    // The marks from the list, what the engine has and the admin's spot.
    protected void OzsMpBuildPins()
    {
        m_OzsMpPins.Clear();
        for (int c = 0; c < 4; c++)
            m_OzsMpCount[c] = 0;

        int i;
        for (i = 0; i < m_OzsList.boxes.Count() && m_OzsMpPins.Count() < OZS_MP_MAX_PINS; i++)
        {
            OZS_VBox b = m_OzsList.boxes[i];
            if (b.kind == "stash" || b.status == "removed")
                continue;
            OZS_VppLiveBox lb = OzsLiveBox(b.id);
            string where = b.pos;
            if (lb && lb.pos != "")
                where = lb.pos;
            vector at;
            if (!OZS_VppText.Spot(where, at))
                continue;
            OZS_VppMapPin p = new OZS_VppMapPin();
            p.key = b.id;
            p.id = b.id;
            p.name = OZS_VppText.Title(b);
            p.posText = where;
            p.pos = at;
            bool inWorld = false;
            if (lb)
                inWorld = true;
            p.here = inWorld;
            p.kind = 0;
            string watchers = OzsWatchers(b.id);
            if (watchers != "")
                p.kind = 2;
            else if (!lb && b.world == "no")
                p.kind = 3;
            m_OzsMpCount[p.kind] = m_OzsMpCount[p.kind] + 1;
            m_OzsMpPins.Insert(p);
        }

        int k;
        for (k = 0; k < m_OzsList.lockers.Count() && m_OzsMpPins.Count() < OZS_MP_MAX_PINS; k++)
        {
            OZS_VLocker l = m_OzsList.lockers[k];
            vector lat;
            if (!OZS_VppText.Spot(l.pos, lat))
                continue;
            OZS_VppMapPin lp = new OZS_VppMapPin();
            lp.key = "locker:" + l.anchor;
            lp.id = l.id;
            lp.anchor = l.anchor;
            lp.name = l.name;
            if (lp.name == "")
                lp.name = OZS_VppText.Fill("#STR_OZS_VPP_MP_LOCKER_NAME", l.anchor);
            lp.posText = l.pos;
            lp.pos = lat;
            lp.kind = 1;
            lp.here = false;
            for (int q = 0; q < m_OzsLive.lockers.Count(); q++)
            {
                if (m_OzsLive.lockers[q].key == l.anchor)
                {
                    lp.here = true;
                    lp.id = m_OzsLive.lockers[q].id;
                }
            }
            m_OzsMpCount[1] = m_OzsMpCount[1] + 1;
            m_OzsMpPins.Insert(lp);
        }
    }

    protected int OzsMpColour(int kind)
    {
        if (kind == 1)
            return OZS_VppText.Ink();
        if (kind == 2)
            return OZS_VppText.Accent();
        if (kind == 3)
            return OZS_VppText.Bad();
        return OZS_VppText.Ok();
    }

    // The marks drawn again when what they come from changed; the chips and the card
    // follow. Called from the tick and from the list's changes.
    protected void OzsMpRefresh()
    {
        if (!m_OzsMpMap)
            return;

        vector me;
        bool have = OzsMe(me);
        int mex = 0;
        int mez = 0;
        if (have)
        {
            mex = Math.Round(me[0] / 10);
            mez = Math.Round(me[2] / 10);
        }
        string on = "";
        for (int c = 0; c < 4; c++)
        {
            int flag = m_OzsMpOn[c];
            on = on + flag.ToString();
        }
        string key = OzsMpKey();
        string revText = m_OzsListRev.ToString();
        string mexText = mex.ToString();
        string mezText = mez.ToString();
        string sig = revText + "|" + on + "|" + key + "|" + mexText + "|" + mezText;
        if (sig == m_OzsMpSig)
            return;
        m_OzsMpSig = sig;

        OzsMpBuildPins();
        m_OzsMpMap.ClearUserMarks();
        for (int i = 0; i < m_OzsMpPins.Count(); i++)
        {
            OZS_VppMapPin p = m_OzsMpPins[i];
            if (!OzsMpVisible(p))
                continue;
            string text = "";
            if (p.key == key)
                text = p.name;
            string icon = OZS_MP_ICON_BOX;
            if (p.kind == 1)
                icon = OZS_MP_ICON_LOCKER;
            int colour = OzsMpColour(p.kind);
            m_OzsMpMap.AddUserMark(p.pos, text, colour, icon);
        }
        if (have)
        {
            string you = Widget.TranslateString("#STR_OZS_VPP_LEG_YOU");
            int mine = ARGB(255, 95, 179, 255);
            m_OzsMpMap.AddUserMark(me, you, mine, OZS_MP_ICON_ME);
        }

        OzsMpChips();
        OzsMpCard();
        OzsMpNearRebuild();
        m_OzsMpOffText = "";
    }

    // ================================================== the chips

    protected void OzsMpChips()
    {
        array<string> keys = {"#STR_OZS_VPP_MP_CHIP_BOXES", "#STR_OZS_VPP_MP_CHIP_LOCKERS", "#STR_OZS_VPP_MP_CHIP_OPEN", "#STR_OZS_VPP_MP_CHIP_ABSENT"};
        for (int c = 0; c < 4; c++)
        {
            string digit = c.ToString();
            string n = m_OzsMpCount[c].ToString();
            string label = OZS_VppText.Fill(keys[c], n);
            int ink = OZS_VppText.Muted();
            int ground = OZS_VppText.Panel();
            int edge = OZS_VppText.Edge();
            if (m_OzsMpOn[c] != 0)
            {
                ink = OZS_VppText.Ink();
                ground = OZS_VppText.Picked();
                edge = OZS_VppText.Picked();
            }
            Widget btn = OzsW(m_OzsMapPane, "BtnOzsMapShow" + digit);
            OZ_VppFlex.Paint(btn, "BtnOzsMapShow" + digit + "Bg", ground);
            OZ_VppFlex.Paint(btn, "BtnOzsMapShow" + digit + "Edge", edge);
            OzsSetColor(m_OzsMapPane, "BtnOzsMapShowText" + digit, label, ink);
        }
    }

    // ================================================== the card

    protected void OzsMpBtnText(string button, string text)
    {
        Widget b = OzsW(m_OzsMapPane, button);
        if (!b)
            return;
        Widget c = b.GetChildren();
        while (c)
        {
            TextWidget t = TextWidget.Cast(c);
            if (t)
            {
                t.SetText(OZS_VppText.Tr(text));
                return;
            }
            c = c.GetSibling();
        }
    }

    protected void OzsMpCardEmpty()
    {
        OzsSet(m_OzsMapPane, "OzsMapHead", "#STR_OZS_VPP_MP_NONE");
        OzsShowW(m_OzsMapPane, "OzsMapChip", false);
        OzsSet(m_OzsMapPane, "OzsMapState", "");
        OzsSet(m_OzsMapPane, "OzsMapFact0", "");
        OzsSet(m_OzsMapPane, "OzsMapFact1", "");
        OzsSet(m_OzsMapPane, "OzsMapFact2", "");
        OzsSet(m_OzsMapPane, "OzsMapPos", "");
        OzsShowW(m_OzsMapPane, "BtnOzsMapTeleport", false);
        OzsShowW(m_OzsMapPane, "BtnOzsMapOpen", false);
        OzsShowW(m_OzsMapPane, "BtnOzsMapList", false);
    }

    protected string OzsMpPlaced(string byName, string by, string at, string place)
    {
        string who = byName;
        if (who == "")
            who = by;
        if (who == "")
            who = "—";
        string day = OZS_VppText.Day(at);
        string text = OZS_VppText.Fill("#STR_OZS_VPP_MP_F_PLACED", who, day);
        if (place != "")
            text = text + " · " + place;
        return text;
    }

    protected string OzsMpSeen(string seen, string posText)
    {
        string stamp = OZS_VppText.Stamp(seen);
        string away = OzsAway(posText);
        if (away == "—")
            return OZS_VppText.Fill("#STR_OZS_VPP_MP_F_SEEN", stamp);
        return OZS_VppText.Fill("#STR_OZS_VPP_MP_F_SEEN_AWAY", stamp, away);
    }

    // The side card of the pick.
    protected void OzsMpCard()
    {
        OZS_VppMapPin p = OzsMpPinOf(OzsMpKey());
        if (!p)
        {
            OzsMpCardEmpty();
            return;
        }

        OzsShowW(m_OzsMapPane, "OzsMapChip", true);
        OzsShowW(m_OzsMapPane, "BtnOzsMapTeleport", true);
        OzsShowW(m_OzsMapPane, "BtnOzsMapOpen", true);
        OzsShowW(m_OzsMapPane, "BtnOzsMapList", true);
        OzsSet(m_OzsMapPane, "OzsMapHead", p.name);

        string chip = "";
        string state = "";
        int stateColour = OZS_VppText.Ok();
        string f0 = "";
        string f1 = "";
        string f2 = "";
        string tp = "#STR_OZS_VPP_TELEPORT_BOX";
        string open = "#STR_OZS_VPP_OPEN_BOX";

        if (p.kind == 1)
        {
            OZS_VLocker l = OzsFindLocker(p.anchor);
            chip = OZS_VppText.Fill("#STR_OZS_VPP_MP_LOCKER_CHIP", p.anchor);
            state = "#STR_OZS_VPP_ST_IN_WORLD";
            tp = "#STR_OZS_VPP_TELEPORT_LOCKER";
            open = "#STR_OZS_VPP_MP_OPEN_LOCKER";
            if (l)
            {
                int stashes = l.stashes.Count();
                int items = 0;
                for (int s = 0; s < stashes; s++)
                    items = items + l.stashes[s].items;
                string ns = OZS_VppText.Count(stashes, "STR_OZS_VPP_N_STASHES");
                string ni = OZS_VppText.Count(items, "STR_OZS_VPP_N_ITEMS");
                f0 = ns + " · " + ni;
                f1 = OzsMpPlaced(l.byName, l.by, l.at, l.place);
                f2 = OzsMpSeen(l.seen, p.posText);
                if (l.world == "no" && !p.here)
                {
                    state = "#STR_OZS_VPP_ST_ABSENT";
                    stateColour = OZS_VppText.Bad();
                }
            }
        }
        else
        {
            OZS_VBox b = OzsFindBox(p.id);
            string tag = OZS_VppText.Tag(p.id);
            string cls = "";
            if (b)
                cls = b.cls;
            chip = OZS_VppText.SizeName(cls) + " · " + tag;
            if (b)
            {
                string cnt = OZS_VppText.Count(b.items, "STR_OZS_VPP_N_ITEMS");
                string ver = b.ver.ToString();
                f0 = OZS_VppText.Fill("#STR_OZS_VPP_MP_F_ITEMS_VER", cnt, ver);
                f1 = OzsMpPlaced(b.byName, b.by, b.at, b.place);
                f2 = OzsMpSeen(b.seen, p.posText);
                if (p.kind == 0)
                    state = "#STR_OZS_VPP_MP_ST_CLOSED";
                if (p.kind == 2)
                {
                    state = "#STR_OZS_VPP_ST_OPEN";
                    stateColour = OZS_VppText.Accent();
                    string names = OzsWatchers(p.id);
                    f1 = OZS_VppText.Fill("#STR_OZS_VPP_WATCHING", names);
                    f2 = OzsMpSeen(b.seen, p.posText);
                }
                if (p.kind == 3)
                {
                    state = "#STR_OZS_VPP_ST_ABSENT";
                    stateColour = OZS_VppText.Bad();
                    tp = "#STR_OZS_VPP_TELEPORT_WAS";
                    open = "#STR_OZS_VPP_MP_OPEN_RESCUE";
                    f0 = OZS_VppText.Fill("#STR_OZS_VPP_MP_F_GONE", OZS_VppText.Stamp(b.seen));
                    f1 = OZS_VppText.Fill("#STR_OZS_VPP_MP_F_LAST_SPOT", cnt);
                    f2 = OzsMpPlaced(b.byName, b.by, b.at, b.place);
                }
            }
        }

        OzsSet(m_OzsMapPane, "OzsMapChipText", chip);
        OzsSetColor(m_OzsMapPane, "OzsMapState", state, stateColour);
        OzsSet(m_OzsMapPane, "OzsMapFact0", f0);
        OzsSet(m_OzsMapPane, "OzsMapFact1", f1);
        OzsSet(m_OzsMapPane, "OzsMapFact2", f2);
        OzsSet(m_OzsMapPane, "OzsMapPos", OZS_VppText.Pos(p.posText));
        OzsMpBtnText("BtnOzsMapTeleport", tp);
        OzsMpBtnText("BtnOzsMapOpen", open);
    }

    // ================================================== the near list

    protected void OzsMpNearRebuild()
    {
        if (!m_OzsMpNear)
            return;
        m_OzsMpNear.Clear();
        OZS_VppMapPin centre = OzsMpPinOf(OzsMpKey());
        if (!centre)
            return;

        array<int> idx = new array<int>();
        array<float> dist = new array<float>();
        int i;
        for (i = 0; i < m_OzsMpPins.Count(); i++)
        {
            OZS_VppMapPin p = m_OzsMpPins[i];
            if (p.key == centre.key || !OzsMpVisible(p))
                continue;
            float d = OZS_VppText.Metres(centre.pos, p.pos);
            if (d > OZS_MP_NEAR_M)
                continue;
            idx.Insert(i);
            dist.Insert(d);
        }
        // The three nearest, the nearest first.
        for (int pass = 0; pass < 3 && idx.Count() > 0; pass++)
        {
            int least = 0;
            for (int j = 1; j < idx.Count(); j++)
            {
                float dj = dist[j];
                float dl = dist[least];
                if (dj < dl)
                    least = j;
            }
            OZS_VppMapPin q = m_OzsMpPins[idx[least]];
            Widget row = m_OzsMpNear.Add(q.key);
            if (row)
            {
                OzsSet(row, "MapNearName", q.name);
                int whole = Math.Round(dist[least]);
                string m = whole.ToString();
                OzsSet(row, "MapNearAway", OZS_VppText.Fill("#STR_OZS_VPP_U_M", m));
                ImageWidget dot = ImageWidget.Cast(row.FindAnyWidget("MapNearDot"));
                if (dot)
                    dot.SetColor(OzsMpColour(q.kind));
            }
            idx.Remove(least);
            dist.Remove(least);
        }
        m_OzsMpNear.Fit();
        OzsMpPlaceNear();
    }

    // The rows of a plain frame stand one under another, 4 units apart.
    protected void OzsMpPlaceNear()
    {
        float s = OZ_VppFlex.Scale();
        float step = m_OzsMpNear.RowHeight() + 4 * s;
        for (int i = 0; i < m_OzsMpNear.Count(); i++)
        {
            Widget row = m_OzsMpNear.Row(i);
            if (row)
                row.SetPos(0, i * step);
        }
    }

    // ================================================== the actions

    protected void OzsMpPick(string key)
    {
        m_OzsPick = key;
        m_OzsMpSig = "";
        OzsMpRefresh();
    }

    protected void OzsMpTeleport()
    {
        OZS_VppMapPin p = OzsMpPinOf(OzsMpKey());
        if (!p)
            return;
        string id = p.id;
        // A box the engine lacks has no id to go to: the spot is where it stood.
        if (p.kind == 3 || (p.kind == 1 && !p.here))
            id = "";
        OzsTeleport(id, p.posText);
    }

    protected void OzsMpOpen()
    {
        OZS_VppMapPin p = OzsMpPinOf(OzsMpKey());
        if (!p)
            return;
        if (p.kind == 1)
        {
            m_OzsPick = p.key;
            ShowPane(OZS_PAGE_BOXES);
            return;
        }
        m_OzsPick = p.key;
        OzsOpenBox(p.id);
    }

    protected void OzsMpToList()
    {
        OZS_VppMapPin p = OzsMpPinOf(OzsMpKey());
        if (p)
            m_OzsPick = p.key;
        ShowPane(OZS_PAGE_BOXES);
    }
}

#endif
#endif
#endif
