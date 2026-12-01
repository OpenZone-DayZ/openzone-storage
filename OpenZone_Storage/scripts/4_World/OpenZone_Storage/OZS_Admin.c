// The storage module of the OpenZone window in VPP: the admin section "storage"
// (design docs/specs/2026-12-01-openzone-storage-vpp-design.md, §7).
//
// The window's pages ask here. What lives in SQL is asked of the bridge -- its
// route v1/storage/vpp runs the very ops of the site, so the site, the CLI and the
// window cannot disagree -- and answered later, when the bridge has spoken (DEFER).
// What lives in the world is done here and answered at once: the live commands,
// teleport, moving a box, kits, a new box for a lost box's cargo, who is online,
// the facts of this server.
//
// NO RIGHTS ARE CHECKED HERE. The core's dispatcher let only admins through
// (OZ_Perm.IsAdmin), before any op is read; a second check would be a second place
// where the rule can be forgotten.

// What a page sends. The root is made here, not by the serializer: a field the
// letter does not carry keeps its empty default instead of whatever lies in memory.
class OZS_VppAsk
{
    string id;
    string pos;
    string kit;
    string to;
    string from;
    string cls;
    string tag;
}

class OZS_VppRefusal
{
    bool ok;
    string op;
    string tag;
    string code;
    string why;
    string a1;
    string a2;
    string a3;
}

class OZS_VppLiveBox
{
    string id;
    string pos;
    string state;
    ref array<string> watchers;

    void OZS_VppLiveBox()
    {
        watchers = new array<string>();
    }
}

class OZS_VppLiveLocker
{
    string id;
    string key;
    string pos;
}

class OZS_VppLiveStash
{
    string id;
    ref array<string> watchers;

    void OZS_VppLiveStash()
    {
        watchers = new array<string>();
    }
}

class OZS_VppLive
{
    bool ok;
    string op;
    string tag;
    ref array<ref OZS_VppLiveBox> boxes;
    ref array<ref OZS_VppLiveLocker> lockers;
    ref array<ref OZS_VppLiveStash> stashes;

    void OZS_VppLive()
    {
        boxes = new array<ref OZS_VppLiveBox>();
        lockers = new array<ref OZS_VppLiveLocker>();
        stashes = new array<ref OZS_VppLiveStash>();
    }
}

class OZS_VppReport
{
    bool ok;
    string op;
    string tag;
    string id;
    string state;
    int stored;
    string pos;
    bool session;
    ref array<string> watchers;

    void OZS_VppReport()
    {
        watchers = new array<string>();
    }
}

// What a write done here answers: the fields that op fills, the rest empty.
class OZS_VppDone
{
    bool ok;
    string op;
    string tag;
    string id;
    string pos;
    int watchers;
    string kit;
    string where;
    string who;
}

class OZS_VppPlayer
{
    string uid;
    string name;
    string pos;
}

class OZS_VppOnline
{
    bool ok;
    string op;
    string tag;
    ref array<ref OZS_VppPlayer> players;

    void OZS_VppOnline()
    {
        players = new array<ref OZS_VppPlayer>();
    }
}

// This server's own facts, and the settings it runs with (read at its start).
class OZS_VppFacts
{
    bool ok;
    string op;
    string tag;
    int boxes;
    int lockers;
    int sessions;
    int watchers;
    bool boot;
    bool bridge;
    int OpenFrameBudgetMs;
    int OpenItemsPerSecond;
    int FakePingMs;
    bool WaitForRecord;
    int ProxyRowsPerMessage;
    int ProxyMessagesPerFrame;
    int ProxyIdleSeconds;
    int ReleaseDeletesPerFrame;
    bool DebugLog;
    int SwitchOffWaitMs;
}

// The few things every op of the section needs.
class OZS_Vpp
{
    // The admin as the bridge's journal names him: the site tells the window's lines
    // by the tail.
    static string AdminName(PlayerIdentity who)
    {
        if (!who)
            return "VPP";
        return who.GetName() + OZS_VppOp.ADMIN_TAIL;
    }

