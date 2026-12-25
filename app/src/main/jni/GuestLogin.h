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

// BGMI-only (com.pubg.imobile) 100% Native C++ Offset/SDK Guest Auto-Login + Reset Suite
// Zero Lua VM hooks, zero XLOX scripts/widgets -> zero splash black-screen risk.
namespace GuestSys
{
    static constexpr const char *kBgmiDataPath  = "/storage/emulated/0/Android/data/com.pubg.imobile/files/";
    static constexpr const char *kBgmiObbPath   = "/storage/emulated/0/Android/obb/com.pubg.imobile/";
    static constexpr const char *kBgmiPrefsPath = "/data/data/com.pubg.imobile/shared_prefs/";

    static std::mutex g_guestMutex;
    static std::string g_cachedUid;
    static std::string g_cachedName;
    static std::string g_statusMsg = "Ready (Native Offset Guest Login)";

    static std::atomic<bool> g_hudReady{false};
    static std::atomic<bool> g_guestLoggedIn{false};
    static std::atomic<bool> g_manualTrigger{false};
    static std::atomic<int>  g_loginAttempts{0};
    static double            g_hudFirstSeenSec = -1.0;
    static double            g_lastTickSec = -10.0;
    static double            g_lastCacheScanSec = -10.0;

    // Cached native UE4 classes & UFunctions resolved in a single fast pass
    struct NativeGuestCache
    {
        bool resolved = false;
        SDK::UClass    *scriptHelperClass = nullptr;
        SDK::UClass    *imsdkHelperClass  = nullptr;
        SDK::UFunction *fnGetFrontendHud  = nullptr;
        SDK::UFunction *fnGuestLogin      = nullptr;
        SDK::UFunction *fnLogin           = nullptr;
        SDK::UFunction *fnGetLoginChannel = nullptr;
        SDK::UFunction *fnLogout          = nullptr;
        SDK::UFunction *fnImsdkGetInst    = nullptr;
        SDK::UFunction *fnImsdkGetOpenId  = nullptr;
        SDK::UFunction *fnImsdkGetPlat    = nullptr;
        SDK::UFunction *fnImsdkSetChannel = nullptr;
        SDK::UFunction *fnImsdkSetType    = nullptr;
        SDK::UFunction *fnImsdkStrToChan  = nullptr;
        SDK::UFunction *fnImsdkToTConnd   = nullptr;
        SDK::UFunction *fnImsdkContinue   = nullptr;
        SDK::UFunction *fnImsdkClearRes   = nullptr;
        SDK::UFunction *fnImsdkRecover    = nullptr;
    };
    static NativeGuestCache g_cache;

    template <size_t N>
    inline SDK::FString MakeStaticFString(const char16_t (&lit)[N])
    {
        struct RawFStr { const char16_t *Data; int32_t Count; int32_t Max; };
        static_assert(sizeof(SDK::FString) == sizeof(RawFStr), "FString size mismatch");
        RawFStr raw{ lit, static_cast<int32_t>(N), static_cast<int32_t>(N) };
        SDK::FString out;
        std::memcpy(&out, &raw, sizeof(RawFStr));
        return out;
    }

    inline SDK::FString MakeUtf16FString(const std::u16string &ws, std::u16string &backing)
    {
        backing = ws;
        struct RawFStr { const char16_t *Data; int32_t Count; int32_t Max; };
        RawFStr raw{
            backing.empty() ? nullptr : backing.c_str(),
            backing.empty() ? 0 : static_cast<int32_t>(backing.size() + 1),
            backing.empty() ? 0 : static_cast<int32_t>(backing.size() + 1)
        };
        SDK::FString out;
        std::memcpy(&out, &raw, sizeof(RawFStr));
        return out;
    }

    inline bool CallUFuncSafe(SDK::UObject *obj, SDK::UFunction *fn, void *params)
    {
        if (!Tools::IsPtrValid(obj) || !Tools::IsPtrValid(fn))
            return false;
        auto flags = fn->FunctionFlags;
        fn->FunctionFlags |= 0x400;
        obj->ProcessEvent(fn, params);
        fn->FunctionFlags = flags;
        return true;
    }

