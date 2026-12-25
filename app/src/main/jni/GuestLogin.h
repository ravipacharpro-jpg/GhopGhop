#pragma once

#include <algorithm>
#include <atomic>
#include <cctype>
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

// BGMI-only (com.pubg.imobile) 100% Native C++ Offset/SDK Guest Auto-Login + Training Skip + Full Reset
// Zero Lua VM hooks, zero XLOX scripts/widgets.
namespace GuestSys
{
    static constexpr const char *kBgmiDataPath     = "/storage/emulated/0/Android/data/com.pubg.imobile/files/";
    static constexpr const char *kBgmiObbPath      = "/storage/emulated/0/Android/obb/com.pubg.imobile/";
    static constexpr const char *kBgmiSaveGamesDir = "/storage/emulated/0/Android/data/com.pubg.imobile/files/UE4Game/ShadowTrackerExtra/ShadowTrackerExtra/Saved/SaveGames/";
    static constexpr const char *kBgmiPrefsPath    = "/data/data/com.pubg.imobile/shared_prefs/";
    static constexpr const char *kBgmiAppFilesPath = "/data/data/com.pubg.imobile/files/";
    static constexpr const char *kBgmiAppDbPath    = "/data/data/com.pubg.imobile/databases/";

    static std::mutex g_guestMutex;
    static std::string g_cachedUid;
    static std::string g_cachedName;
    static std::string g_cachedOpenId;
    static std::string g_statusMsg = "Ready (Native Offset Guest Login)";

