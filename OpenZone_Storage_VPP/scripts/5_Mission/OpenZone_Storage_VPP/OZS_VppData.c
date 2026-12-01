// What the module «Сховище» of the OpenZone window reads and writes (design
// docs/specs/2026-12-01-openzone-storage-vpp-design.md §6, §7): the bridge's answers
// as its route v1/storage/vpp shapes them (no key named `class`, no null), the
// letters the pages send, and the words the pages put on screen.
//
// The server's own answers (live, report, the writes done in the world, online, facts)
// are the classes of OpenZone_Storage's OZS_Admin.c, read here as they are.
//
// Every answer's root is made here before it is read: a field the text does not
// carry keeps its default instead of whatever lies in memory (core's OZ_ConfigBase).

#ifdef AVPPAdminTools
#ifdef OpenZone_VPP
#ifndef NO_GUI

class OZS_VStash
{
    string id;
    string owner;
    string ownerName;
    int items;
    int roots;
    string status;
    string seen;
}

class OZS_VBox
{
    string id;
    string cls;
    string kind;
    string pos;
    string status;
    string world;
    string boot;
    string name;
    string place;
    string by;
    string byName;
    string at;
    string seen;
    string removed;
    int ver;
    int items;
    int roots;
    string owner;
    string ownerName;
    string anchor;
    // The box answer only.
    int cellsUsed;
    int cellsMax;
    int cellsUnknown;
    string lockerId;
    string lockerPos;
    // The current version's moment and source.
    string verAt;
    string verSource;
    ref array<ref OZS_VStash> siblings;

    void OZS_VBox()
    {
        siblings = new array<ref OZS_VStash>();
    }
}

class OZS_VLocker
{
    string anchor;
    string id;
    string pos;
    string name;
    string place;
    string by;
    string byName;
    string at;
    string status;
    string world;
    string seen;
    ref array<ref OZS_VStash> stashes;

    void OZS_VLocker()
    {
        stashes = new array<ref OZS_VStash>();
    }
}

class OZS_VList
{
    bool ok;
    string op;
    string tag;
    string boot;
    ref array<ref OZS_VBox> boxes;
    ref array<ref OZS_VLocker> lockers;

    void OZS_VList()
    {
        boxes = new array<ref OZS_VBox>();
        lockers = new array<ref OZS_VLocker>();
    }
}

// One node of a box: root index, node index in its root, parent node (-1: the root),
// class, location (2 a slot, 3 cargo), slot, cell, turned, health as the game keeps it
// (-1 unknown), quantity, liquid, rounds, whether a saved state rides with it.
class OZS_VItem
{
    int r;
    int n;
    int p;
    string t;
    int loc;
    int slot;
    int row;
    int col;
    int flip;
    float hp;
    float qty;
    int liq;
    int ammo;
    int blob;
}

class OZS_VBoxAnswer
{
    bool ok;
    string op;
    string tag;
    ref OZS_VBox box;
    ref array<ref OZS_VItem> items;

    void OZS_VBoxAnswer()
    {
        box = new OZS_VBox();
        items = new array<ref OZS_VItem>();
    }
}

class OZS_VVersion
{
    int id;
    string at;
    string source;
    int roots;
    int items;
    string note;
}

class OZS_VEvent
{
    int id;
    string at;
    string kind;
    string box;
    string uid;
    string name;
    string t;
    float qty;
    int row;
    int col;
    string slot;
    string note;
    string admin;
    string boxName;
}

class OZS_VHistory
{
    bool ok;
    string op;
    string tag;
    string id;
    ref array<ref OZS_VVersion> versions;
    ref array<ref OZS_VEvent> events;

    void OZS_VHistory()
    {
        versions = new array<ref OZS_VVersion>();
        events = new array<ref OZS_VEvent>();
    }
}

class OZS_VCount
{
    string t;
    int n;
}

class OZS_VDiff
{
    bool ok;
    string op;
    string tag;
    int a;
    int b;
    ref array<ref OZS_VCount> gone;
    ref array<ref OZS_VCount> came;

    void OZS_VDiff()
    {
        gone = new array<ref OZS_VCount>();
        came = new array<ref OZS_VCount>();
    }
}

class OZS_VParked
{
    int id;
    string box;
    string boxName;
    string boxCls;
    string at;
    string reason;
    string t;
    string tree;
    int from;
}