    // A string inside a JSON string: the backslash and the quote escaped.
    static string Esc(string s)
    {
        string t = s;
        t.Replace("\\", "\\\\");
        t.Replace("\"", "\\\"");
        return t;
    }

    // The page's letter for the bridge, with the op and the admin put in LAST: a key
    // that comes twice is read at its last place, so a page cannot sign for another
    // admin. A letter that is not an object travels as an empty one.
    static string Letter(string op, string json, string admin)
    {
        string body = json;
        body.TrimInPlace();
        int bodyLen = body.Length();
        bool isObject = false;
        if (bodyLen >= 2)
        {
            string first = body.Substring(0, 1);
            string last = body.Substring(bodyLen - 1, 1);
            isObject = first == "{" && last == "}";
        }
        if (!isObject)
            body = "{}";
        string head = body.Substring(0, body.Length() - 1);
        head.TrimInPlace();
        string sep = ",";
        if (head == "{")
            sep = "";
        string adminEsc = Esc(admin);
        string opEsc = Esc(op);
        string tail = "\"admin\":\"" + adminEsc + "\",\"op\":\"" + opEsc + "\"}";
        return head + sep + tail;
    }

    // The bridge puts `ok` first in every answer (storage-vpp.js).
    static bool IsOk(string json)
    {
        int at = json.IndexOf("\"ok\":true");
        return at >= 0 && at < 8;
    }

    // The refusal's code, read off the text: parsing a whole list to learn that it
    // was refused would cost the server the list.
    static string CodeOf(string json)
    {
        string mark = "\"code\":\"";
        int at = json.IndexOf(mark);
        if (at < 0)
            return "other";
        int from = at + mark.Length();
        int end = json.IndexOfFrom(from, "\"");
        if (end <= from)
            return "other";
        return json.Substring(from, end - from);
    }

    static PlayerBase PlayerOf(PlayerIdentity who)
    {
        if (!who)
            return null;
        return PlayerBase.Cast(who.GetPlayer());
    }

    static PlayerBase PlayerByUid(string uid)
    {
        array<Man> all = new array<Man>();
        GetGame().GetPlayers(all);
        for (int i = 0; i < all.Count(); i++)
        {
            PlayerBase pb = PlayerBase.Cast(all.Get(i));
            if (!pb || !pb.GetIdentity())
                continue;
            if (pb.GetIdentity().GetPlainId() == uid)
                return pb;
        }
        return null;
    }

    // A spot `away` metres off a thing along its own forward direction, one metre
    // above the higher of its base and the ground there: a teleport below a surface
    // drops the character through the world (stand, 2026-09-30), from above he lands.
    static vector Beside(EntityAI e, float away)
    {
        vector p = e.GetPosition();
        vector dir = e.GetDirection();
        dir[1] = 0;
        if (dir.Length() < 0.01)
            dir = "0 0 1";
        dir.Normalize();
        vector spot = p + dir * away;
        float ground = GetGame().SurfaceY(spot[0], spot[2]);
        spot[1] = Math.Max(p[1], ground) + 1.0;
        return spot;
    }

    // A spot in front of a player, on the ground he stands on.
    static vector InFront(PlayerBase pb, float away)
    {
        vector p = pb.GetPosition();
        vector dir = pb.GetDirection();
        dir[1] = 0;
        if (dir.Length() < 0.01)
            dir = "0 0 1";
        dir.Normalize();
        vector spot = p + dir * away;
        spot[1] = p[1];
        return spot;
    }

    static string Refuse(string op, string tag, string code)
    {
        OZS_VppRefusal r = new OZS_VppRefusal();
        r.ok = false;
        r.op = op;
        r.tag = tag;
        r.code = code;
        string out_json;
        string err;
        JsonFileLoader<OZS_VppRefusal>.MakeData(r, out_json, err, false);
        return out_json;
    }
}

