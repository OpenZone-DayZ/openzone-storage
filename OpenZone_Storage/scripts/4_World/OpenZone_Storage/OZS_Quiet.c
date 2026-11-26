// A DEPOSIT THAT WAITS FOR ITS DEVICES TO GO QUIET (owner, 2026-11-26).
//
// WHY. The game client keeps its own list of the radios it knows, keyed by
// frequency, and drops a radio from it only when it sees the radio stop
// working -- never when the radio is deleted. `RemoteObjectTreeDelete` of a
// radio that still works deletes the client's copy while the list still
// points at it, and the client then plays its own player's voice through that
// dangling entry: the player hears themselves, radio or no radio, until they
// reconnect. Measured 2026-11-26 in the client binary and on the stand; a
// radio put into a box switched off never did it. The fault is the game's,
// and this is the one place that can step around it, because this is where
// the mod takes entities off the network (OZS_Boundary.In).
//
// WHAT. An item about to go into the box with a working device anywhere in it
// -- a radio in the hands, a torch in a backpack's pocket, a PDA's radio
// board -- has those devices switched off ON THE SERVER, and the operation is
// held for SwitchOffWaitMs with nothing moved and nothing written. The clients
// see the devices stop like any switch-off and drop the radio from their list;
// only then does the item cross, the same single-frame step as before. The
// devices are switched on again the moment the clients no longer know the
// item, before the record is written: the record keeps the item exactly as
// the player had it, it lies in the box as it went in, and it comes out
// working -- announced to the clients as a fresh entity, which they list the
// way they list any working radio that comes into view.
//
// WHERE THE "IT WAS ON" LIVES: in the item itself. Switched on again inside
// the box, the device's own switch state is what the record's body carries
// (OnStoreSave writes it), so it survives the box closing, a restart and the
// bridge with nothing new on the wire. Keeping it switched off in the box
// instead would need a flag of its own in the record, and the record's
// format is the bridge's.
//
// A HELD OPERATION HAS NOT HAPPENED (the rule of OZS_Waiting). The item is
// still the player's: in their inventory, in their save, announced. So
//   . nothing can be lost or duplicated by the wait -- the crossing itself is
//     unchanged and still runs whole in one frame;
//   . the item is NOT locked. The engine offers no server-side lock on an
//     item in a player's own inventory (a reservation is a client-side thing
//     in multiplayer: GameInventory.AddInventoryReservationEx returns true on
//     a server and does nothing). Whatever happens to it in the wait -- moved,
//     dropped, picked up by somebody, switched on again, a working device put
//     into it -- calls the deposit off: the devices are switched on again and
//     the player is told (RunHeld);
//   . whatever ends the wait early -- the player closing the screen, logging
//     out, dying, the session failing or ending, the mission stopping --
//     switches the devices on again first (Restore), so nothing is left off.
class OZS_Quiet
{
    // The operation, as it came in (OZS_Waiting's fields).
    string m_Uid;
    int m_Op;
    int m_Handle;
    int m_Other;
    int m_NetLow;
    int m_NetHigh;
    int m_Lt;
    int m_Slot;
    int m_Row;
    int m_Col;
    int m_Flip;
    // The player's item, and the devices in it this switched off.
    EntityAI m_Item;
    ref array<EntityAI> m_Off;
    // RADIOS WITHOUT A SWITCH OF THEIR OWN: a transmitter with no energy
    // manager, powered by the item it is fitted to and switched by another mod
    // straight through the engine (a PDA's radio board is one). The game client
    // lists it like any radio, so it goes quiet the same way -- through the
    // engine's own calls -- and what it was is kept to be given back: 1 on,
    // 2 receiving. (Broadcasting is not given back: a radio is not left talking
    // inside a box; whoever holds its push-to-talk opens it again.)
    ref array<ItemTransmitter> m_Hushed;
    ref array<int> m_HushedWas;
    // GetTickTime() from which the operation may run.
    float m_Due;
    protected string m_Type;
    // Where the item stood when it went quiet, field by field: a location
    // keeps references to its parent and its item, and this outlives the
    // frame that made it (see OZS_Handover).
    protected int m_WasType;
    protected EntityAI m_WasParent;
    protected int m_WasSlot;
    protected int m_WasRow;
    protected int m_WasCol;
    protected bool m_WasFlip;
    protected vector m_WasPos;
    protected bool m_Restored;