class OZS_VShelf
{
    bool ok;
    string op;
    string tag;
    ref array<ref OZS_VParked> parked;

    void OZS_VShelf()
    {
        parked = new array<ref OZS_VParked>();
    }
}

class OZS_VFound
{
    string box;
    string boxName;
    string boxCls;
    string kind;
    string status;
    string world;
    string pos;
    int r;
    int loc;
    int slot;
    int row;
    int col;
    float qty;
    float hp;
}

class OZS_VLast
{
    string at;
    string uid;
    string name;
    string box;
}

class OZS_VFind
{
    bool ok;
    string op;
    string tag;
    string t;
    ref array<ref OZS_VFound> items;
    ref OZS_VLast last;

    void OZS_VFind()
    {
        items = new array<ref OZS_VFound>();
        last = new OZS_VLast();
    }
}

class OZS_VPlayerAnswer
{
    bool ok;
    string op;
    string tag;
    string uid;
    string name;
    // His moves over all his events, and the last one's moment (the bridge counts them).
    int took;
    int put;
    string last;
    ref array<ref OZS_VEvent> events;

    void OZS_VPlayerAnswer()
    {
        events = new array<ref OZS_VEvent>();
    }
}

class OZS_VJournal
{
    bool ok;
    string op;
    string tag;
    ref array<ref OZS_VEvent> events;

    void OZS_VJournal()
    {
        events = new array<ref OZS_VEvent>();
    }
}

class OZS_VServer
{
    string id;
    string at;
}

class OZS_VOpen
{
    string id;
    string cls;
    string seen;
}

class OZS_VHealth
{
    bool ok;
    string op;
    string tag;
    bool xchg;
    bool auth;
    float dbMb;
    int keepVersions;
    int keepEvents;
    ref array<ref OZS_VServer> servers;
    ref array<ref OZS_VOpen> open;

    void OZS_VHealth()
    {
        servers = new array<ref OZS_VServer>();
        open = new array<ref OZS_VOpen>();
    }
}

// What a write of the bridge answers.
class OZS_VWrite
{
    bool ok;
    string op;
    string tag;
    int version;
    int fromVersion;
    int toVersion;
    int roots;
    int left;
    int parked;
    string status;
    string type;
}

class OZS_VLabel
{
    bool ok;
    string op;
    string tag;
    string id;
    string name;
    string place;
}

// A letter, built a field at a time: the values are escaped, the order is kept.
class OZS_VppJson
{
    protected string m_Body;

    void OZS_VppJson()
    {
        m_Body = "";
    }

    protected void Key(string k)
    {
        if (m_Body != "")
            m_Body = m_Body + ",";
        m_Body = m_Body + "\"" + k + "\":";
    }

    OZS_VppJson PutStr(string k, string v)
    {
        Key(k);
        string t = v;
        t.Replace("\\", "\\\\");
        t.Replace("\"", "\\\"");
        m_Body = m_Body + "\"" + t + "\"";
        return this;
    }

    OZS_VppJson PutInt(string k, int v)
    {
        Key(k);
        m_Body = m_Body + v.ToString();
        return this;
    }

    OZS_VppJson PutBool(string k, bool v)
    {
        Key(k);
        if (v)
            m_Body = m_Body + "true";
        else
            m_Body = m_Body + "false";
        return this;
    }

    string Text()
    {
        return "{" + m_Body + "}";
    }
}

// The words and numbers the pages put on screen.
class OZS_VppText
{
    // A key translated; anything else as it is.
    static string Tr(string s)
    {
        if (s.IndexOf("#") == 0)
            return Widget.TranslateString(s);
        return s;
    }

    // A key with its %1.. replaced (Replace, not Format: Format drops a lone %).
    static string Fill(string key, string a1, string a2 = "", string a3 = "")
    {
        string t = Widget.TranslateString(key);
        t = Put(t, "%1", a1);
        t = Put(t, "%2", a2);
        t = Put(t, "%3", a3);
        return t;
    }