// The bridge's answer to a relayed op, sent on to the admin who asked. He is found
// again by his id: while the letter was away he may have left, and a stale identity
// must not be acted on.
class OZS_VppReply : OZ_BridgeReply
{
    protected string m_Uid;
    protected string m_Op;

    void OZS_VppReply(string uid, string op)
    {
        m_Uid = uid;
        m_Op = op;
    }

    override void OnBody(string json)
    {
        PlayerIdentity to = OZ_Link.Online(m_Uid);
        if (!to)
            return;
        if (OZS_Vpp.IsOk(json))
        {
            if (!OZS_VppOp.IsRead(m_Op))
                OZ_Log.Info("storage vpp: " + m_Uid + " " + m_Op + ": ok");
            OZ_Rpc.AdminRespond(to, OZS_VppOp.SECTION, m_Op, true, json, "");
            return;
        }
        string code = OZS_Vpp.CodeOf(json);
        OZ_Log.Info("storage vpp: " + m_Uid + " " + m_Op + ": refused, " + code);
        OZ_Rpc.AdminRespond(to, OZS_VppOp.SECTION, m_Op, false, json, OZS_VppOp.ErrorKey(code));
    }

    override void OnFail(int code)
    {
        PlayerIdentity to = OZ_Link.Online(m_Uid);
        if (to)
            OZ_Rpc.AdminRespond(to, OZS_VppOp.SECTION, m_Op, false, "", "STR_OZS_VPP_E_NO_BRIDGE");
    }
}

class OZS_AdminSection : OZ_AdminSection
{
    override bool IsRead(string op)
    {
        return OZS_VppOp.IsRead(op);
    }

    override string Handle(string op, string json, PlayerIdentity sender, out bool ok, out string error)
    {
        ok = false;
        error = "STR_OZ_ERR_UNKNOWN_OP";
        if (!sender)
            return "";

        OZS_VppAsk a = new OZS_VppAsk();
        string perr;
        string body = json;
        body.TrimInPlace();
        if (body != "" && body != "{}")
        {
            if (!JsonFileLoader<OZS_VppAsk>.LoadData(body, a, perr))
            {
                error = "STR_OZS_VPP_E_BAD_ARGS";
                return OZS_Vpp.Refuse(op, "", "bad_args");
            }
        }

        if (OZS_VppOp.IsRelayed(op))
            return Relay(op, body, sender, error);

        if (op == OZS_VppOp.LIVE)
            return Live(a, ok, error);
        if (op == OZS_VppOp.REPORT)
            return Report(a, sender, ok, error);
        if (op == OZS_VppOp.CLOSE)
            return CloseNow(a, sender, ok, error);
        if (op == OZS_VppOp.REMOVE)
            return RemoveNow(a, sender, ok, error);
        if (op == OZS_VppOp.TELEPORT)
            return Teleport(a, sender, ok, error);
        if (op == OZS_VppOp.MOVEHERE)
            return MoveHere(a, sender, ok, error);
        if (op == OZS_VppOp.KIT)
            return GiveKit(a, sender, ok, error);
        if (op == OZS_VppOp.PLACENEW)
            return PlaceNew(a, sender, ok, error);
        if (op == OZS_VppOp.ONLINE)
            return Online(a, ok, error);
        if (op == OZS_VppOp.FACTS)
            return Facts(a, ok, error);
        return "";
    }

    // ---------------------------------------------------------------- the bridge

    protected string Relay(string op, string body, PlayerIdentity sender, out string error)
    {
        // The bridge is down: say so now rather than at the window's timeout.
        if (!OZ_BridgeClient.Alive())
        {
            error = "STR_OZS_VPP_E_NO_BRIDGE";
            return "";
        }
        string letter = OZS_Vpp.Letter(op, body, OZS_Vpp.AdminName(sender));
        OZ_BridgeClient.Call(OZS_VppOp.ROUTE, letter, new OZS_VppReply(sender.GetPlainId(), op));
        error = OZ_Const.DEFER;
        return "";
    }