    inline void ResolveNativeObjectsLocked(double nowSec)
    {
        if (g_cache.resolved)
            return;
        if ((nowSec - g_lastCacheScanSec) < 3.0)
            return;
        g_lastCacheScanSec = nowSec;

        if (!SDK::FName::GNames || !SDK::UObject::GUObjectArray)
            return;

        auto &objs = SDK::UObject::GetGlobalObjects();
        int total = objs.Num();
        for (int i = 0; i < total; ++i)
        {
            SDK::UObject *obj = objs.GetByIndex(i);
            if (!Tools::IsPtrValid(obj))
                continue;

            std::string shortName = obj->GetName();
            if (shortName == "ScriptHelperClient")
            {
                if (obj->GetFullName() == "Class Client.ScriptHelperClient")
                    g_cache.scriptHelperClass = static_cast<SDK::UClass *>(obj);
            }
            else if (shortName == "IMSDKHelper")
            {
                if (obj->GetFullName() == "Class ClientNet.IMSDKHelper")
                    g_cache.imsdkHelperClass = static_cast<SDK::UClass *>(obj);
            }
            else if (shortName == "GetFirstGameFrontendHUD")
            {
                if (obj->GetFullName() == "Function Client.GameBackendHUD.GetFirstGameFrontendHUD")
                    g_cache.fnGetFrontendHud = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GuestLogin")
            {
                if (obj->GetFullName() == "Function Client.ScriptHelperClient.GuestLogin")
                    g_cache.fnGuestLogin = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "Login")
            {
                if (obj->GetFullName() == "Function Client.ScriptHelperClient.Login")
                    g_cache.fnLogin = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GetLoginChannel")
            {
                if (obj->GetFullName() == "Function Client.ScriptHelperClient.GetLoginChannel")
                    g_cache.fnGetLoginChannel = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "Logout")
            {
                if (obj->GetFullName() == "Function Client.ScriptHelperClient.Logout")
                    g_cache.fnLogout = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GetInstance")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.GetInstance")
                    g_cache.fnImsdkGetInst = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GetOpenId")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.GetOpenId")
                    g_cache.fnImsdkGetOpenId = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GetCurLoginPlatform")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.GetCurLoginPlatform")
                    g_cache.fnImsdkGetPlat = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "SetChannel")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.SetChannel")
                    g_cache.fnImsdkSetChannel = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "SetLoginType")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.SetLoginType")
                    g_cache.fnImsdkSetType = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "ConvertStrToIMSDKChannel")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.ConvertStrToIMSDKChannel")
                    g_cache.fnImsdkStrToChan = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "ConvertIMSDKChannel2TConndChannel")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.ConvertIMSDKChannel2TConndChannel")
                    g_cache.fnImsdkToTConnd = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "ContinueLoginWithLocalResult")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.ContinueLoginWithLocalResult")
                    g_cache.fnImsdkContinue = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "ClearLoginResult")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.ClearLoginResult")
                    g_cache.fnImsdkClearRes = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "RecoverGuest")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.RecoverGuest")
                    g_cache.fnImsdkRecover = static_cast<SDK::UFunction *>(obj);
            }
        }

        if (g_cache.scriptHelperClass && g_cache.fnGetFrontendHud &&
            (g_cache.fnGuestLogin || g_cache.fnLogin))
        {
            g_cache.resolved = true;
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: Native UE4 offsets resolved (GuestLogin=%d, Login=%d, IMSDK=%d)",
                g_cache.fnGuestLogin ? 1 : 0,
                g_cache.fnLogin ? 1 : 0,
                g_cache.imsdkHelperClass ? 1 : 0);
        }
    }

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
        std::mt19937_64 rng(static_cast<uint64_t>(now) ^ static_cast<uint64_t>(getpid()));
        std::uniform_int_distribution<int> dist(100000000, 999999999);
        return "5" + std::to_string(dist(rng));
    }

    inline std::string MakeGuestName()
    {
        std::mt19937 rng(static_cast<unsigned>(std::random_device{}() ^ static_cast<unsigned>(time(nullptr))));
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
            g_statusMsg = "Auto Guest OFF (manual control in Guest tab)";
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

        g_statusMsg = "Identity ready (" + g_cachedName + ") - waiting FrontendHUD";
        __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "GuestSys Init: UID=%s Name=%s",
                            g_cachedUid.c_str(), g_cachedName.c_str());
    }

    inline SDK::UGameFrontendHUD *GetFrontendHudSafe(SDK::UObject *world)
    {
        if (!Tools::IsPtrValid(world) || !g_cache.fnGetFrontendHud)
            return nullptr;
        SDK::UGameBackendHUD *backend = SDK::UGameBackendHUD::GetInstance();
        if (!Tools::IsPtrValid(backend))
            return nullptr;
        SDK::UGameBackendHUD_GetFirstGameFrontendHUD_Params params{};
        params.WorldContextObject = world;
        if (!CallUFuncSafe(backend, g_cache.fnGetFrontendHud, &params))
            return nullptr;
        return Tools::IsPtrValid(params.ReturnValue) ? params.ReturnValue : nullptr;
    }

    inline SDK::UIMSDKHelper *GetImsdkSafe()
    {
        if (!g_cache.imsdkHelperClass || !g_cache.fnImsdkGetInst)
            return nullptr;
        SDK::UObject *defObj = g_cache.imsdkHelperClass->GetDefaultObject(false);
        if (!Tools::IsPtrValid(defObj))
            return nullptr;
        SDK::UIMSDKHelper_GetInstance_Params params{};
        if (!CallUFuncSafe(defObj, g_cache.fnImsdkGetInst, &params))
            return nullptr;
        return Tools::IsPtrValid(params.ReturnValue) ? params.ReturnValue : nullptr;
    }

    inline std::string GetImsdkOpenIdSafe(SDK::UIMSDKHelper *imsdk)
    {
        if (!Tools::IsPtrValid(imsdk) || !g_cache.fnImsdkGetOpenId)
            return "";
        SDK::UIMSDKHelper_GetOpenId_Params params{};
        if (!CallUFuncSafe(imsdk, g_cache.fnImsdkGetOpenId, &params))
            return "";
        return params.ReturnValue.ToString();
    }

    inline std::string GetImsdkPlatformSafe(SDK::UIMSDKHelper *imsdk)
    {
        if (!Tools::IsPtrValid(imsdk) || !g_cache.fnImsdkGetPlat)
            return "";
        SDK::UIMSDKHelper_GetCurLoginPlatform_Params params{};
        if (!CallUFuncSafe(imsdk, g_cache.fnImsdkGetPlat, &params))
            return "";
        return params.ReturnValue.ToString();
    }

    inline bool NeedsGameThreadTick()
    {
        if (g_manualTrigger.load(std::memory_order_relaxed))
            return true;
        return AutoGuestLogin &&
               !g_guestLoggedIn.load(std::memory_order_relaxed) &&
               g_loginAttempts.load(std::memory_order_relaxed) < 4;
    }

    // Runs strictly on UE4 GameThread inside hkProcessEvent — pure C++ SDK offsets, NO Lua.
    inline void TickNativeOnGameThread(SDK::UObject *world, bool inMatch)
    {
        static thread_local bool t_inGuestTick = false;
        if (t_inGuestTick)
            return;

        if (inMatch)
        {
            g_guestLoggedIn.store(true, std::memory_order_release);
            g_manualTrigger.store(false, std::memory_order_release);
            return;
        }

        double now = GhopOverlay::GetMonotonicSeconds();
        bool manual = g_manualTrigger.load(std::memory_order_relaxed);
        double interval = manual ? 0.5 : 3.0;
        if ((now - g_lastTickSec) < interval)
            return;
        g_lastTickSec = now;

        t_inGuestTick = true;
        struct ReentrancyReset { bool &flag; ~ReentrancyReset() { flag = false; } } guard{t_inGuestTick};

        std::lock_guard<std::mutex> lock(g_guestMutex);

        if (!Tools::IsPtrValid(world))
        {
            g_statusMsg = "Waiting for UE4 World...";
            return;
        }

        ResolveNativeObjectsLocked(now);
        SDK::UGameFrontendHUD *hud = GetFrontendHudSafe(world);
        if (!Tools::IsPtrValid(hud))
        {
            g_statusMsg = "Waiting for BGMI FrontendHUD...";
            return;
        }

        g_hudReady.store(true, std::memory_order_release);
        if (g_hudFirstSeenSec < 0.0)
            g_hudFirstSeenSec = now;

        // Native offset on UGameFrontendHUD (0x0595)
        if (AutoGuestLogin)
            hud->bAutoLoginEnable = true;

        // Wait 6s after FrontendHUD first appears so Splash + Login UI settle (never black-screen)
        double settledSec = now - g_hudFirstSeenSec;
        if (!manual && settledSec < 6.0)
        {
            g_statusMsg = "FrontendHUD ready - settling Login UI (" +
                          std::to_string(static_cast<int>(6.0 - settledSec) + 1) + "s)";
            return;
        }

        SDK::UIMSDKHelper *imsdk = GetImsdkSafe();
        if (Tools::IsPtrValid(imsdk))
        {
            std::string openId = GetImsdkOpenIdSafe(imsdk);
            if (!openId.empty())
            {
                std::string plat = GetImsdkPlatformSafe(imsdk);
                g_guestLoggedIn.store(true, std::memory_order_release);
                g_manualTrigger.store(false, std::memory_order_release);
                g_statusMsg = "Logged In (" + (plat.empty() ? "Active" : plat) + ")";
                return;
            }
        }

        int attempt = g_loginAttempts.fetch_add(1, std::memory_order_relaxed) + 1;
        bool triggered = false;

        // Path 1: IMSDKHelper SetChannel("Guest") + SetLoginType("Guest")
        if (Tools::IsPtrValid(imsdk))
        {
            if (g_cache.fnImsdkSetChannel)
            {
                SDK::UIMSDKHelper_SetChannel_Params p{};
                p.InIMSDKChannelName = MakeStaticFString(u"Guest");
                CallUFuncSafe(imsdk, g_cache.fnImsdkSetChannel, &p);
            }
            if (g_cache.fnImsdkSetType)
            {
                SDK::UIMSDKHelper_SetLoginType_Params p{};
                p.InIMSDKChannelName = MakeStaticFString(u"Guest");
                CallUFuncSafe(imsdk, g_cache.fnImsdkSetType, &p);
            }
        }

        // Path 2: Native UScriptHelperClient::GuestLogin() via ProcessEvent
        if (g_cache.scriptHelperClass && g_cache.fnGuestLogin)
        {
            SDK::UObject *defObj = g_cache.scriptHelperClass->GetDefaultObject(false);
            if (Tools::IsPtrValid(defObj))
            {
                SDK::UScriptHelperClient_GuestLogin_Params p{};
                if (CallUFuncSafe(defObj, g_cache.fnGuestLogin, &p))
                    triggered = true;
            }
        }

        // Path 3 (fallback / second pass): resolve Guest channel dynamically and call Login()
        if ((attempt >= 2 || !triggered) && Tools::IsPtrValid(imsdk) &&
            g_cache.scriptHelperClass && g_cache.fnLogin)
        {
            int imsdkChan = -1;
            if (g_cache.fnImsdkStrToChan)
            {
                SDK::UIMSDKHelper_ConvertStrToIMSDKChannel_Params cp{};
                cp.strChannel = MakeStaticFString(u"Guest");
                if (CallUFuncSafe(imsdk, g_cache.fnImsdkStrToChan, &cp))
                    imsdkChan = cp.ReturnValue;
            }
            int tconndChan = -1;
            if (imsdkChan >= 0 && g_cache.fnImsdkToTConnd)
            {
                SDK::UIMSDKHelper_ConvertIMSDKChannel2TConndChannel_Params tp{};
                tp.InIMSDKChannelId = imsdkChan;
                if (CallUFuncSafe(imsdk, g_cache.fnImsdkToTConnd, &tp))
                    tconndChan = tp.ReturnValue;
            }
            if (tconndChan > 0)
            {
                SDK::UObject *defObj = g_cache.scriptHelperClass->GetDefaultObject(false);
                if (Tools::IsPtrValid(defObj))
                {
                    SDK::UScriptHelperClient_Login_Params lp{};
                    lp.Channel = static_cast<uint32_t>(tconndChan);
                    lp.ClientNetInterface = hud->ClientNetInterface;
                    if (CallUFuncSafe(defObj, g_cache.fnLogin, &lp))
                        triggered = true;
                }
            }
        }

        g_manualTrigger.store(false, std::memory_order_release);
        if (triggered)
        {
            g_statusMsg = "Native GuestLogin triggered (attempt " + std::to_string(attempt) + "/4)";
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: Native GuestLogin triggered (attempt %d)", attempt);
        }
        else
        {
            g_statusMsg = "Waiting for Login UI / functions (" + std::to_string(attempt) + "/4)";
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
            g_loginAttempts.store(0, std::memory_order_relaxed);
            g_guestLoggedIn.store(false, std::memory_order_release);
            g_statusMsg = "Native Auto Guest ON";
        }
        else
        {
            std::lock_guard<std::mutex> lock(g_guestMutex);
            g_manualTrigger.store(false, std::memory_order_release);
            g_statusMsg = "Auto Guest Paused (OFF)";
        }
    }

    inline void ForceNativeGuestLoginNow()
    {
        AutoGuestLogin = true;
        g_guestLoggedIn.store(false, std::memory_order_release);
        g_loginAttempts.store(0, std::memory_order_relaxed);
        g_manualTrigger.store(true, std::memory_order_release);
        std::lock_guard<std::mutex> lock(g_guestMutex);
        g_statusMsg = "Queued Native GuestLogin on GameThread...";
    }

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
        g_guestLoggedIn.store(false, std::memory_order_release);
        g_loginAttempts.store(0, std::memory_order_relaxed);
        if (AutoGuestLogin)
            g_manualTrigger.store(true, std::memory_order_release);

        g_statusMsg = "New Guest ID: " + name + " (" + uid + "), prefs cleared=" + std::to_string(prefsCleared);
    }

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
        g_guestLoggedIn.store(false, std::memory_order_release);
        g_loginAttempts.store(0, std::memory_order_relaxed);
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
                                  bool &outHudReady, bool &outLoggedIn)
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        outUid = g_cachedUid;
        outName = g_cachedName;
        outMsg = g_statusMsg;
        outHudReady = g_hudReady.load(std::memory_order_relaxed);
        outLoggedIn = g_guestLoggedIn.load(std::memory_order_relaxed);
    }
}
