// STAND ONLY (2026-11-19): a box full of different things, and a frame clock
// to see what opening it costs. The owner asked for the proxy's item state to
// be measured on 1500 items, each in a state of its own (temperature,
// cleanness, cooking stage and the rest).
//
//   world_exec verb=oz_storage args={"op":"proxy","do":"load","id":"<box id>","n":"1500"}
//   ... "now":"1" writes the record in the same frame, "kill":"N" deletes N roots under that write
//   world_exec verb=oz_storage args={"op":"proxy","do":"attach","id":"<box id>","n":"1500"}
//   world_exec verb=oz_storage args={"op":"proxy","do":"commit","id":"<box id>"}       (a later call: the record)
//   world_exec verb=oz_storage args={"op":"frames","do":"start"}     ... "report" / "stop"

// Frame lengths from GetTickTime() between two MissionServer.OnUpdate calls:
// `timeslice` is clamped at 0.3 s and would hide exactly the frames this is
// for (dayz-modding: persistence-networking.md).
class OZS_StandFrames
{
    protected static bool s_On;
    protected static float s_Last;
    protected static int s_Frames;
    protected static float s_Max;
    protected static int s_Over16;
    protected static int s_Over50;
    protected static int s_Over100;

    static string Start()
    {
        s_On = true;
        s_Last = GetGame().GetTickTime();
        s_Frames = 0;
        s_Max = 0;
        s_Over16 = 0;
        s_Over50 = 0;
        s_Over100 = 0;
        return "frames: counting from now";
    }

    static void Feed()
    {
        if (!s_On)
            return;
        float now = GetGame().GetTickTime();
        float ms = (now - s_Last) * 1000;
        s_Last = now;
        s_Frames++;
        if (ms > s_Max)
            s_Max = ms;
        if (ms > 16.7)
            s_Over16++;
        if (ms > 50)
            s_Over50++;
        if (ms > 100)
            s_Over100++;
    }

    static string Report(bool stop)
    {
        string s = "frames " + s_Frames.ToString() + ", longest " + s_Max.ToString() + " ms";
        s = s + ", over 16.7 ms " + s_Over16.ToString() + ", over 50 ms " + s_Over50.ToString() + ", over 100 ms " + s_Over100.ToString();
        if (stop)
            s_On = false;
        return s;
    }
}

modded class MissionServer
{
    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);
        OZS_StandFrames.Feed();
    }
}

class OZS_StandLoad
{
    // The liquids a container is filled with, round and round. Not called
    // `Liquid`: the game has a class of that name, and the call resolved to it.
    static const int LIQUIDS_COUNT = 9;

    static int LiquidFor(int i)
    {
        switch (i % LIQUIDS_COUNT)
        {
            case 0: return LIQUID_WATER;
            case 1: return LIQUID_VODKA;
            case 2: return LIQUID_BEER;
            case 3: return LIQUID_GASOLINE;
            case 4: return LIQUID_DIESEL;
            case 5: return LIQUID_DISINFECTANT;
            case 6: return LIQUID_SOLUTION;
            case 7: return LIQUID_SALTWATER;
            case 8: return LIQUID_CLEANWATER;
        }
        return LIQUID_WATER;
    }

    // WHY ROOTS OF ONE CELL AND THEN ATTACHMENTS. A Large box is 10x100
    // cells, and nothing in the game holds more than it takes once it lies in
    // a box: clothing in another container's cargo takes nothing in
    // (`Clothing_Base`, vanilla), and the one non-clothing holder that is not
    // a tent, the first aid pouch, is 3x3 holding 3x3 (measured 2026-11-19:
    // with backpacks as holders the load stopped at 397 entities, with none
    // at 639). So a box reaches its most rows the way a player's does: one
    // item per cell, and what is attached to those items -- the battery in
    // the lamp, the canister on the stove, the scope on the rail.

    // One-cell item classes from the config: scope 2, an item, not clothing,
    // not a weapon, not one of ours. Ammunition and magazines live in
    // CfgMagazines. And, for the attachments, every class by the slots it
    // names in `inventorySlot`, the slot names lower-cased.
    static void Classes(array<string> items, map<string, ref array<string>> bySlot)
    {
        Scan("CfgVehicles", items, bySlot);
        Scan("CfgMagazines", items, bySlot);
    }