    // A refusal of an op done here: the key for the window's journal, the code in
    // the body for the page.
    protected string No(string op, OZS_VppAsk a, string code, out string error)
    {
        error = OZS_VppOp.ErrorKey(code);
        return OZS_Vpp.Refuse(op, a.tag, code);
    }

    protected string Done(OZS_VppDone d, out bool ok, out string error)
    {
        d.ok = true;
        ok = true;
        error = "";
        string out_json;
        string err;
        JsonFileLoader<OZS_VppDone>.MakeData(d, out_json, err, false);
        return out_json;
    }

    // The names of whoever has a session's box on screen now.
    protected void WatcherNames(OZS_Session s, array<string> names)
    {
        if (!s)
            return;
        for (int i = 0; i < s.m_Watchers.Count(); i++)
        {
            OZS_Watcher w = s.m_Watchers.Get(i);
            if (w)
                names.Insert(w.Name());
        }
    }

    // ---------------------------------------------------------------- reads

    // What the engine has right now: every box with its state and who is in it,
    // every locker, every stash with a session. The list asks for it beside the
    // bridge's record, which knows only what the last boot and the last turn said.
    protected string Live(OZS_VppAsk a, out bool ok, out string error)
    {
        OZS_VppLive r = new OZS_VppLive();
        r.ok = true;
        r.op = OZS_VppOp.LIVE;
        r.tag = a.tag;
        OZS_Controller c = OZS_Controller.Get();
        array<OZ_StorageBox> boxes = c.Boxes();
        int i;
        for (i = 0; i < boxes.Count(); i++)
        {
            OZ_StorageBox box = boxes.Get(i);
            if (!box)
                continue;
            OZS_VppLiveBox lb = new OZS_VppLiveBox();
            lb.id = box.OZS_GetId();
            vector bp = box.GetPosition();
            lb.pos = bp.ToString(false);
            lb.state = OZS_Const.StateName(box.OZS_GetState());
            WatcherNames(OZS_Proxies.Get().Find(lb.id), lb.watchers);
            r.boxes.Insert(lb);
        }
        array<OZ_StashAnchor> anchors = c.Anchors();
        for (i = 0; i < anchors.Count(); i++)
        {
            OZ_StashAnchor an = anchors.Get(i);
            if (!an)
                continue;
            OZS_VppLiveLocker ll = new OZS_VppLiveLocker();
            ll.id = an.OZS_GetId();
            ll.key = an.OZS_AnchorKey();
            vector ap = an.GetPosition();
            ll.pos = ap.ToString(false);
            r.lockers.Insert(ll);
        }
        array<ref OZS_Session> sessions = OZS_Proxies.Get().Sessions();
        for (i = 0; i < sessions.Count(); i++)
        {
            OZS_Session s = sessions.Get(i);
            if (!s || s.m_Id.IndexOf("s_") != 0)
                continue;
            OZS_VppLiveStash ls = new OZS_VppLiveStash();
            ls.id = s.m_Id;
            WatcherNames(s, ls.watchers);
            r.stashes.Insert(ls);
        }
        ok = true;
        error = "";
        string out_json;
        string err;
        JsonFileLoader<OZS_VppLive>.MakeData(r, out_json, err, false);
        return out_json;
    }

