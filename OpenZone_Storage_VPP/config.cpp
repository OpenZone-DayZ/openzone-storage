// OpenZone Storage in the OpenZone window of VPP Admin Tools -- an OPTIONAL pbo of
// its own (design docs/specs/2026-12-01-openzone-storage-vpp-design.md).
//
// The module «Сховище» on the window's rail: Скрині й шафки (with the box, its
// versions and the recovery of a lost box as pages reached from the list), Полиця,
// Пошук предмета, Гравці, Мапа, Стан і журнал; Файли конфігів joins by itself.
// The pages ask the admin section "storage" of OpenZone_Storage, which asks the
// bridge for what lives in SQL and does what lives in the world itself.
//
// Glue, as the rest of the series' VPP pages: it requires the storage mod, the core,
// the core's VPP window and VPP itself, all hard. A server without VPP never loads
// it, and the storage mod never requires VPP.
//
// DZM_VPPAdminToolsScripts -- the CfgPatches class of VPP's scripts pbo. The code is
// guarded by AVPPAdminTools and OpenZone_VPP: the engine defines the names of CfgMods
// classes, not of CfgPatches ones.

class CfgPatches
{
    class OpenZone_Storage_VPP
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] =
        {
            "DZ_Data",
            "DZ_Scripts",
            "OpenZone_Core",
            "OpenZone_Storage",
            "OpenZone_VPP",
            "DZM_VPPAdminToolsScripts"
        };
    };
};

class CfgMods
{
    class OpenZone_Storage_VPP
    {
        dir = "OpenZone_Storage_VPP";
        name = "OpenZone Storage VPP Tab";
        author = "OpenZone";
        version = "0.1.0";
        type = "mod";

        dependencies[] = {"Mission"};

        class defs
        {
            class missionScriptModule { value = ""; files[] = {"OpenZone_Storage_VPP/scripts/5_Mission"}; };
        };
    };
};
