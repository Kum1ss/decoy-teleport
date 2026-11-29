#pragma once
#include <string>
#include <vector>

struct PluginConfig
{
    // VIP groups that may use teleport. Empty = any VIP group.
    std::vector<std::string> AllowedGroups;

    // Chat message shown to non-VIP players (supports CS2 chat color codes)
    std::string NotVipMessage = "\x01[\x06DecoyTeleport\x01] \x07This feature is for VIP players only.";

    // Vtable slot index for CBaseEntity::Teleport.
    // Source: CS2Fixes gamedata/cs2fixes.jsonc commit 1c3249d1 (2026-11-22)
    // linux=164, windows=165. Update in ini when CS2 breaks vtable layout.
    int TeleportVtableLinux   = 164;
    int TeleportVtableWindows = 165;

    // Byte offset of m_hPlayerPawn (CHandle<CCSPlayerPawn>) on CCSPlayerController.
    // Used to get the actual player body entity for teleport.
    // -1 = fall back to teleporting the controller (may not move the visible model).
    // Source: TODO — verify on your CS2 build.
    // CS2Fixes reads this via SchemaSystem; a raw offset approach is used here instead.
    // Known value in some CS2 builds: 0x82C (2092) — confirm with cs2-schema dumps.
    int PlayerPawnOffset = -1;

    bool Load(const char* path);
};