    protected string Online(OZS_VppAsk a, out bool ok, out string error)
    {
        OZS_VppOnline r = new OZS_VppOnline();
        r.ok = true;
        r.op = OZS_VppOp.ONLINE;
        r.tag = a.tag;
        array<Man> all = new array<Man>();
        GetGame().GetPlayers(all);
        for (int i = 0; i < all.Count(); i++)
        {
            PlayerBase pb = PlayerBase.Cast(all.Get(i));
            if (!pb || !pb.GetIdentity())
                continue;
            OZS_VppPlayer p = new OZS_VppPlayer();
            p.uid = pb.GetIdentity().GetPlainId();
            p.name = pb.GetIdentity().GetName();
            vector at = pb.GetPosition();
            p.pos = at.ToString(false);
            r.players.Insert(p);
        }
        ok = true;
        error = "";
        string out_json;
        string err;
        JsonFileLoader<OZS_VppOnline>.MakeData(r, out_json, err, false);
        return out_json;
    }

    protected string Facts(OZS_VppAsk a, out bool ok, out string error)
    {
        OZS_VppFacts r = new OZS_VppFacts();
        r.ok = true;
        r.op = OZS_VppOp.FACTS;
        r.tag = a.tag;
        OZS_Controller c = OZS_Controller.Get();
        r.boxes = c.BoxCount();
        r.lockers = c.Anchors().Count();
        array<ref OZS_Session> sessions = OZS_Proxies.Get().Sessions();
        int watching = 0;
        for (int i = 0; i < sessions.Count(); i++)
        {
            OZS_Session one = sessions.Get(i);
            if (one)
                watching = watching + one.m_Watchers.Count();
        }
        r.sessions = sessions.Count();
        r.watchers = watching;
        r.boot = c.BootDone();
        r.bridge = OZ_BridgeClient.Alive();
        OZS_Settings st = OZS_Settings.Get();
        r.OpenFrameBudgetMs = st.OpenFrameBudgetMs;
        r.OpenItemsPerSecond = st.OpenItemsPerSecond;
        r.FakePingMs = st.FakePingMs;
        r.WaitForRecord = st.WaitForRecord;
        r.ProxyRowsPerMessage = st.ProxyRowsPerMessage;
        r.ProxyMessagesPerFrame = st.ProxyMessagesPerFrame;
        r.ProxyIdleSeconds = st.ProxyIdleSeconds;
        r.ReleaseDeletesPerFrame = st.ReleaseDeletesPerFrame;
        r.DebugLog = st.DebugLog;
        r.SwitchOffWaitMs = st.SwitchOffWaitMs;
        ok = true;
        error = "";
        string out_json;
        string err;
        JsonFileLoader<OZS_VppFacts>.MakeData(r, out_json, err, false);
        return out_json;
    }

    // ---------------------------------------------------------------- live commands

    protected string Report(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        OZ_StorageBox box = OZS_Controller.Get().FindById(a.id);
        OZS_Session s = OZS_Proxies.Get().Find(a.id);
        if (!box && !s)
            return No(OZS_VppOp.REPORT, a, "no_box", error);
        OZS_VppReport r = new OZS_VppReport();
        r.ok = true;
        r.op = OZS_VppOp.REPORT;
        r.tag = a.tag;
        r.id = a.id;
        if (box)
        {
            r.state = OZS_Const.StateName(box.OZS_GetState());
            r.stored = box.OZS_GetStoredCount();
            vector bp = box.GetPosition();
            r.pos = bp.ToString(false);
        }
        bool running = s != null;
        r.session = running;
        WatcherNames(s, r.watchers);
        // Every value a local of its own: two calls of one function in one argument
        // list hand the first argument the second call's value (dayz-modding).
        string storedText = r.stored.ToString();
        int seeing = r.watchers.Count();
        string seeingText = seeing.ToString();
        string note = r.state + " stored " + storedText + " watchers " + seeingText;
        string uid = sender.GetPlainId();
        string name = sender.GetName();
        string admin = OZS_Vpp.AdminName(sender);
        OZS_Audit.Admin("admin_report", a.id, uid, name, admin, "", note);
        ok = true;
        error = "";
        string out_json;
        string err;
        JsonFileLoader<OZS_VppReport>.MakeData(r, out_json, err, false);
        return out_json;
    }