    void OZS_Quiet(string uid, int op, int handle, int other, int netLow, int netHigh, int lt, int slot, int row, int col, int flip, EntityAI item)
    {
        m_Uid = uid;
        m_Op = op;
        m_Handle = handle;
        m_Other = other;
        m_NetLow = netLow;
        m_NetHigh = netHigh;
        m_Lt = lt;
        m_Slot = slot;
        m_Row = row;
        m_Col = col;
        m_Flip = flip;
        m_Item = item;
        m_Off = new array<EntityAI>();
        m_Hushed = new array<ItemTransmitter>();
        m_HushedWas = new array<int>();
        m_Restored = false;
        m_Type = "";
        if (item)
            m_Type = item.GetType();
        Remember();
    }

    string ItemType()
    {
        return m_Type;
    }

    bool Restored()
    {
        return m_Restored;
    }

    // ---- what works ---------------------------------------------------------

    // Everything in the tree that works now. `devices`: switched on, not
    // passive (a battery is a source, not a device), and powered -- a device
    // switched on without the power to work has already been seen to stop by
    // every client and is left alone. `radios`: a transmitter with no energy
    // manager that the engine has on, listening or talking (see m_Hushed).
    static void Working(EntityAI e, array<EntityAI> devices, array<ItemTransmitter> radios)
    {
        if (!e || e.IsSetForDeletion())
            return;
        ComponentEnergyManager em = e.GetCompEM();
        if (em && !em.IsPassive() && em.IsSwitchedOn() && em.IsWorking())
            devices.Insert(e);
        ItemTransmitter t = ItemTransmitter.Cast(e);
        if (t && !em && (t.IsOn() || t.IsReceiving() || t.IsBroadcasting()))
            radios.Insert(t);
        GameInventory inv = e.GetInventory();
        if (!inv)
            return;
        int ac = inv.AttachmentCount();
        for (int a = 0; a < ac; a++)
            Working(inv.GetAttachmentFromIndex(a), devices, radios);
        CargoBase cargo = inv.GetCargo();
        if (cargo)
        {
            int cc = cargo.GetItemCount();
            for (int c = 0; c < cc; c++)
                Working(cargo.GetItem(c), devices, radios);
        }
    }

    // Nothing in the item works now. False also when something works that
    // was not there when it went quiet, or was switched on again in the wait.
    bool Quiet()
    {
        array<EntityAI> devices = new array<EntityAI>();
        array<ItemTransmitter> radios = new array<ItemTransmitter>();
        Working(m_Item, devices, radios);
        return devices.Count() == 0 && radios.Count() == 0;
    }

    void SwitchOff()
    {
        for (int i = 0; i < m_Off.Count(); i++)
        {
            EntityAI d = m_Off.Get(i);
            if (d && d.GetCompEM())
                d.GetCompEM().SwitchOff();
        }
        for (int k = 0; k < m_Hushed.Count(); k++)
        {
            ItemTransmitter t = m_Hushed.Get(k);
            int was = 0;
            if (t)
            {
                if (t.IsOn())
                    was = was + 1;
                if (t.IsReceiving())
                    was = was + 2;
                t.EnableBroadcast(false);
                t.EnableReceive(false);
                t.SwitchOn(false);
            }
            m_HushedWas.Insert(was);
        }
    }