    static std::atomic<bool> g_hudReady{false};
    static std::atomic<bool> g_updateFinished{false};
    static std::atomic<bool> g_enteredLobby{false};
    static std::atomic<bool> g_guestLoggedIn{false};
    static std::atomic<bool> g_manualTrigger{false};
    static std::atomic<bool> g_openIdFlagWritten{false};
    static std::atomic<bool> g_pendingInMemoryLogout{false};
    static std::atomic<bool> g_pendingAutoLoginAfterReset{false};
    static std::atomic<int>  g_loginAttempts{0};
    static std::atomic<int>  g_openIdCheckAttempts{0};
    static double            g_hudFirstSeenSec = -1.0;
    static double            g_updateFinishedSec = -1.0;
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
        SDK::UFunction *fnLogoutAll       = nullptr;
        SDK::UFunction *fnNotifyBeginner  = nullptr;
        SDK::UFunction *fnImsdkGetInst    = nullptr;
        SDK::UFunction *fnImsdkGetOpenId  = nullptr;
        SDK::UFunction *fnImsdkGetChanNick = nullptr; // Fix #66: real guest nickname
        SDK::UFunction *fnImsdkGetPlat    = nullptr;
        SDK::UFunction *fnImsdkGetLastCh  = nullptr;
        SDK::UFunction *fnImsdkSaveLastCh = nullptr;
        SDK::UFunction *fnImsdkSetChannel = nullptr;
        SDK::UFunction *fnImsdkSetType    = nullptr;
        SDK::UFunction *fnImsdkStrToChan  = nullptr;
        SDK::UFunction *fnImsdkToTConnd   = nullptr;
        SDK::UFunction *fnImsdkContinue   = nullptr;
        SDK::UFunction *fnImsdkClearRes   = nullptr;
        SDK::UFunction *fnImsdkLogoutWith = nullptr;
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
            else if (shortName == "LogoutAllDevices")
            {
                if (obj->GetFullName() == "Function Client.ScriptHelperClient.LogoutAllDevices")
                    g_cache.fnLogoutAll = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "NotifyBeginnerFinishedGuideUpdated")
            {
                if (obj->GetFullName() == "Function Client.ScriptHelperClient.NotifyBeginnerFinishedGuideUpdated")
                    g_cache.fnNotifyBeginner = static_cast<SDK::UFunction *>(obj);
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
            else if (shortName == "GetChannelNickname")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.GetChannelNickname")
                    g_cache.fnImsdkGetChanNick = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GetCurLoginPlatform")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.GetCurLoginPlatform")
                    g_cache.fnImsdkGetPlat = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "GetLastIMSDKChannelID")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.GetLastIMSDKChannelID")
                    g_cache.fnImsdkGetLastCh = static_cast<SDK::UFunction *>(obj);
            }
            else if (shortName == "SaveLastIMSDKChannelID")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.SaveLastIMSDKChannelID")
                    g_cache.fnImsdkSaveLastCh = static_cast<SDK::UFunction *>(obj);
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
            else if (shortName == "LogoutWith")
            {
                if (obj->GetFullName() == "Function ClientNet.IMSDKHelper.LogoutWith")
                    g_cache.fnImsdkLogoutWith = static_cast<SDK::UFunction *>(obj);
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
                "GuestSys: Native UE4 offsets resolved (GuestLogin=%d, Login=%d, IMSDK=%d, Clear=%d)",
                g_cache.fnGuestLogin ? 1 : 0,
                g_cache.fnLogin ? 1 : 0,
                g_cache.imsdkHelperClass ? 1 : 0,
                g_cache.fnImsdkClearRes ? 1 : 0);
        }
    }

    inline std::string TrimStr(std::string s)
    {
        size_t start = s.find_first_not_of(" \t\n\r");
        if (start == std::string::npos) return "";
        size_t end = s.find_last_not_of(" \t\n\r");
        return s.substr(start, end - start + 1);
    }

    inline std::string ToLowerStr(std::string s)
    {
        for (char &c : s)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    inline std::string SanitizeIdForFilename(const std::string &raw)
    {
        std::string out;
        out.reserve(raw.size());
        for (char c : raw)
        {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')
                out.push_back(c);
        }
        return out;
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

    inline bool DirExists(const std::string &path)
    {
        struct stat st{};
        return (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode));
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

    inline void WriteNewUserFlagFile(const std::string &uidOrOpenId, bool firstLogin)
    {
        std::string cleanId = SanitizeIdForFilename(uidOrOpenId);
        if (cleanId.empty()) return;

        const char *json = firstLogin ? "{\"bFirstLogin\":true}" : "{\"bFirstLogin\":false}";
        EnsureSaveGamesUserDir();
        WriteFileStr(std::string(kBgmiDataPath) + "SaveGames/User/NewUserFirstInLobby_" + cleanId + ".json", json);

        // Also mirror into UE4 Saved/SaveGames paths if they already exist
        if (DirExists(kBgmiSaveGamesDir))
        {
            std::string ue4User = std::string(kBgmiSaveGamesDir) + "User/";
            mkdir(ue4User.c_str(), 0777);
            WriteFileStr(ue4User + "NewUserFirstInLobby_" + cleanId + ".json", json);
            WriteFileStr(std::string(kBgmiSaveGamesDir) + "NewUserFirstInLobby_" + cleanId + ".json", json);
        }
    }

    inline int RemoveNewUserFlagsInDir(const std::string &dir)
    {
        int count = 0;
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

    inline int RemoveAllNewUserFlagFiles()
    {
        int count = 0;
        count += RemoveNewUserFlagsInDir(std::string(kBgmiDataPath) + "SaveGames/User/");
        count += RemoveNewUserFlagsInDir(std::string(kBgmiSaveGamesDir) + "User/");
        count += RemoveNewUserFlagsInDir(std::string(kBgmiSaveGamesDir));
        return count;
    }

    inline bool ContainsAuthKeyword(const std::string &lowerStr)
    {
        return lowerStr.find("uuid") != std::string::npos ||
               lowerStr.find("guest") != std::string::npos ||
               lowerStr.find("imsdk") != std::string::npos ||
               lowerStr.find("itop") != std::string::npos ||
               lowerStr.find("msdk") != std::string::npos ||
               lowerStr.find("openid") != std::string::npos ||
               lowerStr.find("open_id") != std::string::npos ||
               lowerStr.find("login_result") != std::string::npos ||
               lowerStr.find("token") != std::string::npos;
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
            if (name.find(".xml") == std::string::npos)
                continue;
            std::string lowName = ToLowerStr(name);
            std::string full = std::string(kBgmiPrefsPath) + name;
            if (ContainsAuthKeyword(lowName))
            {
                if (DeleteFileSafe(full))
                    count++;
                continue;
            }
            std::string contentLow = ToLowerStr(ReadFileStr(full));
            if (ContainsAuthKeyword(contentLow))
            {
                if (DeleteFileSafe(full))
                    count++;
            }
        }
        closedir(d);
        return count;
    }

    // Clean IMSDK / iTOP cache files & UE4 UiTOPPrefs savegames inside BGMI sandbox
    inline int ClearImsdkLocalCaches()
    {
        int count = 0;

        auto cleanMatchingDir = [&count](const std::string &dir, bool matchSavLogin) {
            DIR *d = opendir(dir.c_str());
            if (!d) return;
            struct dirent *entry;
            while ((entry = readdir(d)) != nullptr)
            {
                std::string name = entry->d_name;
                if (name == "." || name == "..")
                    continue;
                std::string low = ToLowerStr(name);
                bool isAuthFile = ContainsAuthKeyword(low) ||
                                  low.find("gcloud") != std::string::npos ||
                                  low.find("im_") == 0;
                if (matchSavLogin && low.find(".sav") != std::string::npos &&
                    (low.find("itop") != std::string::npos ||
                     low.find("imsdk") != std::string::npos ||
                     low.find("login") != std::string::npos ||
                     low.find("guest") != std::string::npos))
                {
                    isAuthFile = true;
                }
                if (isAuthFile)
                {
                    if (DeleteFileSafe(dir + name))
                        count++;
                }
            }
            closedir(d);
        };

        cleanMatchingDir(kBgmiAppDbPath, false);
        cleanMatchingDir(kBgmiAppFilesPath, false);
        cleanMatchingDir(kBgmiSaveGamesDir, true);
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
        // Fix #74: Guest login ALWAYS default ON at startup.
        AutoGuestLogin = true;
        GuestSkipTraining = true;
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
        return TrimStr(params.ReturnValue.ToString());
    }

    inline std::string GetImsdkChannelNicknameSafe(SDK::UIMSDKHelper *imsdk)
    {
        if (!Tools::IsPtrValid(imsdk) || !g_cache.fnImsdkGetChanNick)
            return "";
        SDK::UIMSDKHelper_GetChannelNickname_Params params{};
        if (!CallUFuncSafe(imsdk, g_cache.fnImsdkGetChanNick, &params))
            return "";
        return TrimStr(params.ReturnValue.ToString());
    }

    inline std::string GetImsdkPlatformSafe(SDK::UIMSDKHelper *imsdk)
    {
        if (!Tools::IsPtrValid(imsdk) || !g_cache.fnImsdkGetPlat)
            return "";
        SDK::UIMSDKHelper_GetCurLoginPlatform_Params params{};
        if (!CallUFuncSafe(imsdk, g_cache.fnImsdkGetPlat, &params))
            return "";
        return TrimStr(params.ReturnValue.ToString());
    }

    inline void PerformInMemoryLogoutLocked(SDK::UGameFrontendHUD *hud, SDK::UIMSDKHelper *imsdk)
    {
        // Fix #69: 5s debounce so double-tapping "New Guest ID" / "Reset Guest Data"
        // cannot run ClearLoginResult twice within a second and kick the session.
        static double s_lastClearSec = -100.0;
        double nowClear = GhopOverlay::GetMonotonicSeconds();
        if (nowClear - s_lastClearSec < 5.0)
        {
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: ClearLoginResult debounced (%.1fs since last)", nowClear - s_lastClearSec);
            return;
        }
        s_lastClearSec = nowClear;

        if (Tools::IsPtrValid(hud))
            hud->bAutoLoginEnable = false;

        // Fix #66 (live-log verified): do NOT call UIMSDKHelper::LogoutWith mid-session.
        // LogoutWith tears down the IMSDK channel while TConnd is still active, producing
        // "Data connection termination" / data conflict right after guest login.
        // Only clear the cached local login result (no channel/connection teardown).
        if (Tools::IsPtrValid(imsdk) && g_cache.fnImsdkClearRes)
        {
            SDK::UIMSDKHelper_ClearLoginResult_Params cp{};
            CallUFuncSafe(imsdk, g_cache.fnImsdkClearRes, &cp);
        }
        __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "GuestSys: In-memory IMSDK ClearLoginResult executed");
    }

    inline bool NeedsGameThreadTick()
    {
        if (AutoGuestLogin ||
            g_pendingInMemoryLogout.load(std::memory_order_relaxed) ||
            g_manualTrigger.load(std::memory_order_relaxed))
            return true;

        if (GuestSkipTraining &&
            !g_openIdFlagWritten.load(std::memory_order_relaxed) &&
            g_openIdCheckAttempts.load(std::memory_order_relaxed) < 20)
            return true;

        return false;
    }

    // Native Training Skip hooks inside hkProcessEvent (fast fnNm pre-filter)
    inline bool PreProcessEventSkipTraining(SDK::UObject *pObj, const char *fnNm, const char *outNm, void *pArgs)
    {
        if (!GuestSkipTraining || !fnNm)
            return false;

        if (pArgs && strcmp(fnNm, "NotifyBeginnerFinishedGuideUpdated") == 0)
        {
            auto *gp = reinterpret_cast<SDK::UScriptHelperClient_NotifyBeginnerFinishedGuideUpdated_Params *>(pArgs);
            gp->GuideSwitch = false;
            return false;
        }

        if (strcmp(fnNm, "HandleNewbieGuideBegin") == 0)
        {
            if (Tools::IsPtrValid(pObj))
            {
                auto *comp = reinterpret_cast<SDK::UNewbieGuideComponent *>(pObj);
                comp->OpenNewbieGuideSwitch = false;
                comp->IsStartShowingGuide = false;
            }
            return true; // block guide start completely
        }

        if (pArgs && strcmp(fnNm, "ShowHideGuide") == 0 &&
            outNm && strcmp(outNm, "NewbieGuideComponent") == 0)
        {
            auto *sp = reinterpret_cast<SDK::UNewbieGuideComponent_ShowHideGuide_Params *>(pArgs);
            sp->bShow = false;
            return false;
        }

        if (pArgs && strcmp(fnNm, "InitComponent") == 0 &&
            outNm && strcmp(outNm, "NewbieGuideComponent") == 0)
        {
            return false;
        }

        if (strcmp(fnNm, "OnCreateAndShow") == 0 &&
            outNm && strcmp(outNm, "NewbieGuideWidget") == 0)
        {
            return true; // suppress NewbieGuideWidget creation/display
        }

        return false;
    }

    inline void PostProcessEventSkipTraining(SDK::UObject *pObj, const char *fnNm, const char *outNm, void *pArgs)
    {
        if (!GuestSkipTraining || !fnNm)
            return;

        if (pArgs && (strcmp(fnNm, "GetIsAllowNewGuide") == 0 || strcmp(fnNm, "GetIsAllowLuaNewGuide") == 0))
        {
            *reinterpret_cast<bool *>(pArgs) = false;
        }
        else if (strcmp(fnNm, "InitComponent") == 0 &&
                 outNm && strcmp(outNm, "NewbieGuideComponent") == 0 &&
                 Tools::IsPtrValid(pObj))
        {
            auto *comp = reinterpret_cast<SDK::UNewbieGuideComponent *>(pObj);
            comp->OpenNewbieGuideSwitch = false;
            comp->IsStartShowingGuide = false;
        }
    }

    inline void SuppressControllerNewbieComp(SDK::ASTExtraPlayerController *pc)
    {
        if (!GuestSkipTraining || !Tools::IsPtrValid(pc))
            return;
        SDK::UNewbieGuideComponent *comp = pc->NewbieComponent;
        if (Tools::IsPtrValid(comp))
        {
            comp->OpenNewbieGuideSwitch = false;
            comp->IsStartShowingGuide = false;
        }
    }

    inline void ObserveLoginFlowEvent(const char *fnNm)
    {
        if (!fnNm) return;
        if (strcmp(fnNm, "OnCheckUpdateStateFinished") == 0 ||
            strcmp(fnNm, "OnNotUpdateFinished") == 0 ||
            strcmp(fnNm, "OnRefreshAccountInfo") == 0)
        {
            if (!g_updateFinished.exchange(true, std::memory_order_acq_rel))
                g_updateFinishedSec = GhopOverlay::GetMonotonicSeconds();
        }
        else if (strcmp(fnNm, "OnEnterLobbyReloadLocalizationResource") == 0 ||
                 strcmp(fnNm, "GEMReportEnterLobbyEvent") == 0)
        {
            if (!g_enteredLobby.exchange(true, std::memory_order_acq_rel))
            {
                g_guestLoggedIn.store(true, std::memory_order_release);
                g_manualTrigger.store(false, std::memory_order_release);
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                    "GuestSys: Entered Lobby via %s -> Guest login complete", fnNm);
            }
        }
    }

    // While AutoGuestLogin is ON, lock login entrypoints to Guest (channel 5):
    //  - ScriptHelperClient.Login / LoginWithExtraInfo -> force Channel=5
    //  - ScriptHelperClient.GuestLogin -> block (opens MundoGoogleAuthActivity) & queue Guest Login(5)
    //  - IMSDKHelper.SetChannel / SetLoginType / SaveLastIMSDKChannelID -> force Guest
    // Returns true when the UFunction should be blocked.
    inline bool EnforceGuestLoginChannel(const char *fnNm, const char *outNm, void *pArgs)
    {
        if (!AutoGuestLogin || !fnNm || !outNm) return false;
        if (strcmp(outNm, "ScriptHelperClient") == 0)
        {
            if (strcmp(fnNm, "GuestLogin") == 0)
            {
                ban_fire("libUE4.so+ProcessEvent", "blocked GuestLogin (GoogleAuthActivity)");
                if (!g_enteredLobby.load(std::memory_order_relaxed))
                    g_manualTrigger.store(true, std::memory_order_release);
                return true;
            }
            if (pArgs && strcmp(fnNm, "Login") == 0)
            {
                auto *lp = reinterpret_cast<SDK::UScriptHelperClient_Login_Params *>(pArgs);
                if (lp->Channel != 5)
                {
                    lp->Channel = 5;
                    ban_fire("libUE4.so+ProcessEvent", "forced Guest channel (5) on Login");
                }
            }
            else if (pArgs && strcmp(fnNm, "LoginWithExtraInfo") == 0)
            {
                auto *lp = reinterpret_cast<SDK::UScriptHelperClient_LoginWithExtraInfo_Params *>(pArgs);
                if (lp->Channel != 5)
                {
                    lp->Channel = 5;
                    ban_fire("libUE4.so+ProcessEvent", "forced Guest channel (5) on LoginWithExtraInfo");
                }
            }
        }
        else if (strcmp(outNm, "IMSDKHelper") == 0 && pArgs)
        {
            if (strcmp(fnNm, "SetChannel") == 0)
            {
                auto *cp = reinterpret_cast<SDK::UIMSDKHelper_SetChannel_Params *>(pArgs);
                cp->InIMSDKChannelName = MakeStaticFString(u"Guest");
            }
            else if (strcmp(fnNm, "SetLoginType") == 0)
            {
                auto *tp = reinterpret_cast<SDK::UIMSDKHelper_SetLoginType_Params *>(pArgs);
                tp->InIMSDKChannelName = MakeStaticFString(u"Guest");
            }
            else if (strcmp(fnNm, "SaveLastIMSDKChannelID") == 0)
            {
                auto *sp = reinterpret_cast<SDK::UIMSDKHelper_SaveLastIMSDKChannelID_Params *>(pArgs);
                sp->channelId = 5;
            }
        }
        return false;
    }

    // Runs strictly on UE4 GameThread inside hkProcessEvent — pure C++ SDK offsets, NO Lua.
    inline void TickNativeOnGameThread(SDK::UObject *world, bool inMatch)
    {
        static thread_local bool t_inGuestTick = false;
        if (t_inGuestTick)
            return;

        if (inMatch)
        {
            g_enteredLobby.store(true, std::memory_order_release);
            g_guestLoggedIn.store(true, std::memory_order_release);
            g_manualTrigger.store(false, std::memory_order_release);
        }

        double now = GhopOverlay::GetMonotonicSeconds();
        bool urgent = g_pendingInMemoryLogout.load(std::memory_order_relaxed) ||
                      g_manualTrigger.load(std::memory_order_relaxed);
        bool inGame = inMatch || g_enteredLobby.load(std::memory_order_relaxed);
        double interval = urgent ? 0.4 : (inGame ? 5.0 : 2.0);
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

        SDK::UIMSDKHelper *imsdk = GetImsdkSafe();

        // Check actual map / lobby entry state rather than trusting cached OpenId alone
        std::string curMapLow = ToLowerStr(TrimStr(hud->CurrentMapName.ToString()));
        if (hud->bDuringLobbyEntry || curMapLow.find("lobby") != std::string::npos)
        {
            if (!g_enteredLobby.exchange(true, std::memory_order_acq_rel))
            {
                g_guestLoggedIn.store(true, std::memory_order_release);
                g_manualTrigger.store(false, std::memory_order_release);
                g_statusMsg = "Logged In (Lobby)";
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                    "GuestSys: Lobby active (map=%s entry=%d) -> Guest logged in",
                    curMapLow.c_str(), hud->bDuringLobbyEntry ? 1 : 0);
            }
        }
        else if (!inMatch && g_enteredLobby.load(std::memory_order_relaxed) &&
                 curMapLow.find("login") != std::string::npos)
        {
            g_enteredLobby.store(false, std::memory_order_release);
            g_guestLoggedIn.store(false, std::memory_order_release);
            g_loginAttempts.store(0, std::memory_order_relaxed);
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: Back on Login map (%s) - re-enabling auto Guest login",
                curMapLow.c_str());
        }

        // Execute queued in-memory logout / token wipe on GameThread
        if (g_pendingInMemoryLogout.exchange(false, std::memory_order_acq_rel))
        {
            PerformInMemoryLogoutLocked(hud, imsdk);
            g_enteredLobby.store(false, std::memory_order_release);
            g_guestLoggedIn.store(false, std::memory_order_release);
            g_openIdFlagWritten.store(false, std::memory_order_release);
            g_openIdCheckAttempts.store(0, std::memory_order_relaxed);
            g_loginAttempts.store(0, std::memory_order_relaxed);
            if (!g_pendingAutoLoginAfterReset.exchange(false, std::memory_order_acq_rel))
            {
                g_manualTrigger.store(false, std::memory_order_release);
                g_statusMsg = "In-memory session cleared + cache wiped (restart BGMI)";
                return;
            }
        }

        // Auto-recovery if IMSDK loses OpenId mid-session while not in match
        if (AutoGuestLogin && g_cache.fnImsdkGetOpenId && Tools::IsPtrValid(imsdk) &&
            g_guestLoggedIn.load(std::memory_order_relaxed) && !inMatch &&
            GetImsdkOpenIdSafe(imsdk).empty())
        {
            g_enteredLobby.store(false, std::memory_order_release);
            g_guestLoggedIn.store(false, std::memory_order_release);
            g_manualTrigger.store(true, std::memory_order_release);
            g_openIdFlagWritten.store(false, std::memory_order_release);
            g_loginAttempts.store(0, std::memory_order_relaxed);
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: Guest session dropped (Need login) - auto re-login queued");
        }

        // Sync real OpenId -> identity + NewUserFirstInLobby_<OpenId>.json WITHOUT
        // prematurely marking g_guestLoggedIn while still on the Login screen!
        if (!g_openIdFlagWritten.load(std::memory_order_relaxed) && Tools::IsPtrValid(imsdk))
        {
            std::string liveOpenId = GetImsdkOpenIdSafe(imsdk);
            if (!liveOpenId.empty())
            {
                g_cachedOpenId = liveOpenId;
                if (GuestSkipTraining)
                    WriteNewUserFlagFile(liveOpenId, false);
                g_openIdFlagWritten.store(true, std::memory_order_release);
                std::string liveNick = GetImsdkChannelNicknameSafe(imsdk);
                g_cachedUid = liveOpenId;
                if (!liveNick.empty())
                    g_cachedName = liveNick;
                WriteFileStr(std::string(kBgmiDataPath) + "CounterData.txt", g_cachedUid);
                WriteFileStr(std::string(kBgmiDataPath) + "NickName.txt", g_cachedName);
                WriteFileStr(std::string(kBgmiObbPath) + "CounterData.txt", g_cachedUid);
                WriteFileStr(std::string(kBgmiObbPath) + "NickName.txt", g_cachedName);
                g_pendingAutoLoginAfterReset.store(false, std::memory_order_release);
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                    "GuestSys: identity synced OpenId=%s Nick=%s (inLobby=%d)",
                    g_cachedUid.c_str(), g_cachedName.c_str(),
                    g_enteredLobby.load(std::memory_order_relaxed) ? 1 : 0);
            }
            else
            {
                g_openIdCheckAttempts.fetch_add(1, std::memory_order_relaxed);
            }
        }

        if (inMatch || !AutoGuestLogin || g_enteredLobby.load(std::memory_order_relaxed))
            return;

        bool manual = g_manualTrigger.load(std::memory_order_relaxed);
        double settledSec = now - g_hudFirstSeenSec;
        bool stillUpdating = hud->bIsWaitingUpdateStateData ||
                             hud->IsUsingDolphinUpdate ||
                             hud->IsUsingCDNUpdate;
        bool updDone = g_updateFinished.load(std::memory_order_relaxed);

        // Wait until Dolphin/version check finishes & Login UI mounts (bounded to 8s
        // so stale bIsWaitingUpdateStateData/IsUsingDolphinUpdate flags never freeze).
        if (!manual)
        {
            if (updDone)
            {
                if ((now - g_updateFinishedSec) < 1.5)
                {
                    g_statusMsg = "Update done - entering Login UI...";
                    return;
                }
            }
            else if (stillUpdating && settledSec < 8.0)
            {
                g_statusMsg = "Waiting for BGMI version check (" +
                              std::to_string(static_cast<int>(8.0 - settledSec) + 1) + "s)";
                return;
            }
            else if (settledSec < 6.5)
            {
                g_statusMsg = "Settling Login UI (" +
                              std::to_string(static_cast<int>(6.5 - settledSec) + 1) + "s)";
                return;
            }
        }

        // Fix #75 (live-log verified): IMSDK already holds openId -> NEVER call
        // Login(5) again. Re-calling on an existing session produces IMSDK
        // "logout success" + "Not authorized, login fail 101113" (Problem B).
        if (Tools::IsPtrValid(imsdk) && g_cache.fnImsdkGetOpenId &&
            !GetImsdkOpenIdSafe(imsdk).empty())
        {
            g_guestLoggedIn.store(true, std::memory_order_release);
            g_manualTrigger.store(false, std::memory_order_release);
            g_statusMsg = "Guest already signed in (OpenId synced - no re-login)";
            return;
        }

        // Only ONE Guest login attempt per boot/reset.
        if (!manual && g_loginAttempts.load(std::memory_order_relaxed) >= 1)
            return;

        static double s_lastLoginCallSec = -100.0;
        if (!manual && (now - s_lastLoginCallSec) < 5.0)
            return;
        s_lastLoginCallSec = now;

        int attempt = g_loginAttempts.fetch_add(1, std::memory_order_relaxed) + 1;
        bool triggered = false;

        // Keep native web/Google auto-login UI disabled (Fix #73); Direct Guest
        // Login (channel 5) drives the Login -> Lobby transition without popups.
        hud->bAutoLoginEnable = false;

        int imsdkChan = 5;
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
            if (g_cache.fnImsdkStrToChan)
            {
                SDK::UIMSDKHelper_ConvertStrToIMSDKChannel_Params cp{};
                cp.strChannel = MakeStaticFString(u"Guest");
                if (CallUFuncSafe(imsdk, g_cache.fnImsdkStrToChan, &cp) && cp.ReturnValue >= 0)
                    imsdkChan = cp.ReturnValue;
            }
        }

        // Always use direct TConnd Guest Login (channelId=5 via ConvertIMSDKChannel2TConndChannel)
        // Never call UScriptHelperClient::GuestLogin() because it opens MundoGoogleAuthActivity.
        if (g_cache.scriptHelperClass && g_cache.fnLogin)
        {
            int tconndChan = -1;
            if (imsdkChan >= 0 && Tools::IsPtrValid(imsdk) && g_cache.fnImsdkToTConnd)
            {
                SDK::UIMSDKHelper_ConvertIMSDKChannel2TConndChannel_Params tp{};
                tp.InIMSDKChannelId = imsdkChan;
                if (CallUFuncSafe(imsdk, g_cache.fnImsdkToTConnd, &tp))
                    tconndChan = tp.ReturnValue;
            }
            if (tconndChan <= 0)
                tconndChan = 5; // Verified BGMI 4.7 Guest channelId=5 from IMSDKCppListener logs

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

        g_manualTrigger.store(false, std::memory_order_release);
        if (triggered)
        {
            g_statusMsg = "Direct Guest Login -> Lobby (attempt " + std::to_string(attempt) + "/8)";
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: Direct Guest Login(channel=Guest) triggered (attempt %d)", attempt);
        }
        else
        {
            g_statusMsg = "Waiting for Login UI / functions (" + std::to_string(attempt) + "/8)";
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
            {
                WriteNewUserFlagFile(g_cachedUid, false);
                if (!g_cachedOpenId.empty())
                    WriteNewUserFlagFile(g_cachedOpenId, false);
                g_openIdFlagWritten.store(false, std::memory_order_release);
                g_openIdCheckAttempts.store(0, std::memory_order_relaxed);
            }
            g_loginAttempts.store(0, std::memory_order_relaxed);
            g_enteredLobby.store(false, std::memory_order_release);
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
        std::lock_guard<std::mutex> lock(g_guestMutex);
        // Fix #75: do NOT re-fire Login(5) over an existing IMSDK OpenId
        // (caused "logout success" / login fail 101113). Only queue a fresh
        // Guest login when IMSDK has no active session; otherwise tell the
        // user to use "New Guest ID (Reset Login)" which clears local result first.
        SDK::UIMSDKHelper *imsdk = GetImsdkSafe();
        if (Tools::IsPtrValid(imsdk) && g_cache.fnImsdkGetOpenId &&
            !GetImsdkOpenIdSafe(imsdk).empty())
        {
            g_guestLoggedIn.store(true, std::memory_order_release);
            g_statusMsg = "Guest already logged in (use New Guest ID to switch)";
            __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
                "GuestSys: ForceNativeGuestLoginNow skipped - IMSDK OpenId still active");
            return;
        }
        g_enteredLobby.store(false, std::memory_order_release);
        g_guestLoggedIn.store(false, std::memory_order_release);
        g_loginAttempts.store(0, std::memory_order_relaxed);
        g_manualTrigger.store(true, std::memory_order_release);
        g_statusMsg = "Queued Native GuestLogin on GameThread...";
    }

    inline void ResetLoginNewIdentity()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        RemoveAllNewUserFlagFiles();
        int prefsCleared = ClearBgmiGuestPrefs();
        int cacheCleared = ClearImsdkLocalCaches();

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
        g_cachedOpenId.clear();
        g_enteredLobby.store(false, std::memory_order_release);
        g_guestLoggedIn.store(false, std::memory_order_release);
        g_openIdFlagWritten.store(false, std::memory_order_release);
        g_openIdCheckAttempts.store(0, std::memory_order_relaxed);
        g_loginAttempts.store(0, std::memory_order_relaxed);
        g_pendingAutoLoginAfterReset.store(AutoGuestLogin, std::memory_order_release);
        g_pendingInMemoryLogout.store(true, std::memory_order_release);

        g_statusMsg = "New Guest ID: " + name + " (" + uid + "), prefs=" +
                      std::to_string(prefsCleared) + ", cache=" + std::to_string(cacheCleared);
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
        int cacheCleared = ClearImsdkLocalCaches();

        g_cachedUid.clear();
        g_cachedName.clear();
        g_cachedOpenId.clear();
        g_enteredLobby.store(false, std::memory_order_release);
        g_guestLoggedIn.store(false, std::memory_order_release);
        g_openIdFlagWritten.store(false, std::memory_order_release);
        g_openIdCheckAttempts.store(0, std::memory_order_relaxed);
        g_loginAttempts.store(0, std::memory_order_relaxed);
        g_pendingAutoLoginAfterReset.store(false, std::memory_order_release);
        g_pendingInMemoryLogout.store(true, std::memory_order_release);

        g_statusMsg = "Full Reset queued (flags=" + std::to_string(flagsRemoved) +
                      ", prefs=" + std::to_string(prefsCleared) +
                      ", cache=" + std::to_string(cacheCleared) + " + Logout)";
    }

    inline void ClearPrefsOnly()
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        int prefsCleared = ClearBgmiGuestPrefs();
        int cacheCleared = ClearImsdkLocalCaches();
        g_statusMsg = "BGMI Guest Prefs=" + std::to_string(prefsCleared) +
                      ", Cache=" + std::to_string(cacheCleared) + " cleared";
    }

    inline void GetStatusSnapshot(std::string &outUid, std::string &outName, std::string &outOpenId,
                                  std::string &outMsg, bool &outHudReady, bool &outLoggedIn)
    {
        std::lock_guard<std::mutex> lock(g_guestMutex);
        outUid = g_cachedUid;
        outName = g_cachedName;
        outOpenId = g_cachedOpenId;
        outMsg = g_statusMsg;
        outHudReady = g_hudReady.load(std::memory_order_relaxed);
        outLoggedIn = g_guestLoggedIn.load(std::memory_order_relaxed);
    }
}
