#pragma once

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fstream>
#include <mutex>
#include <random>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

// BGMI-only (com.pubg.imobile) Auto Guest Login + Lua Injector + Guest Reset Suite
namespace GuestSys
{
    static constexpr const char *kBgmiDataPath  = "/storage/emulated/0/Android/data/com.pubg.imobile/files/";
    static constexpr const char *kBgmiObbPath   = "/storage/emulated/0/Android/obb/com.pubg.imobile/";
    static constexpr const char *kBgmiPrefsPath = "/data/data/com.pubg.imobile/shared_prefs/";

    static const char *kGuestLoginLuaScript = R"lua(
-- BGMI Guest Auto-Login + Skip Training (com.pubg.imobile only)
local function ghopLog(msg)
    pcall(function()
        if _G.log then
            _G.log("[AutoGuest] " .. tostring(msg))
        else
            print("[AutoGuest] " .. tostring(msg))
        end
    end)
end

local OBB_PATH  = "/storage/emulated/0/Android/obb/com.pubg.imobile/"
local DATA_PATH = "/storage/emulated/0/Android/data/com.pubg.imobile/files/"
local UID_FILE  = OBB_PATH .. "CounterData.txt"
local NAME_FILE = OBB_PATH .. "NickName.txt"
local UID_FILE_FALLBACK  = DATA_PATH .. "CounterData.txt"
local NAME_FILE_FALLBACK = DATA_PATH .. "NickName.txt"

local function getDeviceID()
    local id = sys and sys.GetDeviceID and sys:GetDeviceID() or nil
    if not id or id == "" then
        id = tostring(os.time() * 1000 + math.random(1000, 9999))
    end
    return tostring(id)
end

local function generateUID(dev)
    local seed = tostring(dev):gsub("%D", "")
    if #seed < 5 then seed = seed .. tostring(os.time()) end
    math.randomseed(tonumber(seed:sub(1, 6)) or os.time())
    return "5" .. string.format("%09d", math.random(100000000, 999999999))
end

local function generateName()
    return "Player_" .. tostring(math.random(1000, 9999))
end

local function saveData(uid, name)
    local f1 = io.open(UID_FILE, "w")
    if f1 then f1:write(uid); f1:close() end
    local f2 = io.open(NAME_FILE, "w")
    if f2 then f2:write(name); f2:close() end

    if not f1 or not f2 then
        local f1b = io.open(UID_FILE_FALLBACK, "w")
        if f1b then f1b:write(uid); f1b:close() end
        local f2b = io.open(NAME_FILE_FALLBACK, "w")
        if f2b then f2b:write(name); f2b:close() end
    end
end

local function loadData()
    local uid, name = nil, nil
    local f1 = io.open(UID_FILE, "r")
    if f1 then uid = f1:read("*all"):gsub("%s+", ""); f1:close() end
    local f2 = io.open(NAME_FILE, "r")
    if f2 then name = f2:read("*all"):gsub("%s+", ""); f2:close() end

    if not uid or not name or #uid < 4 or #name < 2 then
        f1 = io.open(UID_FILE_FALLBACK, "r")
        if f1 then uid = f1:read("*all"):gsub("%s+", ""); f1:close() end
        f2 = io.open(NAME_FILE_FALLBACK, "r")
        if f2 then name = f2:read("*all"):gsub("%s+", ""); f2:close() end
    end

    if uid and name and #uid > 3 and #name > 1 then
        return uid, name
    end
    return nil, nil
end

local function getOrCreateData()
    local uid, name = loadData()
    if uid and name then
        return uid, name
    end
    uid = generateUID(getDeviceID())
    name = generateName()
    saveData(uid, name)
    return uid, name
end

local function injectData(params)
    if not params then params = {} end
    local uid, name = getOrCreateData()
    params.uid = uid
    params.guest_id = uid
    params.userId = uid
    params.account = uid
    params.playa_random = name
    params.player_name = name
    params.nickname = name
    params.name = name
    params.PlayerName = name
    params.token = uid .. "_token"
    return params
end

local function safeRequire(name)
    local ok, val = pcall(require, name)
    if ok then return val end
    return nil
end

local function getLoginModule()
    local mm = safeRequire("client.module_framework.ModuleManager")
    if not mm or not mm.GetModule or not mm.LobbyModuleConfig then return nil end
    local ok, mod = pcall(function() return mm.GetModule(mm.LobbyModuleConfig.login_module) end)
    if ok then return mod end
    return nil
end

local function patchLoginModule()
    local login = getLoginModule()
    if not login then return false end

    if login.DoLogin and not login.__GhopDoLoginPatched then
        local old = login.DoLogin
        login.DoLogin = function(self, channel, ...)
            if _G.__GHOP_AUTO_GUEST_ENABLED and (channel == "guest" or channel == "BgBg") then
                local args = {...}
                if args and type(args[1]) == "table" then
                    args[1] = injectData(args[1])
                else
                    args[1] = injectData({})
                end
                return old(self, channel, unpack(args))
            end
            return old(self, channel, ...)
        end
        login.__GhopDoLoginPatched = true
        ghopLog("DoLogin patched")
    end

    if login.Login and not login.__GhopLoginPatched then
        local old = login.Login
        login.Login = function(self, channel, params, ...)
            if _G.__GHOP_AUTO_GUEST_ENABLED and (channel == "guest" or channel == "BgBg") then
                params = injectData(params or {})
                return old(self, channel, params, ...)
            end
            return old(self, channel, params, ...)
        end
        login.__GhopLoginPatched = true
        ghopLog("Login patched")
    end

    return true
end

local function enableGuestChannel()
    local login = getLoginModule()
    if not login or login.__GhopGuestChanPatched then return login ~= nil end

    local oldIsAvail = login.IsAvailableChannel
    login.IsAvailableChannel = function(self, channel)
        if _G.__GHOP_AUTO_GUEST_ENABLED and (channel == "guest" or channel == "BgBg") then return true end
        return oldIsAvail and oldIsAvail(self, channel) or false
    end
    login.CanShowMoreLoginChannel = function() return true end
    login.LoginTypeList = nil
    login.LoginTypeTable = nil

