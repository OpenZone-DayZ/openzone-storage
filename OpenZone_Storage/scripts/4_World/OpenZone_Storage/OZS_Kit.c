// The kits: what a player carries and deploys into a stationary box -- or, the
// last of them, into the locker of a personal stash. The vanilla placement path
// is used as is (ActionTogglePlaceObject shows the hologram, the
// next/previous-action inputs turn it by 15 degrees, ActionDeployObject holds
// for GetDeployTime seconds); on completion the kit creates its thing where the
// hologram stood and the action deletes the kit (IsBasebuildingKit). The
// hologram projects the class "<kit>Placing", which carries the model and the
// hologram material in config.
class OZ_StorageBoxKit_Base : ItemBase
{
    // What this kit becomes; each kit overrides it.
    string OZS_BoxType()
    {
        return "";
    }

    override bool IsBasebuildingKit()
    {
        return true;
    }

    override bool IsDeployable()
    {
        return true;
    }

    override bool CanProxyObstruct()
    {
        return false;
    }

    override float GetDeployTime()
    {
        return OZS_Const.DEPLOY_SECONDS;
    }

    override string GetDeploySoundset()
    {
        return "putDown_FenceKit_SoundSet";
    }

    override string GetLoopDeploySoundset()
    {
        return "Shelter_Site_Build_Loop_SoundSet";
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(ActionTogglePlaceObject);
        AddAction(ActionDeployObject);
    }

    override void OnPlacementComplete(Man player, vector position = "0 0 0", vector orientation = "0 0 0")
    {
        super.OnPlacementComplete(player, position, orientation);
        if (!g_Game.IsServer())
            return;
        string type = OZS_BoxType();
        EntityAI made = EntityAI.Cast(g_Game.CreateObjectEx(type, GetPosition(), ECE_PLACE_ON_SURFACE));
        if (!made)
        {
            OZ_Log.Error("storage: kit " + GetType() + " could not create " + type + " at " + position.ToString());
            return;
        }
        made.SetPosition(position);
        made.SetOrientation(orientation);
        made.SetLifetime(OZS_Const.BOX_LIFETIME);
        string who = "a player";
        PlayerBase pb = PlayerBase.Cast(player);
        if (pb)
            who = OZS_Controller.Who(pb);
        string uid = OZS_Controller.Uid(pb);
        OZS_Placed(made, uid, who);
        // The kit stays invisible until the deploy action deletes it.
        HideAllSelections();
    }

    // WHAT IS SAID ABOUT IT, once it stands where the hologram stood. A box is
    // announced here, by the kit: nobody else knows who placed it.
    protected void OZS_Placed(EntityAI made, string uid, string who)
    {
        OZ_StorageBox box = OZ_StorageBox.Cast(made);
        if (!box)
            return;
        string id = box.OZS_GetId();
        string type = box.GetType();
        vector at = box.GetPosition();
        OZ_Log.Info("storage: " + who + " placed " + type + " id=" + id + " at " + at.ToString());
        string spot = at.ToString(false);
        OZS_Audit.Log("placed", id, uid, who, type, 0, -1, -1, "", spot);
    }
}

class OZ_StorageBoxKit_Small : OZ_StorageBoxKit_Base
{
    override string OZS_BoxType()
    {
        return "OZ_StorageBox_Small";
    }
}

class OZ_StorageBoxKit_Medium : OZ_StorageBoxKit_Base
{
    override string OZS_BoxType()
    {
        return "OZ_StorageBox_Medium";
    }
}

class OZ_StorageBoxKit_Large : OZ_StorageBoxKit_Base
{
    override string OZS_BoxType()
    {
        return "OZ_StorageBox_Large";
    }
}

// The large kit that becomes the fridge instead of the hard case.
class OZ_StorageBoxKit_Fridge : OZ_StorageBoxKit_Large
{
    override string OZS_BoxType()
    {
        return "OZ_StorageBox_Fridge";
    }
}

// THE LOCKER OF A PERSONAL STASH FROM A KIT (owner, 2026-11-30), deployed as
// a box is. A locker announces itself, unlike a box: one that appears in a
// running world tells the bridge where it stands and under which key
// (OZS_Controller.RegisterAnchor), whoever made it -- this kit or an admin's
// spawner. So the kit only says who placed it, and the announcement waits a
// frame for the locker to stand where the hologram stood: the kit creates it
// at its own position and moves it after, and a key taken before the move
// would be the key of the spot in the player's hands.
class OZ_StashAnchorKit : OZ_StorageBoxKit_Base
{
    override string OZS_BoxType()
    {
        return "OZ_StashAnchor";
    }

    override protected void OZS_Placed(EntityAI made, string uid, string who)
    {
        OZ_StashAnchor locker = OZ_StashAnchor.Cast(made);
        if (locker)
            locker.OZS_SetPlacedBy(uid, who);
    }
}

// The hologram projections: the box's look, a kit's behaviour, no box logic.
class OZ_StorageBoxKit_SmallPlacing : OZ_StorageBoxKit_Small
{
}

class OZ_StorageBoxKit_MediumPlacing : OZ_StorageBoxKit_Medium
{
}

class OZ_StorageBoxKit_LargePlacing : OZ_StorageBoxKit_Large
{
}

class OZ_StorageBoxKit_FridgePlacing : OZ_StorageBoxKit_Fridge
{
}

class OZ_StashAnchorKitPlacing : OZ_StashAnchorKit
{
}