    // Every `token` in `t` replaced by `value`, spliced by hand: on the stand (2026-12-01)
    // string.Replace lost the character right after a token when the value was Cyrillic
    // («%2» with "Скриня 7934" came out without its closing quote).
    static string Put(string t, string token, string value)
    {
        string done = "";
        string rest = t;
        int step = token.Length();
        int at = rest.IndexOf(token);
        int guard = 0;
        while (at != -1 && guard < 8)
        {
            int len = rest.Length();
            string head = rest.Substring(0, at);
            done = done + head + value;
            int from = at + step;
            rest = rest.Substring(from, len - from);
            at = rest.IndexOf(token);
            guard++;
        }
        return done + rest;
    }

    // Whether the game speaks English: the string table says (STR_OZS_VPP_LANG holds
    // "uk" in the original column and "en" in the English one).
    static bool English()
    {
        return Widget.TranslateString("#STR_OZS_VPP_LANG") == "en";
    }

    // A number with its noun: three Ukrainian forms (1, 2-4, 5+), two English ones.
    // `stem` names the keys stem_1, stem_2, stem_5.
    static string Count(int n, string stem)
    {
        string form = "_5";
        if (English())
        {
            if (n == 1)
                form = "_1";
        }
        else
        {
            int last = n % 10;
            int last2 = n % 100;
            if (last == 1 && last2 != 11)
                form = "_1";
            else if (last >= 2 && last <= 4 && (last2 < 12 || last2 > 14))
                form = "_2";
        }
        return Fill("#" + stem + form, n.ToString());
    }

    // "2026-12-01 05:12:00" (or with T and Z) as "01.12 05:12"; an empty one as —.
    // A record's moment on the admin's own clock, "dd.mm hh:mm": the bridge and the
    // server stamp in UTC ("YYYY-MM-DD HH:MM:SS"), the live lines and the window's status
    // speak local time.
    static string Stamp(string at)
    {
        int y;
        int mo;
        int d;
        int mins;
        if (!LocalParts(at, y, mo, d, mins))
            return "—";
        int hh = mins / 60;
        int mm = mins % 60;
        string day = Two(d);
        string month = Two(mo);
        string hText = Two(hh);
        string mText = Two(mm);
        return day + "." + month + " " + hText + ":" + mText;
    }

    static bool s_ClockRead;
    static int s_ClockAhead;

    // Minutes the admin's clock is ahead of UTC, read once from the client's own clock, to
    // the quarter hour.
    static int ClockAhead()
    {
        if (s_ClockRead)
            return s_ClockAhead;
        int h;
        int m;
        int sec;
        int uh;
        int um;
        int usec;
        GetHourMinuteSecond(h, m, sec);
        GetHourMinuteSecondUTC(uh, um, usec);
        int diff = h * 60 + m;
        diff = diff - uh * 60 - um;
        if (diff > 720)
            diff = diff - 1440;
        if (diff < -720)
            diff = diff + 1440;
        float quarters = diff / 15.0;
        int q = Math.Round(quarters);
        s_ClockAhead = q * 15;
        s_ClockRead = true;
        return s_ClockAhead;
    }

    static int DaysIn(int year, int month)
    {
        if (month == 2)
        {
            bool leap = year % 4 == 0;
            if (year % 100 == 0 && year % 400 != 0)
                leap = false;
            if (leap)
                return 29;
            return 28;
        }
        if (month == 4 || month == 6 || month == 9 || month == 11)
            return 30;
        return 31;
    }

    static string Two(int n)
    {
        string t = n.ToString();
        if (n < 10)
            t = "0" + t;
        return t;
    }

    // A UTC stamp's date and minute of the day on the admin's clock.
    static bool LocalParts(string at, out int y, out int mo, out int d, out int mins)
    {
        y = 0;
        mo = 0;
        d = 0;
        mins = 0;
        if (at.Length() < 16)
            return false;
        string ys = at.Substring(0, 4);
        string ms = at.Substring(5, 2);
        string ds = at.Substring(8, 2);
        string hs = at.Substring(11, 2);
        string ns = at.Substring(14, 2);
        y = ys.ToInt();
        mo = ms.ToInt();
        d = ds.ToInt();
        int h = hs.ToInt();
        int n = ns.ToInt();
        if (mo < 1 || mo > 12 || d < 1)
            return false;
        int ahead = ClockAhead();
        mins = h * 60 + n;
        mins = mins + ahead;
        if (mins >= 1440)
        {
            mins = mins - 1440;
            d++;
            if (d > DaysIn(y, mo))
            {
                d = 1;
                mo++;
                if (mo > 12)
                {
                    mo = 1;
                    y++;
                }
            }
        }
        else if (mins < 0)
        {
            mins = mins + 1440;
            d--;
            if (d < 1)
            {
                mo--;
                if (mo < 1)
                {
                    mo = 12;
                    y--;
                }
                d = DaysIn(y, mo);
            }
        }
        return true;
    }