    if login.GetLoginTypeList then
        local oldList = login.GetLoginTypeList
        login.GetLoginTypeList = function(self)
            local list = oldList(self)
            if list and _G.__GHOP_AUTO_GUEST_ENABLED then
                local hasG, hasB = false, false
                for _, v in pairs(list) do
                    if v == "guest" then hasG = true end
                    if v == "BgBg" then hasB = true end
                end
                if not hasG then table.insert(list, "guest") end
                if not hasB then table.insert(list, "BgBg") end
            end
            return list
        end
    end
    login.__GhopGuestChanPatched = true
    ghopLog("Guest channel enabled (BGMI)")
    return true
end

local function autoClickGuestLogin()
    if not _G.__GHOP_AUTO_GUEST_ENABLED then return false end
    local UIManager = safeRequire("client.slua_ui_framework.manager")
    if not UIManager or not UIManager.GetUI or not UIManager.UI_Config then return false end

    local ui = nil
    pcall(function()
        ui = UIManager.GetUI(UIManager.UI_Config.Login_UIBP) or
             UIManager.GetUI(UIManager.UI_Config.NewLogin_UIBP)
    end)
    if not ui then return false end

    if ui.OnClickGuestLogin and type(ui.OnClickGuestLogin) == "function" then
        pcall(function() ui:OnClickGuestLogin() end)
        ghopLog("Auto-clicked Guest Login")
        return true
    elseif ui.OnClickLogin and type(ui.OnClickLogin) == "function" then
        pcall(function() ui:OnClickLogin("guest") end)
        ghopLog("Auto-clicked Login (guest)")
        return true
    end
    return false
end

local function skipTrainingScreen()
    if not _G.__GHOP_SKIP_TRAINING then return false end
    local UIManager = safeRequire("client.slua_ui_framework.manager")
    if not UIManager or not UIManager.GetUI or not UIManager.UI_Config then return false end

    local ui = nil
    pcall(function()
        ui = UIManager.GetUI(UIManager.UI_Config.Training_UIBP) or
             UIManager.GetUI(UIManager.UI_Config.Guide_UIBP) or
             UIManager.GetUI(UIManager.UI_Config.Welcome_UIBP)
    end)

    if ui then
        if ui.OnClickBattle and type(ui.OnClickBattle) == "function" then
            pcall(function() ui:OnClickBattle() end)
            return true
        elseif ui.OnClickSkip and type(ui.OnClickSkip) == "function" then
            pcall(function() ui:OnClickSkip() end)
            return true
        elseif ui.OnClickConfirm and type(ui.OnClickConfirm) == "function" then
            pcall(function() ui:OnClickConfirm() end)
            return true
        elseif ui.Close and type(ui.Close) == "function" then
            pcall(function() ui:Close() end)
            return true
        else
            if ui.bIsFirstLogin ~= nil then ui.bIsFirstLogin = false end
            if ui.bShowTraining ~= nil then ui.bShowTraining = false end
            if ui.bTrainingCompleted ~= nil then ui.bTrainingCompleted = true end
            return true
        end
    end

    local trainClass = safeRequire("client.slua.umg.Training.Training_UIBP")
    if trainClass then
        local impl = trainClass.__inner_impl or trainClass
        if impl and type(impl) == "table" and impl.OnShow and not impl.__SkipHooked then
            impl.OnShow = function(self, ...)
                if _G.__GHOP_SKIP_TRAINING and self.Close then self:Close() end
            end
            impl.__SkipHooked = true
            return true
        end
    end
    return false
end

local function runAutoGuestOnce()
    if not _G.__GHOP_AUTO_GUEST_ENABLED then
        ghopLog("Paused (toggle OFF)")
        return
    end
    patchLoginModule()
    enableGuestChannel()

    local attempts = 0
    local function attemptLogin()
        if not _G.__GHOP_AUTO_GUEST_ENABLED then return false end
        attempts = attempts + 1
        if autoClickGuestLogin() then
            local function trySkipLoop()
                if not _G.__GHOP_SKIP_TRAINING then return true end
                if skipTrainingScreen() then
                    ghopLog("Training skipped")
                    return true
                end
                if _G.SetTimer then
                    _G.SetTimer(1.0, trySkipLoop)
                elseif _G.Mytimer_ticker and _G.Mytimer_ticker.AddTimerOnce then
                    _G.Mytimer_ticker.AddTimerOnce(1.0, trySkipLoop)
                end
                return false
            end
            if _G.SetTimer then
                _G.SetTimer(1.5, trySkipLoop)
            elseif _G.Mytimer_ticker and _G.Mytimer_ticker.AddTimerOnce then
                _G.Mytimer_ticker.AddTimerOnce(1.5, trySkipLoop)
            end
            return true
        end

        if attempts < 20 then
            if _G.SetTimer then
                _G.SetTimer(1.0, attemptLogin)
            elseif _G.Mytimer_ticker and _G.Mytimer_ticker.AddTimerOnce then
                _G.Mytimer_ticker.AddTimerOnce(1.0, attemptLogin)
            end
        end
        return false
    end

    attemptLogin()
end

_G.__GhopRunAutoGuest = runAutoGuestOnce
pcall(runAutoGuestOnce)
ghopLog("BGMI Guest Lua armed")
)lua";

    // Fix #65: optional default-ON XLOX guest-login payload (SOURCE: user file)
    static const char *kXloxGuestLuaScript = R"lua(



_G.WelcomeShown = false

function _G.TryShowWelcome()
    pcall(function()
        if not _G.WelcomeShown then
            ShowNotice("XLOX GOAT")
            _G.WelcomeShown = true
        end
    end)
end

pcall(function()
    require("common.time_ticker").AddTimer(15, function()  -- ← Timer (har 5 sec)
        pcall(_G.TryShowWelcome)
    end)
end)

print("[GUEST LOGIN] Active!")
print("[GUEST LOGIN] Guest Login Feature Ready!")





