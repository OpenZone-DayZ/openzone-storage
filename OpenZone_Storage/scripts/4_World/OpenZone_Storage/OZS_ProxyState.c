// What of an item's state its proxy is given beyond the place, the quantity,
// the rounds and the health -- and the one door through which a proxy may
// take it.
//
// WHY. A proxy is made on the client from a row, and an entity made fresh
// starts from its config: a baked fish was drawn raw in the box, a hot one
// cold, a canteen of gasoline as the canteen's default liquid, a blood bag
// with the wrong group (owner, 2026-11-19). The server never lost any of it:
// the record keeps the whole OnStoreSave, and a take-out moves the
// authority's own entity. Only the picture was wrong.
//
// THE UNIVERSAL HALF IS THE GAME'S OWN. EntityAI.GetVariablesFloat on the
// server and TransferVariablesFloat on the client are how vanilla copies an
// item's state when it replaces one item with another
// (MiscGameplayFunctions.TransferEntityVariables). They carry the variable
// mask and only what differs from the config: temperature and frozen, wet,
// liquid type, colour, cleanness -- and whatever a mod adds through
// SerializeNumericalVars, which is the extension point the game gives mods
// for exactly this. Nothing is named here field by field.
//
// THE DOOR. Every setter those call (SetTemperatureDirect, SetWet,
// SetLiquidType, SetCleanness) asks IsServerCheck, which on a multiplayer
// client refuses, logs an Error and returns. The proxy then keeps its
// defaults with nothing said -- the same trap `SetQuantity` set on
// 2026-09-25, on every field at once. A proxy has no server copy to diverge
// from, so letting it write into itself is honest; the door is opened only
// for the one entity being dressed (and the entities inside it, which a
// thawing bottle soaks), only for the duration of Apply, and only on the
// client. Everything else on the client keeps the game's own answer.
//
// THE DOOR IS ON ItemBase, NOT ON EntityAI, where IsServerCheck is declared:
// EntityAI is an engine class and cannot be modded at all ("Engine class
// 'EntityAI' cannot be modded" in 3_Game, "Unknown type 'EntityAI'" in
// 4_World; measured 2026-11-19). Every proxy is an item, and the setters call
// IsServerCheck on `this`, so the override on ItemBase is the one they reach.
//
// THE HOOK, for state the game keeps outside that channel: the food stage
// (netsynced, and drawn by UpdateVisualsEx, which the server runs and the
// engine replicates as textures -- a proxy gets neither). An item appends
// numbers in OZS_WriteProxyState and reads the same count in the same order
// in OZS_ReadProxyState, calling super first in both: the rule of
// SerializeNumericalVars. Another kind of state is one more override, not
// another field on the wire.
//
// NOT THE BLOB (design 2026-09-24, §10.2): another mod's OnStoreLoad would
// run on a client in a context it was never written for. It would not even
// work without this door: ItemBase.OnStoreLoad sets the same variables
// through the same setters.
class OZS_ProxyState
{
    // The proxy being dressed, on the client, inside Apply only. Null the
    // rest of the time, and always on a server.
    protected static EntityAI s_Dressing;

    // What Describe (server) or Apply (client) has cost since the last
    // TakeMs, in TickCount ticks (10 MHz). The open logs print it beside the
    // whole snapshot and the whole build, so the price of the item state is
    // a number in every open, not a guess (owner, 2026-11-19).
    protected static int s_Ticks;

    static float TakeMs()
    {
        float ms = s_Ticks / 10000.0;
        s_Ticks = 0;
        return ms;
    }

    // Asked by IsServerCheck: may `e` take a value on this client now? Only
    // the proxy being dressed, and what is inside it.
    static bool Opens(EntityAI e)
    {
        if (!s_Dressing || !e)
            return false;
        EntityAI at = e;
        while (at)
        {
            if (at == s_Dressing)
                return true;
            at = at.GetHierarchyParent();
        }
        return false;
    }

    // Server: the row gets the item's state. READ ONLY: nothing here writes
    // to the authority's entity. An earlier version took the quantity bit
    // out of the item's mask and put it back in the same frame; had it ever
    // not come back, the next record would have dropped the quantity and the
    // item would have returned with its config's -- a quarter of a canteen
    // coming back full (owner's review, 2026-11-19). The quantity now travels
    // in `vars` like the rest and is parked on the client instead (Apply).
    static void Describe(EntityAI e, OZS_Row r)
    {
        int t0 = TickCount(0);
        array<float> vars = e.GetVariablesFloat();
        // An empty mask says "all defaults", which a fresh proxy already is.
        if (vars && vars.Count() > 1)
        {
            // GetVariablesFloat answers with a SHARED cached array; the next
            // item's call would overwrite this one's numbers in place.
            r.vars = new array<float>();
            r.vars.Copy(vars);
        }
        ItemBase item = ItemBase.Cast(e);
        if (item)
        {
            array<float> extra = new array<float>();
            item.OZS_WriteProxyState(extra);
            if (extra.Count() > 0)
                r.extra = extra;
        }
        s_Ticks += TickCount(t0);
    }

