#pragma once
#include <string>
#include <vector>

struct PluginConfig
{
    // VIP groups that may use teleport. Empty = any VIP group.
    std::vector<std::string> AllowedGroups;

    // Chat message shown to non-VIP players (CS2 chat color codes).
    // Literals are split on purpose: "\x06D" would be parsed as ONE hex escape.
    std::string NotVipMessage =
        " " "\x01" "[" "\x06" "DecoyTeleport" "\x01" "] " "\x07"
        "This feature is for VIP players only.";

    // NOTE: the teleport itself is done by IUtilsApi::TeleportEntity (Utils plugin),
    // so this plugin holds no vtable index. For reference, CS2Fixes' value for
    // CBaseEntity::Teleport is in Source2ZE/CS2Fixes gamedata/cs2fixes.jsonc,
    // lines 392-396 (main): "Teleport": { "windows": 165, "linux": 164 }.

    // Loads decoy_teleport.ini. Returns false if the file cannot be opened
    // (defaults stay in place).
    bool Load(const char* path);
};