-- ============================================================
-- FIX X (TWITTER) LOGIN ISSUE
-- ============================================================
pcall(function()
    local logic_imsdk_deeplink_login = require("client.logic.login.logic_imsdk_deeplink_login")
    
    if not logic_imsdk_deeplink_login then
        return
    end
    
    local BP_ENUM_PLAYFORM_TWITTER = BP_ENUM_PLAYFORM_TWITTER or 42
    local BP_ENUM_IMSDK_CHANNEL_TWITTER = BP_ENUM_IMSDK_CHANNEL_TWITTER or 35
    
    local originalLoginViaSystemWebview = logic_imsdk_deeplink_login.LoginViaSystemWebview
    if originalLoginViaSystemWebview then
        logic_imsdk_deeplink_login.LoginViaSystemWebview = function(self, loginType)
            if loginType == BP_ENUM_PLAYFORM_TWITTER then
                return false
            end
            return originalLoginViaSystemWebview(self, loginType)
        end
    end
    
    local originalBindViaSystemWebview = logic_imsdk_deeplink_login.BindViaSystemWebview
    if originalBindViaSystemWebview then
        logic_imsdk_deeplink_login.BindViaSystemWebview = function(self, loginType)
            if loginType == BP_ENUM_IMSDK_CHANNEL_TWITTER then
                return false
            end
            return originalBindViaSystemWebview(self, loginType)
        end
    end
    
    local logic_imsdk_interface = require("client.logic.login.logic_imsdk_interface")
    if logic_imsdk_interface then
        local originalIMSDKLogin = logic_imsdk_interface.Login
        if originalIMSDKLogin then
            logic_imsdk_interface.Login = function(self, loginType, extraJson, skipLocalCacheCheck)
                local IMSDKHelper = import("IMSDKHelper")
                if IMSDKHelper then
                    local IMSDKHelperInstance = IMSDKHelper.GetInstance()
                    if IMSDKHelperInstance then
                        local imsdkLoginChannelId = IMSDKHelperInstance:ConvertTConndChannel2IMSDKChannel(loginType)
                        if loginType == BP_ENUM_PLAYFORM_TWITTER or imsdkLoginChannelId == BP_ENUM_IMSDK_CHANNEL_TWITTER then
                            IMSDKHelperInstance:SetMSDKConfig({IMSDK_TWITTER_LOGIN_USING_WEB = "false"}, false)
                        end
                    end
                end
                return originalIMSDKLogin(self, loginType, extraJson, skipLocalCacheCheck)
            end
        end
    end
    
    local IMSDKHelper = import("IMSDKHelper")
    if IMSDKHelper then
        local IMSDKHelperInstance = IMSDKHelper.GetInstance()
        if IMSDKHelperInstance then
            local originalSetMSDKConfig = IMSDKHelperInstance.SetMSDKConfig
            if originalSetMSDKConfig then
                IMSDKHelperInstance.SetMSDKConfig = function(self, config, bSave)
                    if config and config.IMSDK_TWITTER_LOGIN_USING_WEB then
                        config.IMSDK_TWITTER_LOGIN_USING_WEB = "false"
                    end
                    return originalSetMSDKConfig(self, config, bSave)
                end
            end
            
            local originalOriginalLogin = IMSDKHelperInstance.OriginalLogin
            if originalOriginalLogin then
                IMSDKHelperInstance.OriginalLogin = function(self, extraJson, permissions, skipLocalCacheCheck)
                    local currentChannel = self:GetChannel()
                    if currentChannel and (string.lower(currentChannel) == "twitter" or currentChannel == "TWITTER") then
                        self:SetMSDKConfig({IMSDK_TWITTER_LOGIN_USING_WEB = "false"}, false)
                    end
                    return originalOriginalLogin(self, extraJson, permissions, skipLocalCacheCheck)
                end
            end
        end
    end
end)


-- ============================================================
-- FIX FACEBOOK LOGIN ISSUE (FORCE NATIVE / APK LOGIN)
-- ============================================================
-- ============================================================
-- FACEBOOK FIX - WEB FALLBACK (key hash error bypass)
-- ============================================================
pcall(function()
    local BP_ENUM_PLAYFORM_BGBG = BP_ENUM_PLAYFORM_BGBG or 2
    local BP_ENUM_IMSDK_CHANNEL_FACEBOOK = BP_ENUM_IMSDK_CHANNEL_FACEBOOK or 1

    local logic_imsdk_interface = require("client.logic.login.logic_imsdk_interface")
    if logic_imsdk_interface then
        local originalIMSDKLoginFB = logic_imsdk_interface.Login
        if originalIMSDKLoginFB then
            logic_imsdk_interface.Login = function(self, loginType, extraJson, skipLocalCacheCheck)
                local IMSDKHelper = import("IMSDKHelper")
                if IMSDKHelper then
                    local IMSDKHelperInstance = IMSDKHelper.GetInstance()
                    if IMSDKHelperInstance then
                        local imsdkLoginChannelId = IMSDKHelperInstance:ConvertTConndChannel2IMSDKChannel(loginType)
                        if imsdkLoginChannelId == BP_ENUM_IMSDK_CHANNEL_FACEBOOK or loginType == BP_ENUM_PLAYFORM_BGBG then
                            -- WEB PE FORCE KARO (native nahi)
                            IMSDKHelperInstance:SetMSDKConfig({IMSDK_FACEBOOK_LOGIN_USING_WEB = "true"}, false)
                        end
                    end
                end
                return originalIMSDKLoginFB(self, loginType, extraJson, skipLocalCacheCheck)
            end
        end
    end

    local IMSDKHelper = import("IMSDKHelper")
    if IMSDKHelper then
        local IMSDKHelperInstance = IMSDKHelper.GetInstance()
        if IMSDKHelperInstance then
            local originalSetMSDKConfigFB = IMSDKHelperInstance.SetMSDKConfig
            if originalSetMSDKConfigFB then
                IMSDKHelperInstance.SetMSDKConfig = function(self, config, bSave)
                    if config and config.IMSDK_FACEBOOK_LOGIN_USING_WEB then
                        config.IMSDK_FACEBOOK_LOGIN_USING_WEB = "true"  -- TRUE karo, FALSE nahi
                    end
                    return originalSetMSDKConfigFB(self, config, bSave)
                end
            end
        end
    end
end)


-- ============================================================
-- GUEST LOGIN ONLY MOD (original / unchanged)
-- ============================================================

