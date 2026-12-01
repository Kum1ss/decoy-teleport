#pragma once

#include <ISmmPlugin.h>
#include <string>
#include <algorithm>
#include "config.h"
#include "vip_api.h"

class VipChecker
{
public:
    void Init(const PluginConfig* cfg) { m_pConfig = cfg; }

    // Called from AllPluginsLoaded — store the VIP API pointer.
    // Pass nullptr if IVIPApi was not found (plugin disables teleport).
    void SetVipApi(IVIPApi* api) { m_pVipApi = api; }

    bool HasApi() const { return m_pVipApi != nullptr; }

    // Main check — called on game thread, never blocks.
    // iSlot: 0-based engine slot (CPlayerSlot::Get())
    bool IsVip(int iSlot) const;

private:
    bool GroupAllowed(const char* group) const;

    IVIPApi*            m_pVipApi  = nullptr;
    const PluginConfig* m_pConfig  = nullptr;
};
