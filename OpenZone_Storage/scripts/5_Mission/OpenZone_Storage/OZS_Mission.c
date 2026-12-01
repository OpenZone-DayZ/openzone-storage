// Mission hooks of the storage mod. No `extends` on a modded class.
modded class MissionServer
{
    override void OnInit()
    {
        super.OnInit();
        if (!GetGame() || !GetGame().IsDedicatedServer())
            return;
        OZS_Settings.Load();
        // Before the bridge client starts: the sink names the storage routes
        // neutral, so they never clear the PDA's read cache.
        OZS_Bridge.Subscribe();
    }

    override void OnMissionStart()
    {
        super.OnMissionStart();
        if (!GetGame() || !GetGame().IsDedicatedServer())
            return;
        // The ready line of the stand. The world's entities load after this
        // point; the controller writes the real summary a little later.
        OZS_Controller c = OZS_Controller.Get();
        c.OnMissionStarted();
        // The module's card on Ядро › Огляд (the core's OZ_AdminFacts).
        OZ_AdminFacts.Register(new OZS_Facts());
        // The module's pages in the OpenZone window of VPP ask this section
        // (design 2026-12-01): the registry is emptied at every mission's end, so
        // it is filled again here. The settings file joins Ядро › Файли конфігів
        // once per process: that list is not emptied.
        OZ_AdminRegistry.Register(OZS_VppOp.SECTION, new OZS_AdminSection());
        if (!OZ_AdminCfg.Find(OZS_VppOp.CFG_NAME))
            OZ_AdminCfg.Register(OZS_VppOp.CFG_NAME, OZS_Const.SETTINGS, new OZS_SettingsApplier(), OZS_VppOp.CFG_OWNER);
        OZ_Log.Info("storage loaded: boxes=" + c.BoxCount() + " open=" + c.OpenCount());
    }

    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);
        if (GetGame() && GetGame().IsDedicatedServer())
        {
            OZS_Controller.Get().OnFrame(timeslice);
            OZS_Proxies.Get().OnFrame(timeslice);
        }
    }

    override void OnMissionFinish()
    {
        if (GetGame() && GetGame().IsDedicatedServer())
        {
            // Before anything else: from here the world is coming down, and
            // every box the engine deletes is teardown and not a removal, so
            // EEDelete must not mark their stores as orphaned.
            OZS_Controller.SetShuttingDown(true);
            // The proxy sessions go first and write nothing: SQL is current to
            // the last committed turn, which is the whole point of committing
            // per turn (design 2026-09-24 §7, §9).
            OZS_Proxies.Get().EndAll();
            OZS_Proxies.Reset();
            OZS_Authority.Reset();
            OZS_Controller.Get().CloseAll();
            OZS_Controller.Reset();
        }
        super.OnMissionFinish();
    }
}
