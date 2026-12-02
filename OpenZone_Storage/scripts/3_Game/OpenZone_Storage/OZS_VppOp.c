// The storage module of the OpenZone window in VPP: the admin section's name and
// its ops, one spelling for the server (OZS_AdminSection) and for the window's
// pages (scripts/5_Mission/VPP, compiled only where VPP is loaded). A string typed
// twice drifts apart without a word. Design: docs/specs/2026-12-01-openzone-storage-vpp-design.md.
class OZS_VppOp
{
    static const string SECTION   = "storage";
    // The configuration file in the core's admin console: Ядро's shared page
    // «Файли конфігів» lists it under the module of this owner.
    static const string CFG_NAME  = "storage_settings";
    static const string CFG_OWNER = "storage";

    // Asked of the bridge (its route v1/storage/vpp): what lives in SQL.
    static const string LIST      = "list";
    static const string BOX       = "box";
    static const string HISTORY   = "history";
    static const string DIFF      = "diff";
    static const string PARKED    = "parked";
    static const string FIND      = "find";
    static const string PLAYER    = "player";
    static const string JOURNAL   = "journal";
    static const string HEALTH    = "health";
    static const string LABEL     = "label";
    static const string GIVE      = "give";
    static const string EMPTY     = "empty";
    static const string EDIT      = "edit";
    static const string SHELVE    = "shelve";
    static const string MOVE      = "move";
    static const string ROLLBACK  = "rollback";
    static const string RESTORE   = "restore";
    static const string UNSTICK   = "unstick";
    static const string ARCHIVE   = "archive";
    static const string UNPARK    = "unpark";
    static const string DISCARD   = "discard";

    // Done by the game server itself: what lives in the world.
    static const string LIVE      = "live";
    static const string REPORT    = "report";
    static const string CLOSE     = "close";
    static const string REMOVE    = "remove";
    static const string TELEPORT  = "teleport";
    static const string MOVEHERE  = "movehere";
    static const string KIT       = "kit";
    static const string PLACENEW  = "placenew";
    static const string ONLINE    = "online";
    static const string FACTS     = "facts";

    // The route of the bridge the relayed ops go to.
    static const string ROUTE     = "v1/storage/vpp";

    // The admin's name in the bridge's journal: the site tells the window's lines
    // by this ending.
    static const string ADMIN_TAIL = " (VPP)";

    // An op that changes nothing: the window keeps it out of its journal and the
    // server does not tell the other admins about it.
    static bool IsRead(string op)
    {
        if (op == LIST || op == BOX || op == HISTORY || op == DIFF || op == PARKED)
            return true;
        if (op == FIND || op == PLAYER || op == JOURNAL || op == HEALTH)
            return true;
        return op == LIVE || op == REPORT || op == ONLINE || op == FACTS;
    }

    // An op the bridge answers. The rest the game server does by itself.
    static bool IsRelayed(string op)
    {
        if (op == LIST || op == BOX || op == HISTORY || op == DIFF || op == PARKED)
            return true;
        if (op == FIND || op == PLAYER || op == JOURNAL || op == HEALTH || op == LABEL)
            return true;
        if (op == GIVE || op == EMPTY || op == EDIT || op == SHELVE || op == MOVE)
            return true;
        if (op == ROLLBACK || op == RESTORE || op == UNSTICK || op == ARCHIVE)
            return true;
        return op == UNPARK || op == DISCARD;
    }

    // The four boxes a new one may be made as, and the five kits an admin hands out.
    static bool IsBoxClass(string cls)
    {
        if (cls == "OZ_StorageBox_Small" || cls == "OZ_StorageBox_Medium")
            return true;
        return cls == "OZ_StorageBox_Large" || cls == "OZ_StorageBox_Fridge";
    }

    static bool IsKitClass(string cls)
    {
        if (cls == "OZ_StorageBoxKit_Small" || cls == "OZ_StorageBoxKit_Medium")
            return true;
        if (cls == "OZ_StorageBoxKit_Large" || cls == "OZ_StorageBoxKit_Fridge")
            return true;
        return cls == "OZ_StashAnchorKit";
    }

    // A refusal's code (the bridge's, or the server's own) as the key of the
    // sentence the window's journal shows. A code the table does not know reads as
    // "other": a key that does not exist would show as itself.
    static string ErrorKey(string code)
    {
        string c = code;
        c.ToUpper();
        array<string> known = {"UNKNOWN_BOX", "UNKNOWN_TARGET", "TARGET_OPEN", "BOX_OPEN", "STALE", "NO_ROOM", "NO_ROOM_TARGET", "TARGET_ABSENT", "IN_WORLD", "NO_BOOT", "NO_LOCKER", "NOT_OPEN", "UNKNOWN_PARKED", "EMPTY_SOURCE", "BAD_CLASS", "BAD_ARGS", "HAS_STATE", "SAME_BOX", "GONE", "OFF", "UNKNOWN_OP", "NO_BRIDGE", "NO_BOX", "IN_USE", "NOT_CLOSED", "NOTHING_TO_CLOSE", "STILL_HERE", "BAD_KIT", "NOT_ONLINE", "NO_PLAYER", "NO_SPOT", "CREATE_FAILED"};
        if (known.Find(c) == -1)
            c = "OTHER";
        return "STR_OZS_VPP_E_" + c;
    }
}