    protected string CloseNow(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        OZS_Session s = OZS_Proxies.Get().Find(a.id);
        if (!s)
            return No(OZS_VppOp.CLOSE, a, "nothing_to_close", error);
        int inIt = s.m_Watchers.Count();
        string uid = sender.GetPlainId();
        string name = sender.GetName();
        string admin = OZS_Vpp.AdminName(sender);
        string note = inIt.ToString() + " watcher(s) sent away";
        s.Close("admin " + admin);
        OZ_Log.Info("storage vpp: " + uid + " closed " + a.id + ", " + note);
        OZS_Audit.Admin("admin_close", a.id, uid, name, admin, "", note);
        OZS_VppDone d = new OZS_VppDone();
        d.op = OZS_VppOp.CLOSE;
        d.tag = a.tag;
        d.id = a.id;
        d.watchers = inIt;
        return Done(d, ok, error);
    }

    // A closed box nobody is in leaves the world; its record stays in the bridge and
    // the box's own removal event marks it removed there.
    protected string RemoveNow(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        OZ_StorageBox box = OZS_Controller.Get().FindById(a.id);
        if (!box)
            return No(OZS_VppOp.REMOVE, a, "no_box", error);
        if (OZS_Proxies.Get().Find(a.id))
            return No(OZS_VppOp.REMOVE, a, "in_use", error);
        if (box.OZS_GetState() != OZS_Const.STATE_CLOSED)
            return No(OZS_VppOp.REMOVE, a, "not_closed", error);
        vector bp = box.GetPosition();
        string spot = bp.ToString(false);
        string uid = sender.GetPlainId();
        string name = sender.GetName();
        string admin = OZS_Vpp.AdminName(sender);
        string type = box.GetType();
        OZ_Log.Info("storage vpp: " + uid + " removed " + a.id + " at " + spot);
        OZS_Audit.Admin("admin_remove", a.id, uid, name, admin, type, "removed from the world at " + spot);
        GetGame().ObjectDelete(box);
        OZS_VppDone d = new OZS_VppDone();
        d.op = OZS_VppOp.REMOVE;
        d.tag = a.tag;
        d.id = a.id;
        d.pos = spot;
        return Done(d, ok, error);
    }

    // ---------------------------------------------------------------- the world

    // Next to a box or a locker the server has, else to the spot the page names (where
    // an absent box last stood).
    protected string Teleport(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        PlayerBase me = OZS_Vpp.PlayerOf(sender);
        if (!me)
            return No(OZS_VppOp.TELEPORT, a, "no_player", error);
        vector spot;
        bool found = false;
        OZS_Controller c = OZS_Controller.Get();
        OZ_StorageBox box = c.FindById(a.id);
        if (box)
        {
            spot = OZS_Vpp.Beside(box, 1.5);
            found = true;
        }
        else
        {
            OZ_StashAnchor locker = c.FindAnchorById(a.id);
            if (locker)
            {
                spot = OZS_Vpp.Beside(locker, 1.5);
                found = true;
            }
        }
        if (!found && a.pos != "")
        {
            vector p = a.pos.ToVector();
            if (p[0] != 0 || p[2] != 0)
            {
                spot = p;
                spot[1] = Math.Max(p[1], GetGame().SurfaceY(p[0], p[2])) + 1.0;
                found = true;
            }
        }
        if (!found)
            return No(OZS_VppOp.TELEPORT, a, "no_spot", error);
        me.SetPosition(spot);
        OZ_Log.Info("storage vpp: " + sender.GetPlainId() + " teleported to " + spot.ToString(false));
        OZS_VppDone d = new OZS_VppDone();
        d.op = OZS_VppOp.TELEPORT;
        d.tag = a.tag;
        d.id = a.id;
        d.pos = spot.ToString(false);
        return Done(d, ok, error);
    }

