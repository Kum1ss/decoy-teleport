#include "decoy_teleport.h"
#include <ISmmPlugin.h>
#include <igameevents.h>
#include <eiface.h>
#include <iserver.h>
#include <cstring>
#include <cstdio>

// ── Globals ───────────────────────────────────────────────────────────────────
DecoyTeleport g_DecoyTeleport;
PLUGIN_EXPOSE(DecoyTeleport, g_DecoyTeleport);

IVEngineServer2*     g_pEngine    = nullptr;
IGameEventManager2*  g_pGameEvents = nullptr;

// ── Teleport via vtable ───────────────────────────────────────────────────────
// Index is loaded from config at startup (TeleportVtableLinux / TeleportVtableWindows).
// Source: CS2Fixes gamedata/cs2fixes.jsonc commit 1c3249d1 (2026-11-22):
//   "Teleport": { "linux": 164, "windows": 165 }
// Set to -1 until confirmed safe; if still -1 after Load(), teleport is disabled.

static int s_TeleportIdx = -1;

typedef void (*TeleportFn)(CBaseEntity*, const Vector*, const QAngle*, const Vector*);

static bool CallTeleport(CBaseEntity* pEnt, float x, float y, float z)
{
    if (s_TeleportIdx < 0)
    {
        META_LOG(g_PLAPI, "[DecoyTeleport] Teleport disabled: vtable index not set.");
        return false;
    }

    if (!pEnt)
        return false;

    Vector pos(x, y, z);
    void** vtable = *reinterpret_cast<void***>(pEnt);
    TeleportFn fn = reinterpret_cast<TeleportFn>(vtable[s_TeleportIdx]);
    fn(pEnt, &pos, nullptr, nullptr);
    return true;
}

// ── Load / Unload ─────────────────────────────────────────────────────────────
bool DecoyTeleport::Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late)
{
    PLUGIN_SAVEVARS();

    GET_V_IFACE_CURRENT(GetEngineFactory, g_pEngine,
        IVEngineServer2, INTERFACEVERSION_VENGINESERVER);
    GET_V_IFACE_CURRENT(GetEngineFactory, g_pGameEvents,
        IGameEventManager2, INTERFACEVERSION_GAMEEVENTSMANAGER2);

    // Load config
    char cfgPath[512];
    ismm->PathFormat(cfgPath, sizeof(cfgPath),
        "%s/addons/decoy_teleport/decoy_teleport.ini", ismm->GetBaseDir());

    if (!m_Config.Load(cfgPath))
        META_LOG(g_PLAPI, "Config not found at %s — using defaults.", cfgPath);

#ifdef _WIN32
    s_TeleportIdx = m_Config.TeleportVtableWindows;
#else
    s_TeleportIdx = m_Config.TeleportVtableLinux;
#endif

    if (s_TeleportIdx < 0)
    {
        META_LOG(g_PLAPI, "WARNING: TeleportVtable index is negative — teleport disabled.");
        META_LOG(g_PLAPI, "Update TeleportVtableLinux/Windows in decoy_teleport.ini and reload.");
    }
    else
    {
        META_LOG(g_PLAPI, "Teleport vtable index: %d (update if CS2 patches vtable).", s_TeleportIdx);
    }

    m_VipChecker.Init(&m_Config);

    if (g_pGameEvents)
        g_pGameEvents->AddListener(this, "decoy_started", true);

    META_LOG(g_PLAPI, "Loaded v%s", PLUGIN_VERSION);
    return true;
}

bool DecoyTeleport::Unload(char* error, size_t maxlen)
{
    if (g_pGameEvents)
        g_pGameEvents->RemoveListener(this);
    return true;
}

void DecoyTeleport::AllPluginsLoaded()
{
    // Acquire IVIPApi from cs2-vip (Pisex/cs2-vip).
    // VIP_INTERFACE = "IVIPApi" — defined in include/vip.h
    int ret = META_IFACE_FAILED;
    IVIPApi* vipApi = reinterpret_cast<IVIPApi*>(
        g_SMAPI->MetaFactory(VIP_INTERFACE, &ret, nullptr));

    if (!vipApi || ret == META_IFACE_FAILED)
    {
        META_LOG(g_PLAPI, "IVIPApi not found — teleport will be DISABLED for all players.");
        META_LOG(g_PLAPI, "Make sure cs2-vip is loaded and listed before DecoyTeleport.");
        vipApi = nullptr;
    }
    else
    {
        META_LOG(g_PLAPI, "IVIPApi acquired — VIP checks active.");
    }

    m_VipChecker.SetVipApi(vipApi);
}

