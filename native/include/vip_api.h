#pragma once

// Real IVIPApi from Pisex/cs2-vip
// Source: https://github.com/Pisex/cs2-vip/blob/main/include/vip.h
// Copied verbatim — do not edit manually.
// GitHub Actions fetches the upstream version; this copy is for local builds.

#include <playerslot.h>
#include "igameevents.h"
#include <functional>
#include <string>
#include <vector>
#include <map>

class CGameEntitySystem;

#define VIP_INTERFACE "IVIPApi"

enum VIP_ValueType
{
	VIP_NULL	= 0,
	VIP_INT,
	VIP_FLOAT,
	VIP_BOOL,
	VIP_STRING
};

enum VIP_ToggleState
{
	DISABLED = 0,
	ENABLED,
	NO_ACCESS
};

enum VIP_FeatureType
{
	TOGGLABLE = 0,
	SELECTABLE,
	HIDE,
	DROPDOWN
};

typedef std::function<bool(int iSlot, const char* szFeature, VIP_ToggleState eOldStatus, VIP_ToggleState& eNewStatus)> ItemTogglableCallback;
typedef std::function<bool(int iSlot, const char* szFeature)> ItemSelectableCallback;
typedef std::function<std::string(int iSlot, const char* szFeature)> ItemDisplayCallback;

struct VIP_FeatureOption
{
	std::string		sValue;
	std::string		sName;
};
typedef std::function<std::vector<VIP_FeatureOption>(int iSlot, const char* szFeature)> ItemOptionsCallback;
typedef std::function<bool(int iSlot, const char* szFeature, int iOldOption, int& iNewOption)> ItemDropdownCallback;

typedef std::function<void()> ReadyCallbackFunc;
typedef std::function<void(int iSlot, int iTeam, bool bIsVIP)> SpawnCallbackFunc;
typedef std::function<void(int iSlot, bool bIsVIP)> ClientLoadedOrDisconnectCallbackFunc;
typedef std::function<void(int iSlot)> VIPAddCallbackFunc;
typedef std::function<void(int iSlot, int iReason)> VIPRemoveCallbackFunc;
typedef std::function<bool(int iSlot)> VIPMenuOpenCallbackFunc;

struct VIP_MenuItem
{
	std::string		sFeature;
	std::string		sName;
	std::string		sValue;
	std::string		sDisplay;
	VIP_ValueType	eValType;
	VIP_FeatureType	eType;
	VIP_ToggleState	eState;
	std::vector<VIP_FeatureOption> vecOptions;
	int				iOption = -1;
};

class IVIPApi
{
public:
	virtual bool VIP_IsVIPLoaded() = 0;
	virtual bool VIP_IsClientVIP(int iSlot) = 0;
	virtual int VIP_GetClientAccessTime(int iSlot) = 0;
	virtual bool VIP_SetClientAccessTime(int iSlot, int iTime, bool bInDB = true) = 0;
	virtual bool VIP_SetClientVIPGroup(int iSlot, const char* szGroup, bool bInDB = true) = 0;
	virtual const char *VIP_GetClientVIPGroup(int iSlot) = 0;

	virtual bool VIP_GiveClientVIP(int iSlot, int iTime, const char* szGroup, bool bAddToDB = 1) = 0;
	virtual bool VIP_RemoveClientVIP(int iSlot, bool bNotify, bool bInDB = 1) = 0;

	virtual int VIP_GetClientFeatureInt(int iSlot, const char* szFeature) = 0;
	virtual bool VIP_GetClientFeatureBool(int iSlot, const char* szFeature) = 0;
	virtual float VIP_GetClientFeatureFloat(int iSlot, const char* szFeature) = 0;
	virtual const char *VIP_GetClientFeatureString(int iSlot, const char* szFeature) = 0;

	virtual CGameEntitySystem* VIP_GetEntitySystem() = 0;
	virtual int VIP_GetTotalRounds() = 0;

	virtual bool VIP_IsValidVIPGroup(const char* szGroup) = 0;

	virtual bool VIP_PistolRound() = 0;
	virtual bool VIP_WarmupPeriod() = 0;