    // A closed box nobody is in, put down in front of the admin and turned as he
    // stands. The bridge learns the spot from the admin_moved event.
    protected string MoveHere(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        PlayerBase me = OZS_Vpp.PlayerOf(sender);
        if (!me)
            return No(OZS_VppOp.MOVEHERE, a, "no_player", error);
        OZ_StorageBox box = OZS_Controller.Get().FindById(a.id);
        if (!box)
            return No(OZS_VppOp.MOVEHERE, a, "no_box", error);
        if (box.OZS_GetState() != OZS_Const.STATE_CLOSED || OZS_Proxies.Get().Find(a.id))
            return No(OZS_VppOp.MOVEHERE, a, "in_use", error);
        vector at = OZS_Vpp.InFront(me, 1.2);
        vector turn = me.GetOrientation();
        vector was = box.GetPosition();
        box.SetPosition(at);
        box.SetOrientation(Vector(turn[0], 0, 0));
        box.SetLifetime(OZS_Const.BOX_LIFETIME);
        vector now = box.GetPosition();
        string spot = now.ToString(false);
        string wasText = was.ToString(false);
        string uid = sender.GetPlainId();
        string name = sender.GetName();
        string admin = OZS_Vpp.AdminName(sender);
        string type = box.GetType();
        OZ_Log.Info("storage vpp: " + uid + " moved " + a.id + " from " + wasText + " to " + spot);
        OZS_Audit.Admin("admin_moved", a.id, uid, name, admin, type, spot);
        OZS_VppDone d = new OZS_VppDone();
        d.op = OZS_VppOp.MOVEHERE;
        d.tag = a.tag;
        d.id = a.id;
        d.pos = spot;
        return Done(d, ok, error);
    }

    // One of the five kits: to the admin or to an online player -- into the hands,
    // else the inventory, else onto the ground at his feet -- or straight onto the
    // ground at the admin's feet ("feet").
    protected string GiveKit(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        if (!OZS_VppOp.IsKitClass(a.kit))
            return No(OZS_VppOp.KIT, a, "bad_kit", error);
        PlayerBase me = OZS_Vpp.PlayerOf(sender);
        PlayerBase whom = me;
        bool ground = a.to == "feet";
        if (a.to != "" && a.to != "hands" && a.to != "feet")
            whom = OZS_Vpp.PlayerByUid(a.to);
        if (!whom)
            return No(OZS_VppOp.KIT, a, "not_online", error);

        EntityAI made;
        string where = "ground";
        if (!ground)
        {
            if (!whom.GetHumanInventory().GetEntityInHands())
            {
                made = whom.GetHumanInventory().CreateInHands(a.kit);
                if (made)
                    where = "hands";
            }
            if (!made)
            {
                made = whom.GetInventory().CreateInInventory(a.kit);
                if (made)
                    where = "inventory";
            }
        }
        if (!made)
        {
            made = EntityAI.Cast(GetGame().CreateObjectEx(a.kit, whom.GetPosition(), ECE_PLACE_ON_SURFACE));
            if (made)
            {
                where = "ground";
                made.SetLifetime(OZS_Const.BOX_LIFETIME);
            }
        }
        if (!made)
            return No(OZS_VppOp.KIT, a, "create_failed", error);

        string who = "";
        if (whom.GetIdentity())
            who = whom.GetIdentity().GetName();
        string note = a.kit + " to " + who + ", " + where;
        string uid = sender.GetPlainId();
        string name = sender.GetName();
        string admin = OZS_Vpp.AdminName(sender);
        OZ_Log.Info("storage vpp: " + uid + " gave " + note);
        OZS_Audit.Admin("admin_kit", "", uid, name, admin, a.kit, note);
        OZS_VppDone d = new OZS_VppDone();
        d.op = OZS_VppOp.KIT;
        d.tag = a.tag;
        d.kit = a.kit;
        d.where = where;
        d.who = who;
        return Done(d, ok, error);
    }