void* DecoyTeleport::OnMetamodQuery(const char* iface, int* ret)
{
    if (ret) *ret = META_IFACE_FAILED;
    return nullptr;
}

// ── Game event: decoy_started ─────────────────────────────────────────────────
void DecoyTeleport::FireGameEvent(IGameEvent* event)
{
    if (!event || strcmp(event->GetName(), "decoy_started") != 0)
        return;

    OnDecoyStarted(event);
}

void DecoyTeleport::OnDecoyStarted(IGameEvent* event)
{
    if (!m_VipChecker.HasApi())
        return; // VIP API unavailable — deny everyone silently

    int userid = event->GetInt("userid");
    CPlayerSlot slot = g_pEngine->GetPlayerSlotFromUserID(userid);
    if (!slot.IsValid())
        return;

    int iSlot = slot.Get(); // 0-based

    // Grenade landing coordinates from the event (same as C# @event.X/Y/Z)
    float x = event->GetFloat("x");
    float y = event->GetFloat("y");
    float z = event->GetFloat("z");

    // VIP check via IVIPApi (iSlot matches what cs2-vip uses internally)
    if (!m_VipChecker.IsVip(iSlot))
    {
        g_pEngine->ClientPrintf(slot, m_Config.NotVipMessage.c_str());
        return;
    }

    // Obtain the player PAWN entity.
    //
    // CEntityIndex(iSlot + 1) → CCSPlayerController (the "brain" entity).
    // The visible player body is a separate CCSPlayerPawn, stored as a CHandle
    // at offset m_hPlayerPawn inside the controller.
    //
    // A CHandle<T> is a 32-bit integer: high 15 bits = entry index, low 15 bits = serial.
    // GetEntityInstance(CEntityIndex(handle & 0x7FFF)) resolves it to the pawn pointer.
    //
    // PlayerPawnOffset in the ini controls the byte offset of m_hPlayerPawn.
    // Source: cs2-schema dumps / CS2Fixes SchemaSystem usage.
    // If offset is -1 (not configured) we fall back to teleporting the controller —
    // log a warning so the server operator knows to set it.

    CBaseEntity* pController = static_cast<CBaseEntity*>(
        g_pEntitySystem->GetEntityInstance(CEntityIndex(iSlot + 1)));

    if (!pController)
        return;

    CBaseEntity* pEntity = nullptr;

    if (m_Config.PlayerPawnOffset > 0)
    {
        // Read the CHandle value at the configured offset.
        uint32_t hPawn = *reinterpret_cast<uint32_t*>(
            reinterpret_cast<uint8_t*>(pController) + m_Config.PlayerPawnOffset);

        int pawnEntIdx = static_cast<int>(hPawn & 0x7FFF);
        if (pawnEntIdx > 0)
        {
            pEntity = static_cast<CBaseEntity*>(
                g_pEntitySystem->GetEntityInstance(CEntityIndex(pawnEntIdx)));
        }

        if (!pEntity)
        {
            META_LOG(g_PLAPI,
                "WARNING: pawn lookup failed for slot %d (handle=0x%X, idx=%d). "
                "Check PlayerPawnOffset in decoy_teleport.ini.",
                iSlot, hPawn, pawnEntIdx);
            return;
        }
    }
    else
    {
        // TODO: set PlayerPawnOffset in decoy_teleport.ini to get the real pawn.
        // Without it, teleporting the controller may not move the visible model.
        META_LOG(g_PLAPI,
            "WARNING: PlayerPawnOffset not set — teleporting controller for slot %d. "
            "Set PlayerPawnOffset in decoy_teleport.ini.",
            iSlot);
        pEntity = pController;
    }

    if (!CallTeleport(pEntity, x, y, z))
        return;

    META_LOG(g_PLAPI, "Teleported slot %d to (%.2f, %.2f, %.2f)", iSlot, x, y, z);
}