local function XLOXLog(msg)
    pcall(print, "[XLOX] " .. tostring(msg))
end

_G.XLOXLog = XLOXLog

local function _XLOX_append_native_log(msg)
    local logs = rawget(_G, "__XLOX_CPP_LOGS")
    if type(logs) ~= "table" then
        logs = {}
        _G.__XLOX_CPP_LOGS = logs
    end
    logs[#logs + 1] = "[" .. tostring(os.time() or 0) .. "] " .. tostring(msg)
    if #logs > 128 then table.remove(logs, 1) end
    _G.__XLOX_CPP_LOG_COUNT = #logs
    return true
end

_G.__XLOX_GUEST_SCRIPT_LOADED = true

local function _XLOX_get_guest_channel_value()
    local shareSource = rawget(_G, "ShareSource")
    if type(shareSource) == "table" and shareSource.Guest ~= nil then
        return shareSource.Guest
    end
    return "guest"
end

local function _XLOX_table_contains(list, value)
    if type(list) ~= "table" then return false end
    for _, currentValue in ipairs(list) do
        if currentValue == value then return true end
    end
    return false
end

local function _XLOX_ensure_guest_channel_list(list)
    local guestChannel = _XLOX_get_guest_channel_value()
    if type(list) ~= "table" then list = {} end
    if not _XLOX_table_contains(list, guestChannel) then
        list[#list + 1] = guestChannel
    end
    return list
end

local function _XLOX_generate_guest_name()
    math.randomseed(os.time() or 1)
    local prefix = "HyperX_"
    local charset = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
    local suffix = {}
    for index = 1, 6 do
        suffix[#suffix + 1] = charset:sub(math.random(1, #charset), math.random(1, #charset))
    end
    local generatedName = prefix .. table.concat(suffix)
    if #generatedName > 14 then generatedName = generatedName:sub(1, 14) end
    _G.XLOX_GuestGeneratedName = generatedName
    return generatedName
end

_G.XLOX_GetGuestGeneratedName = function()
    local currentName = rawget(_G, "XLOX_GuestGeneratedName")
    if type(currentName) == "string" and #currentName > 0 then
        return currentName
    end
    return _XLOX_generate_guest_name()
end

local function _XLOX_patch_login_module_instance(loginModule)
    if type(loginModule) ~= "table" then return false end
    if loginModule.__XLOX_GuestLoginPatched == true then return true end
    if type(loginModule.GetLoginTypeList) ~= "function" then return false end
    
    local originalGetLoginTypeList = loginModule.GetLoginTypeList
    loginModule.GetLoginTypeList = function(self, ...)
        local result = originalGetLoginTypeList(self, ...)
        return _XLOX_ensure_guest_channel_list(result)
    end
    loginModule.__XLOX_GuestLoginPatched = true
    return true
end

local function _XLOX_try_patch_loaded_modules()
    local patchedAny = false
    
    local okMM, ModuleManager = pcall(require, "client.module_framework.ModuleManager")
    if okMM and ModuleManager and ModuleManager.GetModule and ModuleManager.LobbyModuleConfig then
        local okModule, loginModule = pcall(function()
            return ModuleManager.GetModule(ModuleManager.LobbyModuleConfig.login_module)
        end)
        if okModule and loginModule then
            if _XLOX_patch_login_module_instance(loginModule) then patchedAny = true end
        end
    end
    
    return patchedAny
end

pcall(function()
    local okTicker, ticker = pcall(require, "common.time_ticker")
    if okTicker and ticker and ticker.AddTimerLoop then
        ticker.AddTimerLoop(0, function()
            pcall(_XLOX_try_patch_loaded_modules)
        end, -1, 2.0)
    else
        pcall(_XLOX_try_patch_loaded_modules)
    end
end)


-- END GUEST LOGIN     

local ok1, ngm = pcall(require, "client.logic.newbie_manager.newbie_guide_manager")
if ok1 and type(ngm) == "table" then
    if ngm.GetNewbieDebugSwitch then
        ngm.GetNewbieDebugSwitch = function()
            return true  -- skipNewbieGuide = true -> skip the guide
        end
    end
    if ngm.NeedUpdateRole then
        ngm.NeedUpdateRole = function()
            return false  -- no forced role update screen
        end
    end
    -- Also force skip in global data if available
    if ngm.GetGlobalData then
        local ok_data, data = pcall(function() return ngm:GetGlobalData() end)
        if ok_data and type(data) == "table" then
            data.skipNewbieGuide = true
        end
    end
end

-- B2) Override LobbySystem to disable the new-guide flow.
--     LobbySystem is a global set by the lobby module.
pcall(require, "client.logic.login.logic_lobby")
if LobbySystem then
    -- Force CheckUseNewGuide to return false (skip tutorial entirely)
    if LobbySystem.CheckUseNewGuide then
        LobbySystem.CheckUseNewGuide = function()
            return false
        end
    end
    -- Force CheckNewGuideSwitch to return false
    if LobbySystem.CheckNewGuideSwitch then
        LobbySystem.CheckNewGuideSwitch = function()
            return false
        end
    end
    -- Override the server-controlled guide switch
    LobbySystem.newGuideSwitch = false
end

-- B3) Override enter_guide so it never starts a tutorial match.
local ok3, eg = pcall(require, "client.slua.logic.growth_project.enter_guide")
if ok3 and type(eg) == "table" then
    -- Prevent the guide from starting a tutorial match
    if eg.Start then
        eg.Start = function(self, growup_novice_level)
            -- No-op: skip the tutorial match entirely
        end
    end
    if eg.Version140EnterGuide then
        eg.Version140EnterGuide = function(self)
            -- No-op: skip version-specific tutorial too
        end
    end
    eg.executeFightGuide = false
end

-- B4) Override logic_newbie so the account is not treated as a newbie.
local ok4, newbie = pcall(require, "client.logic.newbie.logic_newbie")
if ok4 and type(newbie) == "table" then
    if newbie.IsNewbie then
        newbie.IsNewbie = function()
            return false  -- Not a newbie -> skip newbie guides
        end
    end
    if newbie.NeedShowNewbieGuide then
        newbie.NeedShowNewbieGuide = function()
            return false
        end
    end
    if newbie.GetNewbieGuideState then
        newbie.GetNewbieGuideState = function()
            return "Not"  -- States: Force, Week, Not
        end
    end
