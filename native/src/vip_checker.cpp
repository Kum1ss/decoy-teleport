#include "vip_checker.h"
#include <cstring>
#include <strings.h>

bool VipChecker::GroupAllowed(const char* group) const
{
    if (!group || !*group)
        return false;
    if (m_pConfig->AllowedGroups.empty())
        return true; // empty list = any VIP group passes

    for (const auto& g : m_pConfig->AllowedGroups)
    {
#ifdef _WIN32
        if (_stricmp(g.c_str(), group) == 0)
#else
        if (strcasecmp(g.c_str(), group) == 0)
#endif
            return true;
    }
    return false;
}

bool VipChecker::IsVip(int iSlot) const
{
    if (!m_pVipApi || !m_pVipApi->VIP_IsVIPLoaded())
        return false;

    if (!m_pVipApi->VIP_IsClientVIP(iSlot))
        return false;

    if (m_pConfig->AllowedGroups.empty())
        return true;

    const char* group = m_pVipApi->VIP_GetClientVIPGroup(iSlot);
    return GroupAllowed(group);
}