    // The date alone, "01.12".
    static string Day(string at)
    {
        int y;
        int mo;
        int d;
        int mins;
        if (!LocalParts(at, y, mo, d, mins))
            return "—";
        string day = Two(d);
        string month = Two(mo);
        return day + "." + month;
    }

    // A spot from its text ("x y z"); false when it is none.
    static bool Spot(string pos, out vector v)
    {
        v = "0 0 0";
        if (pos == "")
            return false;
        v = pos.ToVector();
        return v[0] != 0 || v[2] != 0;
    }

    // Metres on the ground between two spots, as the list shows them: "12 м", "1.2 км".
    static string Away(vector a, vector b)
    {
        float dx = a[0] - b[0];
        float dz = a[2] - b[2];
        float d = Math.Sqrt(dx * dx + dz * dz);
        if (d < 1000)
        {
            int m = Math.Round(d);
            return Fill("#STR_OZS_VPP_U_M", m.ToString());
        }
        int tenths = Math.Round(d / 100);
        int whole = tenths / 10;
        int part = tenths % 10;
        string wholeText = whole.ToString();
        string partText = part.ToString();
        string km = wholeText + "." + partText;
        return Fill("#STR_OZS_VPP_U_KM", km);
    }

    static float Metres(vector a, vector b)
    {
        float dx = a[0] - b[0];
        float dz = a[2] - b[2];
        return Math.Sqrt(dx * dx + dz * dz);
    }

    // The engine's text of a spot, one decimal: "4690.2 339.1 10190.4".
    static string Pos(string pos)
    {
        vector v;
        if (!Spot(pos, v))
            return "—";
        float vx = v[0];
        float vy = v[1];
        float vz = v[2];
        string sx = Dec(vx);
        string sy = Dec(vy);
        string sz = Dec(vz);
        return sx + " " + sy + " " + sz;
    }

    static string Dec(float f)
    {
        int tenths = Math.Round(f * 10);
        int whole = tenths / 10;
        int part = tenths % 10;
        if (part < 0)
            part = -part;
        string wholeText = whole.ToString();
        string partText = part.ToString();
        return wholeText + "." + partText;
    }

    // The short tag of a box: the last four digits of its id's last group ("#4013").
    static string Tag(string id)
    {
        int cut = id.LastIndexOf("-");
        int len = id.Length();
        string tail = id;
        if (cut >= 0 && cut < len - 1)
            tail = id.Substring(cut + 1, len - cut - 1);
        int tailLen = tail.Length();
        if (tailLen > 4)
            tail = tail.Substring(tailLen - 4, 4);
        // No "#" before it, as the boards had: SetText takes "#7934" for a string-table key
        // wherever it stands, draws 7934 and drops a "»" right after it (stand, 2026-12-01).
        return tail;
    }

    // The size of a box class, in its word: "велика скриня".
    static string SizeName(string cls)
    {
        if (cls == "OZ_StorageBox_Small")
            return Tr("#STR_OZS_VPP_SZ_SMALL");
        if (cls == "OZ_StorageBox_Medium")
            return Tr("#STR_OZS_VPP_SZ_MEDIUM");
        if (cls == "OZ_StorageBox_Large")
            return Tr("#STR_OZS_VPP_SZ_LARGE");
        if (cls == "OZ_StorageBox_Fridge")
            return Tr("#STR_OZS_VPP_SZ_FRIDGE");
        if (cls == "OZ_PersonalStash")
            return Tr("#STR_OZS_VPP_SZ_STASH");
        return cls;
    }

    // The chip of a row: "ВЕЛИКА".
    static string SizeChip(string cls)
    {
        if (cls == "OZ_StorageBox_Small")
            return Tr("#STR_OZS_VPP_CHIP_SMALL");
        if (cls == "OZ_StorageBox_Medium")
            return Tr("#STR_OZS_VPP_CHIP_MEDIUM");
        if (cls == "OZ_StorageBox_Large")
            return Tr("#STR_OZS_VPP_CHIP_LARGE");
        if (cls == "OZ_StorageBox_Fridge")
            return Tr("#STR_OZS_VPP_CHIP_FRIDGE");
        return Tr("#STR_OZS_VPP_CHIP_LOCKER");
    }

