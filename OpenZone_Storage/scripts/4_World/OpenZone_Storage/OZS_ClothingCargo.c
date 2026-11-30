// Clothing hung in a storage box keeps working pockets.
//
// THE RULE THIS WIDENS. Vanilla clothing refuses cargo unless it is lying
// loose or worn by a person -- literally:
//
//     // 4_world/entities/itembase/clothing_base.c:66
//     bool CanReceiveItemIntoCargoClothingConditions(EntityAI item)
//     {
//         EntityAI hierarchyParent = GetHierarchyParent();
//         return !hierarchyParent || hierarchyParent.IsMan() || SmershException(hierarchyParent);
//     }
//
// A container is not a Man, so a jacket attached to one can be emptied but
// never filled -- taking out is not gated by this method, putting in is. That
// asymmetry is exactly what the owner reported on 2026-09-23: "I can take
// things out, I cannot put them in".
//
// This is NOT the AreChildrenAccessible() depth rule (entityai.c:1662). That
// one is about ancestors sitting in CARGO and it passes here: an attachment
// costs one step of a budget of two. Two separate gates, and the clothing one
// is the one that was shutting the pocket.
//
// THE PRECEDENT. Vanilla makes this exception for its own personal stash in
// the sibling method, same file, line 93:
//
//     if (parent && parent.IsInherited(UndergroundStash))
//         return true;
//
// So a container that is meant to hold a kit is expected to say so. Ours says
// so here, for every storage box -- the personal stash and the shared boxes,
// which hang the same clothing slots since 2026-09-27 -- and nothing else:
// every other parent, and every case that is not a box, falls through to
// vanilla untouched.
//
// Until 2026-09-27 this was the stash's alone, on purpose: the boxes were
// published, and a player-visible rule change there was the owner's call.
// The owner made it the day the boxes got the slots, the first time a
// backpack hung in one of them: "I put a backpack into the clothing slot,
// and then I cannot put anything into its cargo". A slot that takes a kit
// and refuses its pockets is the asymmetry this file exists to remove.
modded class Clothing
{
    override bool CanReceiveItemIntoCargoClothingConditions(EntityAI item)
    {
        if (OZS_HangingInBox())
            return true;
        return super.CanReceiveItemIntoCargoClothingConditions(item);
    }

    // The twin used when the server loads a saved tree back in. Without it the
    // engine would accept a filled jacket into the stash and then drop its
    // contents on the next restart, which is the worst of both answers.
    override bool CanLoadItemIntoCargoClothingConditions(EntityAI item)
    {
        if (OZS_HangingInBox())
            return true;
        return super.CanLoadItemIntoCargoClothingConditions(item);
    }

    // ANYWHERE above this garment, at any depth -- BUT HANGING ALL THE WAY.
    // A vest hangs in the box's Vest slot, its pouches hang on the vest, and
    // something could hang on those in turn: the pouches' own parent is the
    // vest, which is no more a Man than the stash is, so a check of the
    // DIRECT parent alone would allow the vest and refuse the pouches.
    // Vanilla's SmershException walks exactly one step up for its own version
    // of this shape; this walks the chain to its top, so there is no depth
    // here to get wrong and none to raise later.
    //
    // EVERY STEP OF THAT CHAIN MUST BE A SLOT (2026-11-30, a player report:
    // "a garment lying in the stash's cells takes things into its pockets,
    // while a garment with something in it cannot be put into the cells at
    // all"). Until then this asked only whether the top of the chain was a
    // box, and a garment LYING in the box's grid passed as well: the server's
    // own check of a move (OZS_Ops.Welcome) asks the holder's
    // CanReceiveItemIntoCargo, which lands here, and was told yes. Vanilla
    // keeps such pockets shut anywhere but on a body, and its other half --
    // a filled garment refused by the grid (Clothing.CanPutInCargo, the
    // garment's own side, which this file never touched) -- went on
    // refusing, hence the one-way door. A step through a cargo, at any depth,
    // now gets vanilla's answer: a jacket in the grid, a jacket in a
    // backpack hanging on the Back slot, the pouches of a vest in the grid.
    //
    // WHAT IS ALREADY THERE STAYS WHERE IT IS. Players filled such pockets
    // while the door was open, and a box being BUILT from its record -- the
    // authority on the server (the open job), a player's mirror on the client
    // (OZS_Mirror, between Begin and End) -- has to take that record as it is
    // written: the mirror makes every child inside its holder where the
    // holder already lies, and the engine asks the holder's gate as it does,
    // so a strict answer there would leave those things out of the player's
    // screen while the server still holds them. While the box is restoring
    // the answer is the old one; a player's own move is what is refused.
    // Taking things out of such a garment was never gated and still is not.
    // Items that are not clothing -- a first-aid kit, an ammo box, a case --
    // never come through here at all: a filled one goes into the grid as it
    // always did.
    //
    // The engine's own limit still applies on top and is not ours to widen:
    // AreChildrenAccessible() (entityai.c:1662) spends a budget of
    // INVENTORY_MAX_REACHABLE_DEPTH_ATT = 2 attachment steps, so
    // box -> garment -> pouch is reachable and a fourth level is not -- on
    // a player's own body exactly as here.
    //
    // OZ_StorageBox is the stash's parent class, so one cast covers the
    // stash, the three shared boxes, and their invisible authorities and
    // client-side mirrors, which are boxes of the same classes.
    protected bool OZS_HangingInBox()
    {
        EntityAI e = this;
        bool hanging = true;
        InventoryLocation where = new InventoryLocation();
        while (e.GetHierarchyParent())
        {
            if (!e.GetInventory() || !e.GetInventory().GetCurrentInventoryLocation(where))
                hanging = false;
            else if (where.GetType() != InventoryLocationType.ATTACHMENT)
                hanging = false;
            e = e.GetHierarchyParent();
        }
        OZ_StorageBox box = OZ_StorageBox.Cast(e);
        if (!box)
            return false;
        if (box.OZS_IsRestoring())
            return true;
        return hanging;
    }
}
