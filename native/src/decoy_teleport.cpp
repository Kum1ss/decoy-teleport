#include "decoy_teleport.h"
#include <cstring>
#include <cstdio>

// ── Globals ───────────────────────────────────────────────────────────────────
DecoyTeleport g_DecoyTeleport;
PLUGIN_EXPOSE(DecoyTeleport, g_DecoyTeleport);

static IUtilsApi* g_pUtils = nullptr;

// ── decoy_started handler ─────────────────────────────────────────────────────
// Port of the C# OnDecoyStarted, step by step.
// Registered through IUtilsApi::HookEvent (same call shape as cs2-vip's
// HookEvent(g_PLID, "player_spawn", ...) in vip.cpp:1436).
static void OnDecoyStarted(const char* szName, IGameEvent* pEvent, bool bDontBroadcast)
{
    if (!pEvent || !g_pUtils)
        return;

    // C#: player = @event.Userid; null/invalid -> return
    CEntityInstance* pController = pEvent->GetPlayerController("userid");
    if (!pController)
        return;

    // C#: player.IsBot / player.IsHLTV -> return.
    // NOT PORTED: hl2sdk has no CCSPlayerController schema class, so these flags
    // cannot be read here. Bots are never VIP, so they get no teleport.

    CPlayerSlot slot = pEvent->GetPlayerSlot("userid");
    if (!slot.IsValid())
        return;
    const int iSlot = slot.Get();

    // C#: _vip == null || !_vip.IsVip(player) -> PrintToChat(NotVipMessage)
    if (!g_DecoyTeleport.m_VipChecker.HasApi())
        return; // VIP API unavailable: teleport disabled for everyone

    if (!g_DecoyTeleport.m_VipChecker.IsVip(iSlot))
    {
        g_pUtils->PrintToChat(iSlot, "%s", g_DecoyTeleport.m_Config.NotVipMessage.c_str());
        return;
    }

    // C#: IsValidDecoyProjectile(@event.Entityid)
    //     -> entity exists and DesignerName == "decoy_projectile"
    CEntitySystem* pEntitySystem = g_pUtils->GetCEntitySystem();
    if (!pEntitySystem)
    {
        META_LOG(g_PLAPI, "Entity system unavailable - teleport skipped.");
        return;
    }
    const int entityId = pEvent->GetInt("entityid");
    CEntityInstance* pGrenade = pEntitySystem->GetEntityInstance(CEntityIndex(entityId));
    if (!pGrenade)
        return;
    const char* cls = pGrenade->GetClassname();
    if (!cls || strcmp(cls, "decoy_projectile") != 0)
        return;

    // C#: player.PlayerPawn valid -> pawn
    CEntityInstance* pPawn = pEvent->GetPlayerPawn("userid");
    if (!pPawn)
    {
        META_LOG(g_PLAPI, "No pawn for slot %d - teleport skipped.", iSlot);
        return;
    }

    // C#: pawn.Teleport(new Vector(@event.X, @event.Y, @event.Z), AbsRotation, AbsVelocity)
    // Angles/velocity are passed as nullptr = "leave unchanged" (assumed semantics of
    // IUtilsApi::TeleportEntity; verify on server).
    Vector pos(pEvent->GetFloat("x"), pEvent->GetFloat("y"), pEvent->GetFloat("z"));

    // CBaseEntity is only forward-declared in the SDK headers; CEntityInstance is its
    // single base, so the pointer value is identical.
    g_pUtils->TeleportEntity(reinterpret_cast<CBaseEntity*>(pPawn), &pos, nullptr, nullptr);

    META_LOG(g_PLAPI, "Teleported slot %d to (%.2f, %.2f, %.2f)", iSlot, pos.x, pos.y, pos.z);
}

// ── Load / Unload ─────────────────────────────────────────────────────────────
bool DecoyTeleport::Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late)
{
    PLUGIN_SAVEVARS();

    char cfgPath[512];
    ismm->PathFormat(cfgPath, sizeof(cfgPath),
        "%s/addons/decoy_teleport/decoy_teleport.ini", ismm->GetBaseDir());

    if (!m_Config.Load(cfgPath))
        META_LOG(g_PLAPI, "Config not found at %s - using defaults.", cfgPath);

    m_VipChecker.Init(&m_Config);

    META_LOG(g_PLAPI, "Loaded v%s", PLUGIN_FULL_VERSION);
    return true;
}

bool DecoyTeleport::Unload(char* error, size_t maxlen)
{
    if (g_pUtils)
        g_pUtils->ClearAllHooks(g_PLID);
    g_pUtils = nullptr;
    m_VipChecker.SetVipApi(nullptr);
    return true;
}

void DecoyTeleport::AllPluginsLoaded()
{
    int ret = META_IFACE_OK;
    g_pUtils = static_cast<IUtilsApi*>(g_SMAPI->MetaFactory(UTILS_INTERFACE, &ret, nullptr));
    if (ret == META_IFACE_FAILED || !g_pUtils)
    {
        g_pUtils = nullptr;
        META_LOG(g_PLAPI, "Utils not loaded, DecoyTeleport disabled");
        return;
    }

    ret = META_IFACE_OK;
    IVIPApi* vipApi = static_cast<IVIPApi*>(g_SMAPI->MetaFactory(VIP_INTERFACE, &ret, nullptr));
    if (ret == META_IFACE_FAILED || !vipApi)
    {
        vipApi = nullptr;
        META_LOG(g_PLAPI, "IVIPApi not found - teleport DISABLED for all players.");
    }
    else
    {
        META_LOG(g_PLAPI, "IVIPApi acquired - VIP checks active.");
    }
    m_VipChecker.SetVipApi(vipApi);

    g_pUtils->HookEvent(g_PLID, "decoy_started", OnDecoyStarted);
}