    // A box as people name it: its label, else «Скриня #4013».
    static string Title(OZS_VBox b)
    {
        if (!b)
            return "";
        if (b.name != "")
            return b.name;
        return Fill("#STR_OZS_VPP_BOX_TAG", Tag(b.id));
    }

    // The rows a box class holds (10 columns each), as the bridge's site counts them.
    static int RowsOf(string cls)
    {
        if (cls == "OZ_StorageBox_Small")
            return 25;
        if (cls == "OZ_StorageBox_Medium")
            return 50;
        if (cls == "OZ_PersonalStash")
            return 50;
        return 100;
    }

    // A class's size in cells from the game's own config (itemSize), 1 x 1 when it has
    // none; turned swaps them.
    static void CellsOf(string cls, int flip, out int w, out int h)
    {
        w = 1;
        h = 1;
        array<int> size = new array<int>();
        string path = "CfgVehicles " + cls + " itemSize";
        if (!GetGame().ConfigIsExisting(path))
            path = "CfgWeapons " + cls + " itemSize";
        if (!GetGame().ConfigIsExisting(path))
            path = "CfgMagazines " + cls + " itemSize";
        if (!GetGame().ConfigIsExisting(path))
            return;
        GetGame().ConfigGetIntArray(path, size);
        if (size.Count() < 2)
            return;
        w = size[0];
        h = size[1];
        if (flip != 0)
        {
            w = size[1];
            h = size[0];
        }
    }

    // A box's slot in words: a weapon slot by its number («гніздо 2», the boxes' slots are
    // OZ_Weapon_1..6), any other (the personal stash's clothes) by the game's own name of it.
    // The record keeps the engine's slot id.
    static string SlotName(int slot)
    {
        return SlotText(slot, false);
    }

    // The same, a weapon slot by its bare number when `bare` (under the grid's «У гніздах
    // для зброї»: «1 · AKM   2 · AKM»).
    static string SlotText(int slot, bool bare)
    {
        string name = InventorySlots.GetSlotName(slot);
        string up = name;
        up.ToUpper();
        if (up.IndexOf("OZ_WEAPON_") == 0)
        {
            int len = up.Length();
            string number = up.Substring(10, len - 10);
            if (bare)
                return number;
            return Fill("#STR_OZS_VPP_SLOT_N", number);
        }
        string shown = InventorySlots.GetSlotDisplayName(slot);
        if (shown.IndexOf("$") == 0)
        {
            int shownLen = shown.Length();
            shown = "#" + shown.Substring(1, shownLen - 1);
        }
        if (shown == "")
            shown = name;
        if (shown == "")
            shown = slot.ToString();
        return Tr(shown);
    }

    // Health as a share of the class's own most, for a bar: the record holds the game's
    // health points (SetHealth("", "Health", hp)), -1 for the class's own -- a whole item.
    static float Share(string cls, float hp)
    {
        if (hp < 0)
            return 1;
        float most = 0;
        string path = "CfgVehicles " + cls + " DamageSystem GlobalHealth Health hitpoints";
        if (!GetGame().ConfigIsExisting(path))
            path = "CfgWeapons " + cls + " DamageSystem GlobalHealth Health hitpoints";
        if (!GetGame().ConfigIsExisting(path))
            path = "CfgMagazines " + cls + " DamageSystem GlobalHealth Health hitpoints";
        if (GetGame().ConfigIsExisting(path))
            most = GetGame().ConfigGetFloat(path);
        if (most <= 0)
            most = 100;
        float share = hp / most;
        if (share > 1)
            share = 1;
        return share;
    }

    // What a version's source means, in words.
    static string Source(string s)
    {
        if (s == "live")
            return Tr("#STR_OZS_VPP_SRC_LIVE");
        if (s == "session")
            return Tr("#STR_OZS_VPP_SRC_SESSION");
        if (s == "admin")
            return Tr("#STR_OZS_VPP_SRC_ADMIN");
        if (s == "park")
            return Tr("#STR_OZS_VPP_SRC_PARK");
        if (s == "unpark")
            return Tr("#STR_OZS_VPP_SRC_UNPARK");
        if (s == "rollback")
            return Tr("#STR_OZS_VPP_SRC_ROLLBACK");
        return s;
    }