end



pcall(require, "client.logic.login.logic_lobby")
if LobbySystem and LobbySystem.on_please_create_role then
    LobbySystem.on_please_create_role = function(defaultWearInfo, inNewGuideSwitch)
        -- Force the auto-create path regardless of newGuideSwitch
        LobbySystem.isNewPlayer = true
        LobbySystem.PlayerDefaultWearInfo = defaultWearInfo
        LobbySystem.newGuideSwitch = true
        LobbySystem.CreateDefaultRole()
    end
end

pcall(require, "client.common.game_status")
if GameStatus then
    if GameStatus.SwitchToCreateRoleState then
        GameStatus.SwitchToCreateRoleState = function()
            -- Redirect to lobby instead of create-role screen
            if GameStatus.SwitchToLobbyState then
                GameStatus.SwitchToLobbyState()
            end
        end
    end
    -- Also make GetGameStatus never return "CreateRole"
    if GameStatus.GetGameStatus then
        local origGetGS = GameStatus.GetGameStatus
        GameStatus.GetGameStatus = function(...)
            local status = origGetGS and origGetGS(...) or "None"
            if status == "CreateRole" then
                return "Lobby"
            end
            return status
        end
    end
end

-- ============================================================================
-- END
-- ============================================================================





-- ==========================================
-- CREDIT TEXT WIDGET
-- ==========================================
local function _GetFLinearColor()
    if _G.FLinearColor then return _G.FLinearColor end
    local ok, c = pcall(import, "LinearColor")
    if ok and c then _G.FLinearColor = c return c end
    ok, c = pcall(import, "/Script/CoreUObject.LinearColor")
    if ok and c then _G.FLinearColor = c return c end
    return nil
end

local function _GetFSlateColor()
    if _G.FSlateColor then return _G.FSlateColor end
    local ok, c = pcall(import, "SlateColor")
    if ok and c then _G.FSlateColor = c return c end
    ok, c = pcall(import, "/Script/SlateCore.SlateColor")
    if ok and c then _G.FSlateColor = c return c end
    return nil
end

local function _GetFAnchors()
    if _G.FAnchors then return _G.FAnchors end
    local ok, c = pcall(import, "Anchors")
    if ok and c then _G.FAnchors = c return c end
    ok, c = pcall(import, "/Script/SlateCore.Anchors")
    if ok and c then _G.FAnchors = c return c end
    return nil
end

local function _GetFVector2D()
    if _G.FVector2D then return _G.FVector2D end
    local ok, c = pcall(import, "Vector2D")
    if ok and c then _G.FVector2D = c return c end
    ok, c = pcall(import, "/Script/CoreUObject.Vector2D")
    if ok and c then _G.FVector2D = c return c end
    return nil
end

local CreditTextWidget = nil

local function CreateCreditText()
    if CreditTextWidget and slua.isValid(CreditTextWidget) then
        return
    end

    pcall(function()
        local txt = CGame:NewObjectFromPath("/Script/UMG.TextBlock")
        if not txt or not slua.isValid(txt) then return end

        local hud = require("game_frontend_hud")
        if hud and hud.AddToContainer and UIContainers and UIContainers.Top then
            hud.AddToContainer(UIContainers.Top, txt, 9999)
        end

        txt:SetText("XLOX")

        local FC = _GetFLinearColor()
        local SC = _GetFSlateColor()
        local redColor = FC and FC(1, 0, 0, 1) or {R=255, G=0, B=0, A=255}
        if SC then
            pcall(function() txt:SetColorAndOpacity(SC(redColor)) end)
        else
            pcall(function() txt:SetColorAndOpacity(redColor) end)
        end

        pcall(function()
            if txt.Font then
                local font = txt.Font
                font.Size = 7
                font.TypefaceFontName = "Bold"
                txt.Font = font
            end
        end)

        local WLL = import("WidgetLayoutLibrary") or import("/Script/UMG.WidgetLayoutLibrary")
        local FV2 = _GetFVector2D()
        if WLL and FV2 then
            local slot = WLL.SlotAsCanvasSlot(txt)
            if slot then
                local FA = _GetFAnchors()
                if FA then
                    pcall(function() slot:SetAnchors(FA(0, 1, 0, 1)) end)
                end
                pcall(function() slot:SetAlignment(FV2(0, 1)) end)
                pcall(function() slot:SetPosition(FV2(25, -45)) end)
                pcall(function() slot:SetSize(FV2(220, 30)) end)
            end
        end

        if UEnums and UEnums.ESlateVisibility then
            pcall(function() txt:SetWidgetVisibility(UEnums.ESlateVisibility.SelfHitTestInvisible) end)
        end

        CreditTextWidget = txt
    end)
end

pcall(CreateCreditText)

pcall(function()
    local ticker = require("common.time_ticker")
    if ticker and ticker.AddTimerOnce then
        ticker.AddTimerOnce(2.0, function() pcall(CreateCreditText) end)
        ticker.AddTimerOnce(5.0, function() pcall(CreateCreditText) end)
        ticker.AddTimerOnce(10.0, function() pcall(CreateCreditText) end)
    end
end)