    // Client: the proxy takes it. Called from OZS_Mirror.Dress before the
    // quantity, so a bottle's quantity hooks already see its liquid.
    static void Apply(EntityAI e, OZS_Row r)
    {
        bool hasVars = r.vars && r.vars.Count() > 1;
        bool hasExtra = r.extra && r.extra.Count() > 0;
        if (!hasVars && !hasExtra)
            return;
        int t0 = TickCount(0);
        s_Dressing = e;
        ItemBase item = ItemBase.Cast(e);
        if (hasVars)
        {
            // THE QUANTITY IS PARKED, NOT SET. Under SetStoreLoad(true) the
            // game's own DeSerializeNumericalVars puts the quantity into the
            // store-load slot instead of calling SetQuantity (itembase.c,
            // `m_IsStoreLoad`), which is how a load avoids SetQuantity's
            // destroy-on-min and its OnQuantityChanged. The slot is emptied
            // straight after, or the next SetQuantity would take itself for a
            // load; Dress then sets the quantity by the path it always used.
            // A mod that asks IsStoreLoad() in its own DeSerializeNumericalVars
            // sees a load, which is what this is: restored state, not play.
            bool wasStoreLoad = false;
            if (item)
            {
                wasStoreLoad = item.IsStoreLoad();
                item.SetStoreLoad(true);
            }
            // DeSerializeNumericalVars eats the array as it reads it; the row
            // stays whole for whoever reads it next.
            array<float> vars = new array<float>();
            vars.Copy(r.vars);
            e.TransferVariablesFloat(vars);
            if (item)
            {
                item.SetStoreLoad(wasStoreLoad);
                item.SetStoreLoadedQuantity(float.LOWEST);
            }
        }
        if (item && hasExtra)
            item.OZS_ReadProxyState(new OZS_StateCursor(r.extra));
        s_Dressing = null;
        s_Ticks += TickCount(t0);
    }
}

// Reads `extra` back in the order it was written. Past the end it answers
// with the caller's default, so a reader asks for exactly what it wrote and
// a short list costs the picture, never the read.
class OZS_StateCursor
{
    protected ref array<float> m_Values;
    protected int m_At;

    void OZS_StateCursor(array<float> values)
    {
        m_Values = values;
        m_At = 0;
    }

    float Next(float missing)
    {
        if (!m_Values || m_At >= m_Values.Count())
            return missing;
        float v = m_Values.Get(m_At);
        m_At++;
        return v;
    }

    int NextInt(int missing)
    {
        return Math.Round(Next(missing));
    }
}

modded class ItemBase
{
    // The door (see the top of this file).
    override bool IsServerCheck(bool allow_client)
    {
        if (OZS_ProxyState.Opens(this))
            return true;
        return super.IsServerCheck(allow_client);
    }

    // Append what a proxy needs and the game's numerical variables do not
    // carry. Call super first; read it back in OZS_ReadProxyState in the same
    // order.
    void OZS_WriteProxyState(array<float> into)
    {
    }

    void OZS_ReadProxyState(OZS_StateCursor from)
    {
    }
}

modded class Edible_Base
{
    // THE FOOD STAGE. On the server it is a netsynced field and the visuals
    // follow it there (OnFoodStageChange -> UpdateVisualsEx, the engine
    // replicates the textures). A proxy hears neither, so the stage is
    // carried here and set through ChangeFoodStage, which runs the same
    // UpdateVisualsEx on this side.
    override void OZS_WriteProxyState(array<float> into)
    {
        super.OZS_WriteProxyState(into);
        int stage = FoodStageType.NONE;
        if (GetFoodStage())
            stage = GetFoodStageType();
        into.Insert(stage);
    }

    override void OZS_ReadProxyState(OZS_StateCursor from)
    {
        super.OZS_ReadProxyState(from);
        int stage = from.NextInt(FoodStageType.NONE);
        if (stage <= FoodStageType.NONE || stage >= FoodStageType.COUNT)
            return;
        if (!GetFoodStage() || GetFoodStageType() == stage)
            return;
        ChangeFoodStage(stage);
    }
}