    // What an event's kind means, in words; an admin's line with its own words.
    static string Kind(string k)
    {
        string key = "#STR_OZS_VPP_EV_" + k;
        key.ToUpper();
        string got = Widget.TranslateString(key);
        if (got != "" && got.IndexOf("STR_") == -1)
            return got;
        return k;
    }

    // Whether an admin's name is the window's (OZS_VppOp.ADMIN_TAIL), and the name alone.
    static bool FromGame(string admin)
    {
        string tailText = OZS_VppOp.ADMIN_TAIL;
        int at = admin.IndexOf(tailText);
        int whole = admin.Length();
        int tail = tailText.Length();
        return at > 0 && at == whole - tail;
    }

    static string AdminOnly(string admin)
    {
        if (!FromGame(admin))
            return admin;
        string tailText = OZS_VppOp.ADMIN_TAIL;
        int whole = admin.Length();
        int tail = tailText.Length();
        return admin.Substring(0, whole - tail);
    }

    // A refusal in the admin's language: the bridge's or the server's code with its
    // numbers when the answer carries them, else the journal's sentence.
    static string Refused(string json, string error)
    {
        OZS_VRefusalWords r = new OZS_VRefusalWords();
        string err;
        if (json != "" && JsonFileLoader<OZS_VRefusalWords>.LoadData(json, r, err) && r.code != "")
        {
            string code = r.code;
            code.ToUpper();
            string key = "#STR_OZS_VPP_M_" + code;
            string got = Widget.TranslateString(key);
            if (got != "" && got.IndexOf("STR_") == -1)
                return Fill(key, r.a1, r.a2, r.a3);
            if (r.why != "")
                return r.why;
        }
        if (error.IndexOf("STR_") == 0)
            return Widget.TranslateString("#" + error);
        return error;
    }

    // An int from the text of an edit box; false when it is not one.
    static bool IntOf(string text, out int v)
    {
        string t = text;
        t.TrimInPlace();
        v = 0;
        if (t == "")
            return false;
        v = t.ToInt();
        return v.ToString() == t;
    }

    // The colours of the series (VPP page guide §6), written where they are used:
    // a `static const int = ARGB()` reads 0 in this module.
    static int Ink()
    {
        return ARGB(255, 224, 223, 218);
    }

    static int Muted()
    {
        return ARGB(255, 160, 159, 153);
    }

    static int Faint()
    {
        return ARGB(255, 92, 90, 88);
    }

    static int Accent()
    {
        return ARGB(255, 232, 120, 43);
    }

    static int Alert()
    {
        return ARGB(255, 245, 199, 64);
    }

    static int Ok()
    {
        return ARGB(255, 102, 199, 92);
    }

    static int Bad()
    {
        return ARGB(255, 224, 82, 74);
    }

    static int Head()
    {
        return ARGB(255, 19, 19, 18);
    }

    static int Panel()
    {
        return ARGB(255, 12, 12, 12);
    }

    static int Raised()
    {
        return ARGB(255, 30, 30, 29);
    }

    static int Cell()
    {
        return ARGB(255, 7, 7, 7);
    }

    static int Edge()
    {
        return ARGB(255, 60, 60, 58);
    }

    // The picked row's ground (the boards' #2f1d11), a hit's (#1a120b), the lit chip's.
    static int Picked()
    {
        return ARGB(255, 47, 29, 17);
    }

    static int Hit()
    {
        return ARGB(255, 26, 18, 11);
    }

    // The grounds of the state badges: ok, accent, alert, bad, plain.
    static int OkGround()
    {
        return ARGB(255, 26, 42, 25);
    }

    static int AlertGround()
    {
        return ARGB(255, 49, 42, 20);
    }

    static int BadGround()
    {
        return ARGB(255, 46, 23, 22);
    }
}

// A refusal's words, read off any refused answer (the bridge's or the server's).
class OZS_VRefusalWords
{
    string code;
    string why;
    string a1;
    string a2;
    string a3;
}

#endif
#endif
#endif