    // On again, what this switched off: once, whoever asks first, and only
    // what is still there and still off -- a device the player switched on
    // again in the wait is theirs already.
    void Restore()
    {
        if (m_Restored)
            return;
        m_Restored = true;
        int back = 0;
        for (int i = 0; i < m_Off.Count(); i++)
        {
            EntityAI d = m_Off.Get(i);
            if (!d || d.IsSetForDeletion())
                continue;
            ComponentEnergyManager em = d.GetCompEM();
            if (!em || em.IsSwitchedOn())
                continue;
            em.SwitchOn();
            back++;
        }
        int heard = 0;
        for (int k = 0; k < m_Hushed.Count(); k++)
        {
            ItemTransmitter t = m_Hushed.Get(k);
            if (!t || t.IsSetForDeletion() || k >= m_HushedWas.Count())
                continue;
            int was = m_HushedWas.Get(k);
            if ((was & 1) != 0 && !t.IsOn())
                t.SwitchOn(true);
            if ((was & 2) != 0 && !t.IsReceiving())
                t.EnableReceive(true);
            heard++;
        }
        OZ_Log.Dbg("storage: proxy: " + m_Type + ": " + back.ToString() + " of " + m_Off.Count().ToString() + " device(s) and " + heard.ToString() + " of " + m_Hushed.Count().ToString() + " radio(s) on again");
    }

    // ---- where it is --------------------------------------------------------

    protected void Remember()
    {
        m_WasType = -1;
        m_WasParent = null;
        if (!m_Item)
            return;
        m_WasPos = m_Item.GetPosition();
        InventoryLocation loc = new InventoryLocation();
        if (!m_Item.GetInventory() || !m_Item.GetInventory().GetCurrentInventoryLocation(loc))
            return;
        m_WasType = loc.GetType();
        m_WasParent = loc.GetParent();
        m_WasSlot = loc.GetSlot();
        m_WasRow = loc.GetRow();
        m_WasCol = loc.GetCol();
        m_WasFlip = loc.GetFlip();
    }

    // Still where it stood when it went quiet: the same place in the same
    // container, or the same spot on the ground.
    bool StillThere()
    {
        if (!m_Item || m_Item.IsSetForDeletion() || m_WasType < 0)
            return false;
        InventoryLocation loc = new InventoryLocation();
        if (!m_Item.GetInventory() || !m_Item.GetInventory().GetCurrentInventoryLocation(loc))
            return false;
        if (loc.GetType() != m_WasType)
            return false;
        if (m_WasType == InventoryLocationType.GROUND)
            return vector.Distance(m_Item.GetPosition(), m_WasPos) < 0.05;
        if (!m_WasParent || loc.GetParent() != m_WasParent)
            return false;
        if (m_WasType == InventoryLocationType.ATTACHMENT)
            return loc.GetSlot() == m_WasSlot;
        if (m_WasType == InventoryLocationType.CARGO)
            return loc.GetRow() == m_WasRow && loc.GetCol() == m_WasCol && loc.GetFlip() == m_WasFlip;
        // The hands and the rest: the parent is the place.
        return true;
    }

    // `e` is this item, inside it, or holds it.
    bool Overlaps(EntityAI e)
    {
        if (!e || !m_Item || m_Restored)
            return false;
        return Under(e, m_Item) || Under(m_Item, e);
    }

    // `e` is `top`, or somewhere inside it.
    static bool Under(EntityAI e, EntityAI top)
    {
        EntityAI at = e;
        while (at)
        {
            if (at == top)
                return true;
            at = at.GetHierarchyParent();
        }
        return false;
    }

    // In this player's inventory now (a held deposit from the ground is not).
    bool CarriedBy(Man player)
    {
        if (!player || !m_Item)
            return false;
        return m_Item.GetHierarchyRootPlayer() == player;
    }

    // ---- the operation ------------------------------------------------------