	virtual bool VIP_SetClientCookie(int iSlot, const char* sCookieName, const char* sData) = 0;
	virtual const char *VIP_GetTranslate(const char* phrase) = 0;
	virtual const char *VIP_GetClientCookie(int iSlot, const char* sCookieName) = 0;

	virtual void VIP_PrintToCenter(int iSlot, const char* msg, ...) = 0;

	virtual void VIP_OnVIPLoaded(ReadyCallbackFunc callback) = 0;
	virtual void VIP_OnClientLoaded(ClientLoadedOrDisconnectCallbackFunc callback) = 0;
	virtual void VIP_OnClientDisconnect(ClientLoadedOrDisconnectCallbackFunc callback) = 0;
	virtual void VIP_OnPlayerSpawn(SpawnCallbackFunc callback) = 0;
	virtual void VIP_OnVIPClientRemoved(VIPRemoveCallbackFunc callback) = 0;
	virtual void VIP_OnVIPClientAdded(VIPAddCallbackFunc callback) = 0;

	virtual void VIP_RegisterFeature(const char* szFeature,
								VIP_ValueType			eValType				= VIP_NULL,
								VIP_FeatureType			eType					= TOGGLABLE,
								ItemSelectableCallback	Item_select_callback	= nullptr,
								ItemTogglableCallback	Item_togglable_callback	= nullptr,
								ItemDisplayCallback		Item_display_callback	= nullptr) = 0;

	virtual void VIP_OpenMenu(int iSlot) = 0;

	virtual void VIP_OnMenuOpen(SourceMM::PluginId id, VIPMenuOpenCallbackFunc callback) = 0;
	virtual void VIP_OpenDefaultMenu(int iSlot) = 0;

	virtual std::vector<std::string> VIP_GetFeatures() = 0;
	virtual bool VIP_IsFeatureRegistered(const char* szFeature) = 0;
	virtual VIP_ValueType VIP_GetFeatureValueType(const char* szFeature) = 0;
	virtual VIP_FeatureType VIP_GetFeatureType(const char* szFeature) = 0;
	virtual void VIP_UnregisterFeature(const char* szFeature) = 0;

	virtual std::vector<VIP_MenuItem> VIP_GetClientMenuItems(int iSlot, bool bIncludeHidden = false) = 0;
	virtual std::string VIP_GetClientFeatureDisplay(int iSlot, const char* szFeature) = 0;

	virtual VIP_ToggleState VIP_GetClientFeatureStatus(int iSlot, const char* szFeature) = 0;
	virtual bool VIP_SetClientFeatureStatus(int iSlot, const char* szFeature, VIP_ToggleState eStatus, bool bCallback = true) = 0;
	virtual bool VIP_PressClientFeature(int iSlot, const char* szFeature) = 0;

	virtual std::map<std::string, std::string> VIP_GetClientParams(int iSlot) = 0;
	virtual std::string VIP_GetClientParam(int iSlot, const char* szParam) = 0;
	virtual bool VIP_SetClientParam(int iSlot, const char* szParam, const char* szValue) = 0;
	virtual void VIP_ResetClientParams(int iSlot) = 0;
	virtual std::vector<std::string> VIP_GetGroups() = 0;
	virtual std::map<std::string, std::string> VIP_GetGroupParams(const char* szGroup) = 0;

	virtual void VIP_RegisterDropdownFeature(const char* szFeature,
											VIP_ValueType			eValType				= VIP_STRING,
											ItemOptionsCallback		Item_options_callback	= nullptr,
											ItemDropdownCallback	Item_dropdown_callback	= nullptr,
											ItemDisplayCallback		Item_display_callback	= nullptr) = 0;
	virtual std::vector<VIP_FeatureOption> VIP_GetClientFeatureOptions(int iSlot, const char* szFeature) = 0;
	virtual int VIP_GetClientFeatureOption(int iSlot, const char* szFeature) = 0;
	virtual std::string VIP_GetClientFeatureOptionValue(int iSlot, const char* szFeature) = 0;
	virtual bool VIP_SetClientFeatureOption(int iSlot, const char* szFeature, int iOption, bool bCallback = true) = 0;
};