    // A lost box's cargo into a new box where the admin stands: the box is made as a
    // kit makes one, announced as placed by the admin, and the bridge pours the old
    // cargo into it in the same call that makes it known (storage-vpp.js placenew).
    protected string PlaceNew(OZS_VppAsk a, PlayerIdentity sender, out bool ok, out string error)
    {
        if (!OZS_VppOp.IsBoxClass(a.cls))
            return No(OZS_VppOp.PLACENEW, a, "bad_class", error);
        if (OZS_Controller.Get().FindById(a.from))
            return No(OZS_VppOp.PLACENEW, a, "still_here", error);
        if (!OZ_BridgeClient.Alive())
            return No(OZS_VppOp.PLACENEW, a, "no_bridge", error);
        PlayerBase me = OZS_Vpp.PlayerOf(sender);
        if (!me)
            return No(OZS_VppOp.PLACENEW, a, "no_player", error);

        vector at = OZS_Vpp.InFront(me, 1.5);
        vector turn = me.GetOrientation();
        EntityAI made = EntityAI.Cast(GetGame().CreateObjectEx(a.cls, at, ECE_PLACE_ON_SURFACE));
        OZ_StorageBox box = OZ_StorageBox.Cast(made);
        if (!box)
        {
            if (made)
                GetGame().ObjectDelete(made);
            return No(OZS_VppOp.PLACENEW, a, "create_failed", error);
        }
        box.SetOrientation(Vector(turn[0], 0, 0));
        box.SetLifetime(OZS_Const.BOX_LIFETIME);
        string to = box.OZS_GetId();
        vector bp = box.GetPosition();
        string spot = bp.ToString(false);
        string uid = sender.GetPlainId();
        string name = sender.GetName();
        string admin = OZS_Vpp.AdminName(sender);
        OZ_Log.Info("storage vpp: " + uid + " placed " + a.cls + " id=" + to + " at " + spot + " for the cargo of " + a.from);
        OZS_Audit.Log("placed", to, uid, name, a.cls, 0, -1, -1, "", spot);

        // Each value escaped into a local of its own, then put together.
        string fromEsc = OZS_Vpp.Esc(a.from);
        string toEsc = OZS_Vpp.Esc(to);
        string clsEsc = OZS_Vpp.Esc(a.cls);
        string uidEsc = OZS_Vpp.Esc(uid);
        string tagEsc = OZS_Vpp.Esc(a.tag);
        string letter = "{\"from\":\"" + fromEsc + "\",\"to\":\"" + toEsc + "\",\"cls\":\"" + clsEsc + "\"";
        letter = letter + ",\"pos\":\"" + spot + "\",\"by\":\"" + uidEsc + "\",\"tag\":\"" + tagEsc + "\"}";
        letter = OZS_Vpp.Letter(OZS_VppOp.PLACENEW, letter, admin);
        OZ_BridgeClient.Call(OZS_VppOp.ROUTE, letter, new OZS_VppReply(uid, OZS_VppOp.PLACENEW));
        error = OZ_Const.DEFER;
        return "";
    }
}

// The settings file in the core's admin console (Ядро › Файли конфігів): the text is
// read and checked, and written. The running settings are left alone: the server
// reads them at its start (the module's card says so).
class OZS_SettingsApplier : OZ_AdminCfgApplier
{
    override bool Apply(string json)
    {
        OZS_Settings c = new OZS_Settings();
        c.LoadDefaults();
        string err;
        if (!JsonFileLoader<OZS_Settings>.LoadData(json, c, err))
        {
            OZ_Log.Warn("storage settings: the admin's text was not taken: " + err);
            return false;
        }
        int warnings;
        c.Validate(warnings);
        OZ_ConfigLoader<OZS_Settings>.Save(OZS_Const.SETTINGS, OZS_Const.SETTINGS_TAG, c, true);
        OZ_Log.Info("storage settings: written by an admin; they apply after a restart");
        return true;
    }
}