    protected static void Scan(string root, array<string> items, map<string, ref array<string>> bySlot)
    {
        int n = GetGame().ConfigGetChildrenCount(root);
        for (int i = 0; i < n; i++)
        {
            string name;
            GetGame().ConfigGetChildName(root, i, name);
            string path = root + " " + name;
            if (GetGame().ConfigGetInt(path + " scope") != 2)
                continue;
            if (name.IndexOf("OZ_") == 0 || name.IndexOf("OZS_") == 0)
                continue;
            if (root == "CfgVehicles" && !GetGame().IsKindOf(name, "Inventory_Base"))
                continue;
            if (GetGame().IsKindOf(name, "Weapon_Base"))
                continue;
            TStringArray slots = new TStringArray();
            GetGame().ConfigGetTextArray(path + " inventorySlot", slots);
            if (slots.Count() == 0)
            {
                string one;
                if (GetGame().ConfigGetText(path + " inventorySlot", one) && one != "")
                    slots.Insert(one);
            }
            for (int s = 0; s < slots.Count(); s++)
            {
                string slot = slots.Get(s);
                slot.ToLower();
                array<string> list = bySlot.Get(slot);
                if (!list)
                {
                    list = new array<string>();
                    bySlot.Set(slot, list);
                }
                list.Insert(name);
            }
            if (GetGame().IsKindOf(name, "Clothing"))
                continue;
            TIntArray size = new TIntArray();
            GetGame().ConfigGetIntArray(path + " itemSize", size);
            if (size.Count() < 2 || size.Get(0) * size.Get(1) != 1)
                continue;
            TIntArray cargo = new TIntArray();
            GetGame().ConfigGetIntArray(path + " itemsCargoSize", cargo);
            if (cargo.Count() >= 2 && cargo.Get(0) * cargo.Get(1) > 0)
                continue;
            items.Insert(name);
        }
    }

    // Give the i-th item a state of its own: every kind of state the proxy
    // carries, each cycling at its own period so that neighbours differ.
    static void Vary(EntityAI e, int i)
    {
        // Every `%` into an int local first: in an expression typed as float
        // the operator does not compile (dayz-modding: enforce-script.md).
        int hpStep = i % 5;
        int tStep = (i * 37) % 130;
        int frostStep = i % 3;
        int wetStep = i % 6;
        int shareStep = (i * 13) % 20;
        float hp = 1.0 - hpStep * 0.2;
        if (hp < 0.1)
            hp = 0.1;
        e.SetHealth01("", "", hp);
        if (e.CanHaveTemperature())
        {
            float t = -30 + tStep;
            e.SetTemperatureDirect(t);
            if (t < 0 && frostStep == 0 && e.CanFreeze())
                e.SetFrozen(true);
        }
        ItemBase ib = ItemBase.Cast(e);
        if (!ib)
            return;
        if (ib.GetWetMax() > 0)
            ib.SetWet(ib.GetWetMax() * (wetStep / 5.0));
        ib.SetCleanness(i % 2);
        Edible_Base food = Edible_Base.Cast(e);
        if (food && food.GetFoodStage())
            food.ChangeFoodStage(1 + (i % 6));
        if (ib.IsLiquidContainer())
            ib.SetLiquidType(LiquidFor(i));
        Magazine mag = Magazine.Cast(e);
        if (mag)
        {
            int cap = mag.GetAmmoMax();
            if (cap > 0)
                mag.ServerSetAmmoCount(1 + (i % cap));
            return;
        }
        if (ib.HasQuantity())
        {
            // Never down to the minimum, where a config may destroy the item.
            float qmin = ib.GetQuantityMin();
            float qmax = ib.GetQuantityMax();
            float share = 0.15 + 0.85 * shareStep / 19.0;
            ib.SetQuantity(qmin + (qmax - qmin) * share, false);
        }
    }

    // Which of the items just made are already on their way out. Some delete
    // themselves the moment their state is set (2026-11-19: ten of a thousand
    // in one load), and a whole letter written in that same frame lists them
    // among the roots while its body leaves them out -- the bridge refused
    // it ("root 990 of 1000 has no marker after it") and the session ended.
    // So the stand writes the record in a call of its own, a frame later.
    static string Gone(array<EntityAI> fresh)
    {
        int gone = 0;
        string names = "";
        for (int i = 0; i < fresh.Count(); i++)
        {
            EntityAI e = fresh.Get(i);
            if (e && !e.IsSetForDeletion())
                continue;
            gone++;
            if (gone <= 6 && e)
                names = names + " " + e.GetType();
        }
        if (gone == 0)
            return "";
        return "; " + gone.ToString() + " deleted themselves:" + names;
    }

    static string Commit(OZS_Session s)
    {
        if (!s || !s.m_Auth)
            return "the session has no authority";
        bool sent = OZS_Commit.Whole(s, "stand commit");
        return "committed " + Have(s.m_Auth).ToString() + " entity(ies), whole letter " + sent.ToString() + " -> " + s.Status();
    }

    static int Have(EntityAI box)
    {
        // CountTree counts the box itself.
        return OZS_Records.CountTree(box) - 1;
    }

