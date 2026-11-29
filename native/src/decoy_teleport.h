#pragma once

#include <ISmmPlugin.h>
#include <igameevents.h>
#include <eiface.h>

#include "config.h"
#include "vip_checker.h"

#define PLUGIN_NAME        "DecoyTeleport"
#define PLUGIN_VERSION     "1.1.0"
#define PLUGIN_AUTHOR      "Developer"
#define PLUGIN_DESCRIPTION "Teleports VIP players to decoy grenade position"
#define PLUGIN_URL         ""

class DecoyTeleport : public ISmmPlugin, public IMetamodListener, public IGameEventListener2
{
public:
    bool Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late) override;
    bool Unload(char* error, size_t maxlen) override;
    void AllPluginsLoaded() override;

    // IGameEventListener2
    void FireGameEvent(IGameEvent* event) override;

    // IMetamodListener
    void* OnMetamodQuery(const char* iface, int* ret) override;

    const char* GetAuthor()      override { return PLUGIN_AUTHOR; }
    const char* GetName()        override { return PLUGIN_NAME; }
    const char* GetDescription() override { return PLUGIN_DESCRIPTION; }
    const char* GetURL()         override { return PLUGIN_URL; }
    const char* GetLicense()     override { return "GPL"; }
    const char* GetVersion()     override { return PLUGIN_VERSION; }
    const char* GetDate()        override { return __DATE__; }
    const char* GetLogTag()      override { return "DECOY_TP"; }

private:
    void OnDecoyStarted(IGameEvent* event);

    PluginConfig  m_Config;
    VipChecker    m_VipChecker;
};

extern DecoyTeleport g_DecoyTeleport;
PLUGIN_GLOBALVARS();