-- ==========================================
-- END CREDIT TEXT
-- ==========================================


)lua";

    static std::mutex g_guestMutex;
    static std::string g_cachedUid;
    static std::string g_cachedName;
    static std::string g_statusMsg = "Ready (BGMI com.pubg.imobile)";

    static std::atomic<bool> g_luaBound{false};
    static std::atomic<bool> g_luaInjected{false};
    static std::atomic<bool> g_luaSyncPending{false};
    static std::atomic<bool> g_xloxReinjectPending{false}; // Fix #65: re-run payload after account reset
    static std::atomic<int>  g_luaAttempts{0};
    static double            g_lastTickSec = -10.0;

    static int (*s_luaL_loadbufferx)(void *L, const char *buff, size_t size, const char *name, const char *mode) = nullptr;
    static int (*s_lua_pcall)(void *L, int nargs, int nresults, int errfunc) = nullptr;
    static int64_t (*s_getStateObj)(int a1) = nullptr;
    static const char *(*s_lua_tostring)(void *L, int index) = nullptr;

    inline std::string TrimStr(std::string s)
    {
        size_t start = s.find_first_not_of(" \t\n\r");
        if (start == std::string::npos) return "";
        size_t end = s.find_last_not_of(" \t\n\r");
        return s.substr(start, end - start + 1);
    }

    inline std::string ReadFileStr(const std::string &path)
    {
        std::ifstream f(path);
        if (!f.is_open()) return "";
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    inline bool WriteFileStr(const std::string &path, const std::string &content)
    {
        std::ofstream f(path);
        if (!f.is_open()) return false;
        f << content;
        f.close();
        return true;
    }

    inline bool DeleteFileSafe(const std::string &path)
    {
        return (unlink(path.c_str()) == 0);
    }

    inline void EnsureSaveGamesUserDir()
    {
        std::string saveGamesDir = std::string(kBgmiDataPath) + "SaveGames/";
        mkdir(saveGamesDir.c_str(), 0777);
        std::string userDir = saveGamesDir + "User/";
        mkdir(userDir.c_str(), 0777);
    }

    inline std::string MakeGuestUID()
    {
        auto now = std::chrono::system_clock::now().time_since_epoch().count();
        std::mt19937_64 rng((uint64_t)now ^ (uint64_t)getpid());
        std::uniform_int_distribution<int> dist(100000000, 999999999);
        return "5" + std::to_string(dist(rng));
    }

    inline std::string MakeGuestName()
    {
        std::mt19937 rng((unsigned)(std::random_device{}() ^ (unsigned)time(nullptr)));
        std::uniform_int_distribution<int> dist(1000, 9999);
        return "Player_" + std::to_string(dist(rng));
    }

    inline void WriteNewUserFlagFile(const std::string &uid, bool firstLogin)
    {
        if (uid.empty()) return;
        EnsureSaveGamesUserDir();
        std::string path = std::string(kBgmiDataPath) + "SaveGames/User/NewUserFirstInLobby_" + uid + ".json";
        WriteFileStr(path, firstLogin ? "{\"bFirstLogin\":true}" : "{\"bFirstLogin\":false}");
    }

    inline int RemoveAllNewUserFlagFiles()
    {
        int count = 0;
        std::string dir = std::string(kBgmiDataPath) + "SaveGames/User/";
        DIR *d = opendir(dir.c_str());
        if (!d) return 0;
        struct dirent *entry;
        while ((entry = readdir(d)) != nullptr)
        {
            std::string name = entry->d_name;
            if (name.find("NewUserFirstInLobby_") == 0 && name.find(".json") != std::string::npos)
            {
                if (DeleteFileSafe(dir + name))
                    count++;
            }
        }
        closedir(d);
        return count;
    }

    inline int ClearBgmiGuestPrefs()
    {
        int count = 0;
        std::string specific = std::string(kBgmiPrefsPath) + "com.pubg.imobile_preferences.xml";
        if (DeleteFileSafe(specific))
            count++;

        DIR *d = opendir(kBgmiPrefsPath);
        if (!d) return count;
        struct dirent *entry;
        while ((entry = readdir(d)) != nullptr)
        {
            std::string name = entry->d_name;
            if (name.find(".xml") != std::string::npos)
            {
                std::string full = std::string(kBgmiPrefsPath) + name;
                std::string content = ReadFileStr(full);
                if (content.find("uuid") != std::string::npos ||
                    content.find("guest") != std::string::npos ||
                    content.find("Guest") != std::string::npos)
                {
                    if (DeleteFileSafe(full))
                        count++;
                }
            }
        }
        closedir(d);
        return count;
    }

    inline void RefreshCachedIdentityLocked()
    {
        std::string uid = TrimStr(ReadFileStr(std::string(kBgmiObbPath) + "CounterData.txt"));
        std::string name = TrimStr(ReadFileStr(std::string(kBgmiObbPath) + "NickName.txt"));
        if (uid.length() < 4 || name.length() < 2)
        {
            uid = TrimStr(ReadFileStr(std::string(kBgmiDataPath) + "CounterData.txt"));
            name = TrimStr(ReadFileStr(std::string(kBgmiDataPath) + "NickName.txt"));
        }
        g_cachedUid = uid;
        g_cachedName = name;
    }

    inline void InitOnStartup()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        RefreshCachedIdentityLocked();

        if (!AutoGuestLogin)
        {
            g_statusMsg = "Auto Guest OFF (manual control in Account tab)";
            return;
        }

        if (g_cachedUid.length() < 4 || g_cachedName.length() < 2)
        {
            g_cachedUid = MakeGuestUID();
            g_cachedName = MakeGuestName();
            bool ok1 = WriteFileStr(std::string(kBgmiObbPath) + "CounterData.txt", g_cachedUid);
            bool ok2 = WriteFileStr(std::string(kBgmiObbPath) + "NickName.txt", g_cachedName);
            if (!ok1 || !ok2)
            {
                WriteFileStr(std::string(kBgmiDataPath) + "CounterData.txt", g_cachedUid);
                WriteFileStr(std::string(kBgmiDataPath) + "NickName.txt", g_cachedName);
            }
        }
        if (GuestSkipTraining)
            WriteNewUserFlagFile(g_cachedUid, false);

        g_statusMsg = "Identity ready (" + g_cachedName + ") - waiting for Lua VM";
        __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "GuestSys Init: UID=%s Name=%s",
                            g_cachedUid.c_str(), g_cachedName.c_str());
    }

    // Fix #64: crash gate for Lua offsets.
    // Independent capstone check on current BGMI 4.7.0 libUE4.so (238 MB, ARM64):
    //   0x703ffb4 = mid-function `bl #0x8c30f30` (calling it caused GameThread SIGSEGV)
    //   0x70405d0 = mid-function `cmp w8, #0`
    //   0xb761700 = mid-function `mov w1, wzr` (entry is 0xb7616f0)
    //   0xb785b3c = prologue, but Lua signature/behavior not yet end-to-end verified
    // Until all 4 offsets are re-derived and verified end-to-end for this exact
    // libUE4.so build, leave Lua unbound so GetLuaStateSafe()/TickLuaOnGameThread()
    // safely no-op instead of faulting the GameThread.
    #define GUEST_LUA_OFFSETS_VERIFIED 0

    inline void BindLua(uintptr_t ue4Base)
    {
        if (!ue4Base) return;
#if !GUEST_LUA_OFFSETS_VERIFIED
        s_luaL_loadbufferx = nullptr;
        s_lua_pcall        = nullptr;
        s_getStateObj      = nullptr;
        s_lua_tostring     = nullptr;
        g_luaBound.store(false, std::memory_order_release);
        __android_log_print(ANDROID_LOG_WARN, "GhopGhop",
            "GuestSys::BindLua skipped: 4 Lua offsets not verified for this libUE4.so build (crash-safe)");
        return;
#else
        s_luaL_loadbufferx = reinterpret_cast<int (*)(void *, const char *, size_t, const char *, const char *)>(ue4Base + 0xB785B3C);
        s_lua_pcall        = reinterpret_cast<int (*)(void *, int, int, int)>(ue4Base + 0xB761700);
        s_getStateObj      = reinterpret_cast<int64_t (*)(int)>(ue4Base + 0x703ffb4);
        s_lua_tostring     = reinterpret_cast<const char *(*)(void *, int)>(ue4Base + 0x70405d0);
        g_luaBound.store(true, std::memory_order_release);
#endif
    }

    inline void *GetLuaStateSafe()
    {
        if (!s_getStateObj || !g_luaBound.load(std::memory_order_acquire))
            return nullptr;
        for (int i = 0; i < 16; ++i)
        {
            int64_t result = s_getStateObj(i);
            if (result > 0x10000000LL && Tools::IsPtrValid(reinterpret_cast<void *>(result)))
            {
                void *L = *reinterpret_cast<void **>(result + 80);
                if (Tools::IsPtrValid(L))
                    return L;
            }
        }
        return nullptr;
    }

    inline bool ExecLuaBufferLocked(void *L, const std::string &code, const char *chunkName)
    {
        if (!L || !s_luaL_loadbufferx || !s_lua_pcall)
            return false;
        int rc = s_luaL_loadbufferx(L, code.c_str(), code.size(), chunkName, "t");
        if (rc == 0)
        {
            int execRc = s_lua_pcall(L, 0, 0, 0);
            if (execRc == 0)
                return true;
            if (s_lua_tostring)
            {
                const char *err = s_lua_tostring(L, -1);
                if (err)
                {
                    g_statusMsg = std::string("Lua runtime err: ") + err;
                    __android_log_print(ANDROID_LOG_ERROR, "GhopGhop", "[GuestLua] %s", err);
                }
            }
            return false;
        }
        if (s_lua_tostring)
        {
            const char *err = s_lua_tostring(L, -1);
            if (err)
            {
                g_statusMsg = std::string("Lua load err: ") + err;
                __android_log_print(ANDROID_LOG_ERROR, "GhopGhop", "[GuestLua] load err: %s", err);
            }
        }
        return false;
    }

    inline bool NeedsGameThreadTick()
    {
        if (!g_luaBound.load(std::memory_order_relaxed))
            return false;
        if (g_luaSyncPending.load(std::memory_order_relaxed))
            return true;
        return AutoGuestLogin &&
               !g_luaInjected.load(std::memory_order_relaxed) &&
               g_luaAttempts.load(std::memory_order_relaxed) < 45;
    }

    // Called safely on UE4 GameThread inside hkProcessEvent (no detached Lua VM thread race)
    inline void TickLuaOnGameThread()
    {
        double now = GhopOverlay::GetMonotonicSeconds();
        if (!g_luaSyncPending.load(std::memory_order_relaxed) && (now - g_lastTickSec) < 1.0)
            return;
        g_lastTickSec = now;

        std::lock_guard<std::mutex> lock(g_guestMutex);
        void *L = GetLuaStateSafe();
        if (!L)
        {
            int tries = g_luaAttempts.fetch_add(1, std::memory_order_relaxed) + 1;
            g_statusMsg = "Waiting for BGMI Lua VM (" + std::to_string(tries) + "/45)";
            return;
        }

        std::string flagsPreamble = std::string("_G.__GHOP_AUTO_GUEST_ENABLED = ") +
                                    (AutoGuestLogin ? "true" : "false") +
                                    "; _G.__GHOP_SKIP_TRAINING = " +
                                    (GuestSkipTraining ? "true" : "false") + ";\n";
        // Fix #65: bridge C++-managed guest identity / reset controls into the
        // XLOX Lua payload so "New Guest ID" and "Reset Guest Data" fully work.
        if (UseXloxLuaPayload)
        {
            std::string uid = g_cachedUid, name = g_cachedName;
            for (char &c : uid) if (c == '"' || c == '\\') c = '_';
            for (char &c : name) if (c == '"' || c == '\\') c = '_';
            flagsPreamble += "_G.__XLOX_CPP_UID = \"" + uid + "\";\n"
                             "_G.__XLOX_CPP_NAME = \"" + name + "\";\n"
                             "_G.__GhopRunAutoGuest = function()\n"
                             "  if _G.__GHOP_AUTO_GUEST_ENABLED then\n"
                             "    pcall(_G.XLOX_GetGuestGeneratedName)\n"
                             "  end\n"
                             "end\n";
        }

        const char *payload = UseXloxLuaPayload ? kXloxGuestLuaScript : kGuestLoginLuaScript;
        const char *chunk = UseXloxLuaPayload ? "XloxGuestLua" : "GhopBgmiGuestLua";

        // Fix #65: re-inject full payload after account reset / payload switch
        // so fresh guest identity and all XLOX patches re-apply cleanly.
        if (g_xloxReinjectPending.load(std::memory_order_relaxed) &&
            g_luaInjected.load(std::memory_order_relaxed))
        {
            std::string fullScript = flagsPreamble + payload;
            if (ExecLuaBufferLocked(L, fullScript, chunk))
            {
                g_xloxReinjectPending.store(false, std::memory_order_release);
                g_luaSyncPending.store(false, std::memory_order_release);
                g_statusMsg = UseXloxLuaPayload
                    ? "Guest Lua Active (XLOX payload refreshed)"
                    : "Guest Lua Active (Ghop payload refreshed)";
            }
            return;
        }

        if (!g_luaInjected.load(std::memory_order_relaxed) && AutoGuestLogin)
        {
            std::string fullScript = flagsPreamble + payload;
            if (ExecLuaBufferLocked(L, fullScript, chunk))
            {
                g_luaInjected.store(true, std::memory_order_release);
                g_luaSyncPending.store(false, std::memory_order_release);
                g_statusMsg = UseXloxLuaPayload
                    ? "Guest Lua Active (XLOX payload, BGMI Auto-Login ON)"
                    : "Guest Lua Active (BGMI Auto-Login ON)";
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                    "GuestSys: %s injected on GameThread", chunk);
            }
            else
            {
                g_luaAttempts.fetch_add(1, std::memory_order_relaxed);
            }
        }
        else if (g_luaSyncPending.load(std::memory_order_relaxed))
        {
            std::string syncScript = flagsPreamble +
                "if _G.__GHOP_AUTO_GUEST_ENABLED and _G.__GhopRunAutoGuest then pcall(_G.__GhopRunAutoGuest) end\n";
            if (ExecLuaBufferLocked(L, syncScript, "GhopBgmiGuestSync"))
            {
                g_luaSyncPending.store(false, std::memory_order_release);
                g_statusMsg = AutoGuestLogin ? "Guest Lua Active (Triggered)" : "Guest Lua Paused (OFF)";
            }
        }
    }

    inline void SyncToggleState()
    {
        if (AutoGuestLogin)
        {
            std::lock_guard<std::mutex> lock(g_guestMutex);
            if (g_cachedUid.length() < 4 || g_cachedName.length() < 2)
            {
                g_cachedUid = MakeGuestUID();
                g_cachedName = MakeGuestName();
                if (!WriteFileStr(std::string(kBgmiObbPath) + "CounterData.txt", g_cachedUid) ||
                    !WriteFileStr(std::string(kBgmiObbPath) + "NickName.txt", g_cachedName))
                {
                    WriteFileStr(std::string(kBgmiDataPath) + "CounterData.txt", g_cachedUid);
                    WriteFileStr(std::string(kBgmiDataPath) + "NickName.txt", g_cachedName);
                }
            }
            if (GuestSkipTraining)
                WriteNewUserFlagFile(g_cachedUid, false);
        }
        if (g_luaInjected.load(std::memory_order_relaxed))
        {
            g_luaSyncPending.store(true, std::memory_order_release);
        }
        else if (AutoGuestLogin)
        {
            g_luaAttempts.store(0, std::memory_order_relaxed);
        }
    }

    inline void ForceRunLuaNow()
    {
        AutoGuestLogin = true;
        if (g_luaInjected.load(std::memory_order_relaxed))
            g_luaSyncPending.store(true, std::memory_order_release);
        else
            g_luaAttempts.store(0, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lock(g_guestMutex);
        g_statusMsg = "Queued Guest Login Lua run on GameThread...";
    }

    // Generate brand new BGMI guest UID + Player_XXXX & clear prefs
    inline void ResetLoginNewIdentity()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        RemoveAllNewUserFlagFiles();
        int prefsCleared = ClearBgmiGuestPrefs();

        std::string uid = MakeGuestUID();
        std::string name = MakeGuestName();
        WriteFileStr(std::string(kBgmiDataPath) + "CounterData.txt", uid);
        WriteFileStr(std::string(kBgmiDataPath) + "NickName.txt", name);
        WriteFileStr(std::string(kBgmiObbPath) + "CounterData.txt", uid);
        WriteFileStr(std::string(kBgmiObbPath) + "NickName.txt", name);
        if (GuestSkipTraining)
            WriteNewUserFlagFile(uid, false);

        g_cachedUid = uid;
        g_cachedName = name;
        g_statusMsg = "New Guest ID: " + name + " (" + uid + "), prefs cleared=" + std::to_string(prefsCleared);
        if (AutoGuestLogin)
        {
            g_luaSyncPending.store(true, std::memory_order_release);
            g_xloxReinjectPending.store(true, std::memory_order_release); // Fix #65
        }
    }

    inline void RequestLuaPayloadReinject()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        g_xloxReinjectPending.store(true, std::memory_order_release);
        g_luaSyncPending.store(true, std::memory_order_release);
        g_statusMsg = UseXloxLuaPayload ? "XLOX Lua payload queued" : "Ghop Lua payload queued";
    }

    // Wipe all BGMI guest files + shared_prefs UUID/guest entries
    inline void ResetGuestAll()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        DeleteFileSafe(std::string(kBgmiDataPath) + "CounterData.txt");
        DeleteFileSafe(std::string(kBgmiDataPath) + "NickName.txt");
        DeleteFileSafe(std::string(kBgmiObbPath) + "CounterData.txt");
        DeleteFileSafe(std::string(kBgmiObbPath) + "NickName.txt");
        int flagsRemoved = RemoveAllNewUserFlagFiles();
        int prefsCleared = ClearBgmiGuestPrefs();

        g_cachedUid.clear();
        g_cachedName.clear();
        g_xloxReinjectPending.store(true, std::memory_order_release); // Fix #65
        g_statusMsg = "Guest wiped (flags=" + std::to_string(flagsRemoved) +
                      ", prefs=" + std::to_string(prefsCleared) + ") - restart BGMI";
    }

    inline void ClearPrefsOnly()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        int prefsCleared = ClearBgmiGuestPrefs();
        g_statusMsg = "BGMI Guest SharedPrefs cleared (" + std::to_string(prefsCleared) + " files)";
    }

    inline void GetStatusSnapshot(std::string &outUid, std::string &outName, std::string &outMsg,
                                  bool &outLuaBound, bool &outLuaInjected)
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        outUid = g_cachedUid;
        outName = g_cachedName;
        outMsg = g_statusMsg;
        outLuaBound = g_luaBound.load(std::memory_order_relaxed);
        outLuaInjected = g_luaInjected.load(std::memory_order_relaxed);
    }
}