    // Asked where an operation that takes an item INTO the box would run
    // (OZS_Ops.Run: OP_IN and OP_XSWAP). True means it is held -- or refused --
    // and there is nothing more to do now; false, that it runs at once as it
    // always did: the wait is off, nothing in the item works, or the operation
    // is going to refuse anyway.
    static bool Hold(OZS_Session s, OZS_Watcher w, int op, int handle, int other, int netLow, int netHigh, int lt, int slot, int row, int col, int flip)
    {
        int wait = OZS_Settings.Get().SwitchOffWaitMs;
        if (wait <= 0)
            return false;
        EntityAI e = EntityAI.Cast(GetGame().GetObjectByNetworkId(netLow, netHigh));
        if (!e)
            return false;
        // ASKED BEFORE ANYTHING IS SWITCHED OFF. The item arrives as a network
        // id, so a crafted message could name a radio in somebody else's
        // hands, and the wait would switch it off for them. Not theirs to put
        // away: nothing is touched, and the operation refuses as it did.
        PlayerBase player = PlayerBase.Cast(w.Player());
        if (!player || !OZS_Boundary.Reachable(player, e))
            return false;
        // ONE DEPOSIT PER ITEM, and nothing from inside one that is waiting --
        // or around it: its devices are off already, so it would go in at once,
        // before the clients have seen them stop.
        if (OZS_Proxies.Get().Holding(e))
        {
            w.No(handle, "#STR_OZS_QUIET_BUSY", s.m_Version);
            return true;
        }
        array<EntityAI> on = new array<EntityAI>();
        array<ItemTransmitter> airs = new array<ItemTransmitter>();
        Working(e, on, airs);
        if (on.Count() == 0 && airs.Count() == 0)
            return false;
        // A record that cannot take the turn is not waited for: Ready ends
        // the session when the bridge is down, and nothing is switched off.
        if (!OZS_Commit.Ready(s))
            return true;
        OZS_Quiet q = new OZS_Quiet(w.m_Uid, op, handle, other, netLow, netHigh, lt, slot, row, col, flip, e);
        for (int i = 0; i < on.Count(); i++)
            q.m_Off.Insert(on.Get(i));
        for (int k = 0; k < airs.Count(); k++)
            q.m_Hushed.Insert(airs.Get(k));
        q.SwitchOff();
        q.m_Due = GetGame().GetTickTime() + wait * 0.001;
        s.m_Quiet.Insert(q);
        OZ_Log.Dbg("storage: proxy: " + e.GetType() + " waits " + wait.ToString() + " ms with " + on.Count().ToString() + " device(s) and " + airs.Count().ToString() + " radio(s) switched off before it goes into " + s.m_Id);
        return true;
    }

    // The wait is over and the wire is free: the operation runs, if the item
    // is as it was left. Otherwise it is called off -- see the header.
    static void RunHeld(OZS_Session s, OZS_Watcher w, OZS_Quiet q)
    {
        // Called off already, by whatever ended the wait: the devices are on.
        if (q.Restored())
            return;
        PlayerBase player = PlayerBase.Cast(w.Player());
        string why = "";
        if (!player)
            why = "the player is not here";
        else if (!q.StillThere())
            why = "it was moved";
        else if (!OZS_Boundary.Reachable(player, q.m_Item))
            why = "it is no longer theirs to put away";
        else if (!q.Quiet())
            why = "something in it works again";
        if (why != "")
        {
            OZ_Log.Info("storage: proxy: " + w.m_Uid + "'s " + q.ItemType() + " did not go into " + s.m_Id + " (" + why + " while it waited switched off); its devices are switched on again");
            q.Restore();
            w.No(q.m_Handle, "#STR_OZS_QUIET_CHANGED", s.m_Version);
            return;
        }
        // THE RECORD MUST BE ABLE TO TAKE THE TURN BEFORE THE ITEM LEAVES THE
        // PLAYER -- the question StackOut asks first, for the same reason: the
        // bridge may have gone in the wait, and an item moved into an
        // authority whose letter cannot go goes down with the authority.
        // Ready ends the session; the item stays with the player, on again.
        if (!OZS_Commit.Ready(s))
        {
            q.Restore();
            return;
        }
        if (q.m_Op == OZS_Const.OP_XSWAP)
            OZS_Boundary.Across(s, w, q.m_Handle, q.m_NetLow, q.m_NetHigh, q);
        else
            OZS_Boundary.In(s, w, q.m_NetLow, q.m_NetHigh, q.m_Other, q.m_Lt, q.m_Slot, q.m_Row, q.m_Col, q.m_Flip, q);
        // An operation that stopped before the item left the clients' view
        // left it with the player: on again. After the crossing this does
        // nothing -- In has switched them on already.
        q.Restore();
    }
}