    // Pass one: one-cell items into the grid until `want` entities are in the
    // box or the grid is full, then one whole letter.
    static string Load(OZS_Session s, int want, bool now = false, int kill = 0)
    {
        if (!s || !s.m_Auth || !s.m_Auth.GetInventory() || !s.m_Auth.GetInventory().GetCargo())
            return "the session has no authority with a cargo";
        EntityAI box = s.m_Auth;
        array<string> items = new array<string>();
        map<string, ref array<string>> bySlot = new map<string, ref array<string>>();
        int scan0 = TickCount(0);
        Classes(items, bySlot);
        float scanMs = TickCount(scan0) / 10000.0;
        if (items.Count() == 0)
            return "no item classes in the config";
        int have = Have(box);
        int fill0 = TickCount(0);
        array<EntityAI> fresh = new array<EntityAI>();
        int made = 0;
        int failed = 0;
        int k = 0;
        int misses = 0;
        while (have + made < want && misses < items.Count())
        {
            string cls = items.Get(k % items.Count());
            k++;
            EntityAI e = box.GetInventory().CreateEntityInCargo(cls);
            if (!e)
            {
                misses++;
                failed++;
                continue;
            }
            misses = 0;
            made++;
            fresh.Insert(e);
            Vary(e, have + made);
        }
        float fillMs = TickCount(fill0) / 10000.0;
        // THE TWO WAYS A WHOLE LETTER MET A ROOT THAT WAS LEAVING (2026-11-19).
        // `now` writes the record in this same frame, while the bait that
        // deleted itself is still set for deletion -- the case that was
        // refused. `kill` then deletes that many roots off the end of the
        // grid after the write has begun, so they vanish before their turn in
        // the paced write.
        string written = "";
        if (now)
        {
            bool sentNow = OZS_Commit.Whole(s, "stand load, same frame");
            written = "; whole letter now " + sentNow.ToString();
            if (kill > 0)
            {
                CargoBase kc = box.GetInventory().GetCargo();
                int killed = 0;
                for (int ki = kc.GetItemCount() - 1; ki >= 0 && killed < kill; ki--)
                {
                    EntityAI victim = kc.GetItem(ki);
                    if (!victim || victim.IsSetForDeletion())
                        continue;
                    victim.Delete();
                    killed++;
                }
                written = written + ", then " + killed.ToString() + " root(s) deleted under it";
            }
        }
        string r = "loaded " + made.ToString() + " root(s) of " + items.Count().ToString() + " one-cell class(es), the box now " + Have(box).ToString() + " entity(ies)";
        r = r + "; refused " + failed.ToString() + "; config scan " + scanMs.ToString() + " ms, fill " + fillMs.ToString() + " ms";
        r = r + Gone(fresh) + written + " -> " + s.Status();
        return r;
    }

    // Pass two, a call of its own: every free attachment slot of what the box
    // holds gets an item that names the slot, until `want` entities are in
    // the box, then one whole letter.
    static string Attach(OZS_Session s, int want)
    {
        if (!s || !s.m_Auth)
            return "the session has no authority";
        EntityAI box = s.m_Auth;
        array<string> items = new array<string>();
        map<string, ref array<string>> bySlot = new map<string, ref array<string>>();
        Classes(items, bySlot);
        int have = Have(box);
        array<EntityAI> nodes = new array<EntityAI>();
        array<int> parents = new array<int>();
        OZS_Records.Flatten(box, -1, nodes, parents);
        int t0 = TickCount(0);
        array<EntityAI> fresh = new array<EntityAI>();
        int made = 0;
        int failed = 0;
        int empty = 0;
        int turn = 0;
        for (int n = 1; n < nodes.Count() && have + made < want; n++)
        {
            EntityAI e = nodes.Get(n);
            if (!e || !e.GetInventory())
                continue;
            int sc = e.GetInventory().GetAttachmentSlotsCount();
            for (int a = 0; a < sc && have + made < want; a++)
            {
                int slotId = e.GetInventory().GetAttachmentSlotId(a);
                if (e.GetInventory().FindAttachment(slotId))
                    continue;
                string slotName = InventorySlots.GetSlotName(slotId);
                slotName.ToLower();
                array<string> cand = bySlot.Get(slotName);
                if (!cand || cand.Count() == 0)
                {
                    empty++;
                    continue;
                }
                EntityAI att = null;
                for (int tries = 0; tries < cand.Count() && tries < 8 && !att; tries++)
                {
                    int pick = (turn + tries) % cand.Count();
                    att = e.GetInventory().CreateAttachmentEx(cand.Get(pick), slotId);
                }
                turn++;
                if (!att)
                {
                    failed++;
                    continue;
                }
                made++;
                fresh.Insert(att);
                Vary(att, have + made);
            }
        }
        float ms = TickCount(t0) / 10000.0;
        string r = "attached " + made.ToString() + ", the box now " + Have(box).ToString() + " entity(ies); refused " + failed.ToString() + ", slots nobody names " + empty.ToString();
        r = r + "; " + ms.ToString() + " ms" + Gone(fresh) + "; commit in a later call -> " + s.Status();
        return r;
    }
}
