// The storage module's card on Ядро › Огляд (the core's OZ_AdminFacts, VPP
// rework 2026-11-12, design §4.3). The module has no pages in the window --
// boxes are run from the game and the bridge -- so the card says what is
// placed, what is open and whether the bridge has answered the boot exchange.
// Its settings are read at the start only: "reload every module" leaves them.
class OZS_Facts : OZ_AdminFactsProvider
{
    override void Fill(OZ_AdminModuleCard card)
    {
        OZS_Controller c = OZS_Controller.Get();
        card.Id = "storage";
        card.Name = "#STR_OZS_MODULE";
        card.Pages = 0;
        card.Problems = OZ_ConfigProblems.Of(OZS_Const.SETTINGS_TAG);
        card.Add("#STR_OZS_FACT_BOXES", c.BoxCount().ToString());
        card.Add("#STR_OZS_FACT_OPEN", c.OpenCount().ToString());
        string boot = "#STR_OZS_FACT_BOOT_WAIT";
        if (c.BootDone())
            boot = "#STR_OZS_FACT_BOOT_DONE";
        card.Add("#STR_OZS_FACT_BRIDGE", boot);
    }

    override bool Reload(array<string> said)
    {
        said.Insert("#STR_OZS_FACT_RESTART");
        return false;
    }
}
