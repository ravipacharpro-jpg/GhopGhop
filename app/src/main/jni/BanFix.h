#pragma once

// ============================================================================
// BGMI 4.7.0 (64-bit arm64-v8a) — BanFix / Anti-Cheat Patches & Hooks
// Integrated from 5_6150002952913299757.h
// ============================================================================

#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <cstring>
#include <cstdint>
#include <ctime>
#include <atomic>
#include <string>
#include <vector>
#include <mutex>
#include <unordered_map>
#include <android/log.h>
#include <signal.h>
#include <ucontext.h>
#include <link.h>
#include <fcntl.h>
#include <sys/syscall.h>

#ifndef XLOX_GOAT
#define XLOX_GOAT(RET, NAME, ARGS) RET NAME ARGS
#endif
#ifndef __int64
#define __int64 int64_t
#endif
#ifndef _QWORD
#define _QWORD uint64_t
#endif
#ifndef _BYTE
#define _BYTE uint8_t
#endif
#ifndef __fastcall
#define __fastcall
#endif
#ifndef ulong
typedef unsigned long ulong;
#endif

#if __has_include("TlgConfig.h")
#include "TlgConfig.h"
#endif

#ifndef TLG_BOT_TOKEN_VALUE
#define TLG_BOT_TOKEN_VALUE "YOUR_BOT_TOKEN"
#endif
#ifndef TLG_CHAT_ID_VALUE
#define TLG_CHAT_ID_VALUE "YOUR_CHAT_ID"
#endif

namespace GhopDebug {
struct LogEntry {
    char text[180];
    uint8_t level; // 0=INFO, 1=OK, 2=WARN/FIRE, 3=ERR/CRASH
};

static std::mutex g_log_mu;
static std::vector<LogEntry> g_logs;
static std::atomic<int> g_ban_fire_cnt{0};
static std::atomic<int> g_ban_catch_cnt{0};
static std::atomic<bool> g_anogs_ok{false};
static std::atomic<bool> g_ue4_ok{false};
static std::atomic<bool> g_anort_ok{false};
static std::atomic<bool> g_hdmpve_ok{false};
static std::atomic<bool> g_crash_armed{false};
static std::atomic<bool> g_shoot_vtable_ok{false};
static std::atomic<bool> g_auto_file_log{false};
static std::atomic<uintptr_t> g_anogs_base{0};
static std::atomic<uintptr_t> g_ue4_base{0};
static std::atomic<uintptr_t> g_anort_base{0};
static std::atomic<uintptr_t> g_hdmpve_base{0};
static char g_log_path[256] = {0};

static inline void init_log_path() {
    if (g_log_path[0] != '\0')
        return;
    int fd = open("/proc/self/cmdline", O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        char pkg[128] = {0};
        ssize_t n = read(fd, pkg, sizeof(pkg) - 1);
        close(fd);
        if (n > 0 && pkg[0] != '\0') {
            pkg[sizeof(pkg) - 1] = '\0';
            // Fix #32: /proc/self/cmdline is "com.featurestic.mundoloader:mundo_p4"
            // in the game process; strip the ":process" suffix to get the real package.
            char *colon = strchr(pkg, ':');
            if (colon) *colon = '\0';
            snprintf(g_log_path, sizeof(g_log_path), "/data/user/0/%s/files/GhopDebug.log", pkg);
        }
    }
}

static inline void append_file_line(const char *line) {
    init_log_path();
    if (g_log_path[0] == '\0' || !line)
        return;
    int fd = open(g_log_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd >= 0) {
        off_t sz = lseek(fd, 0, SEEK_END);
        if (sz > 65536) {
            close(fd);
            char old_path[264];
            snprintf(old_path, sizeof(old_path), "%s.old", g_log_path);
            rename(g_log_path, old_path);
            fd = open(g_log_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
            if (fd < 0) return;
        }
        size_t len = strlen(line);
        if (len > 0)
            write(fd, line, len);
        write(fd, "\n", 1);
        close(fd);
    }
}

static inline void load_tail_from_file() {
    init_log_path();
    if (g_log_path[0] == '\0')
        return;
    FILE *f = fopen(g_log_path, "r");
    if (!f)
        return;
    std::vector<LogEntry> prev;
    char buf[220];
    while (fgets(buf, sizeof(buf), f)) {
        size_t len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
            buf[--len] = '\0';
        if (len == 0) continue;
        LogEntry e{};
        e.level = 0;
        if (strstr(buf, "[CRASH]") || strstr(buf, "CRASH ") || strstr(buf, "SIGSEGV") || strstr(buf, "SIGABRT"))
            e.level = 3;
        else if (strstr(buf, "[BAN-") || strstr(buf, "FAIL") || strstr(buf, "WARN"))
            e.level = 2;
        snprintf(e.text, sizeof(e.text), "%s", buf);
        if (prev.size() >= 20)
            prev.erase(prev.begin());
        prev.push_back(e);
    }
    fclose(f);
    if (!prev.empty()) {
        std::lock_guard<std::mutex> lk(g_log_mu);
        LogEntry hdr{};
        hdr.level = 0;
        snprintf(hdr.text, sizeof(hdr.text), "--- Previous Session Saved Logs ---");
        g_logs.push_back(hdr);
        for (const auto &e : prev) {
            if (g_logs.size() >= 60)
                g_logs.erase(g_logs.begin());
            g_logs.push_back(e);
        }
    }
}

static inline void log(uint8_t level, const char *fmt, ...) {
    char msg[148];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);

    std::time_t now = std::time(nullptr);
    struct tm tm_now{};
    localtime_r(&now, &tm_now);

    LogEntry e{};
    e.level = level;
    snprintf(e.text, sizeof(e.text), "[%02d:%02d:%02d] %s",
             tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec, msg);

    {
        std::lock_guard<std::mutex> lk(g_log_mu);
        if (g_logs.size() >= 60)
            g_logs.erase(g_logs.begin());
        g_logs.push_back(e);
    }

    if (g_auto_file_log.load(std::memory_order_relaxed) || level >= 2) {
        append_file_line(e.text);
    }
}

static inline std::vector<LogEntry> snapshot_logs() {
    std::lock_guard<std::mutex> lk(g_log_mu);
    return g_logs;
}

static inline void clear_logs() {
    std::lock_guard<std::mutex> lk(g_log_mu);
    g_logs.clear();
}
} // namespace GhopDebug

namespace TlgLogger {
static JavaVM *g_vm = nullptr;
static std::string g_token = TLG_BOT_TOKEN_VALUE;
static std::string g_chat  = TLG_CHAT_ID_VALUE;
static std::mutex g_mu;
static std::vector<std::string> g_q;
static bool g_run = false;

static std::string enc(const std::string &s) {
    std::string o;
    static const char *h = "0123456789ABCDEF";
    for (unsigned char c : s) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            o.push_back((char)c);
        } else if (c == ' ') {
            o.push_back('+');
        } else {
            o.push_back('%');
            o.push_back(h[c >> 4]);
            o.push_back(h[c & 15]);
        }
    }
    return o;
}

static bool send(const std::string &text) {
    if (!g_vm || g_token.find("YOUR_") != std::string::npos || g_chat.find("YOUR_") != std::string::npos || text.empty())
        return false;
    JNIEnv *env = nullptr;
    bool att = false;
    if (g_vm->GetEnv((void **)&env, JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK)
            return false;
        att = true;
    }
    bool ok = false;
    if (env->PushLocalFrame(32) != 0) {
        if (att)
            g_vm->DetachCurrentThread();
        return false;
    }
    auto url = "https://api.telegram.org/bot" + g_token + "/sendMessage";
    auto body = "chat_id=" + enc(g_chat) + "&disable_notification=1&text=" + enc(text.substr(0, 3900));
    jclass cU = env->FindClass("java/net/URL"),
           cH = env->FindClass("java/net/HttpURLConnection"),
           cO = env->FindClass("java/io/OutputStream");
    if (cU && cH && cO) {
        jmethodID mU = env->GetMethodID(cU, "<init>", "(Ljava/lang/String;)V"),
                  mOpen = env->GetMethodID(cU, "openConnection", "()Ljava/net/URLConnection;"),
                  mM = env->GetMethodID(cH, "setRequestMethod", "(Ljava/lang/String;)V"),
                  mD = env->GetMethodID(cH, "setDoOutput", "(Z)V"),
                  mCT = env->GetMethodID(cH, "setConnectTimeout", "(I)V"),
                  mRT = env->GetMethodID(cH, "setReadTimeout", "(I)V"),
                  mDisc = env->GetMethodID(cH, "disconnect", "()V"),
                  mO = env->GetMethodID(cH, "getOutputStream", "()Ljava/io/OutputStream;"),
                  mW = env->GetMethodID(cO, "write", "([B)V"),
                  mR = env->GetMethodID(cH, "getResponseCode", "()I");
        if (mU && mOpen && mM && mD && mO && mW && mR) {
            jstring jUrl = env->NewStringUTF(url.c_str());
            jobject u = jUrl ? env->NewObject(cU, mU, jUrl) : nullptr;
            jobject c = u ? env->CallObjectMethod(u, mOpen) : nullptr;
            if (c) {
                if (mCT) env->CallVoidMethod(c, mCT, (jint)5000);
                if (mRT) env->CallVoidMethod(c, mRT, (jint)5000);
                env->CallVoidMethod(c, mM, env->NewStringUTF("POST"));
                env->CallVoidMethod(c, mD, JNI_TRUE);
                jobject os = env->CallObjectMethod(c, mO);
                if (os) {
                    jbyteArray a = env->NewByteArray((jsize)body.size());
                    if (a) {
                        env->SetByteArrayRegion(a, 0, (jsize)body.size(), (const jbyte *)body.data());
                        env->CallVoidMethod(os, mW, a);
                    }
                    ok = (env->CallIntMethod(c, mR) == 200);
                }
                if (mDisc) env->CallVoidMethod(c, mDisc);
            }
        }
        if (env->ExceptionCheck())
            env->ExceptionClear();
    }
    env->PopLocalFrame(nullptr);
    if (att)
        g_vm->DetachCurrentThread();
    return ok;
}

static void *worker(void *) {
    while (g_run) {
        std::vector<std::string> batch;
        {
            std::lock_guard<std::mutex> lk(g_mu);
            batch.swap(g_q);
        }
        if (!batch.empty()) {
            std::string msg = "[GhopGhop log]\n";
            for (auto &s : batch) {
                msg += s.substr(0, 400) + "\n";
                if (msg.size() > 3400)
                    break;
            }
            send(msg);
            usleep(1100000);
        } else {
            usleep(500000);
        }
    }
    return nullptr;
}

static void start(JavaVM *vm = nullptr) {
    if (vm)
        g_vm = vm;
    if (g_run)
        return;
    g_run = true;
    pthread_t t;
    pthread_create(&t, nullptr, worker, nullptr);
    pthread_detach(t);
}

static void setVM(JavaVM *vm) {
    if (vm)
        g_vm = vm;
}

static void push(const std::string &s) {
    if (g_token.find("YOUR_") != std::string::npos || g_chat.find("YOUR_") != std::string::npos)
        return;
    std::lock_guard<std::mutex> lk(g_mu);
    g_q.push_back(s);
    if (g_q.size() > 500)
        g_q.erase(g_q.begin());
}
} // namespace TlgLogger

// ===== BAN-LOG OFFSET CATCH =====
static inline bool ban_event(const std::string &s) {
    static const char *kw[] = {
        "terminat", "ban", "violation", "data error", "client error", "30min", "600s",
        "corereport", "reportcomplaint", "anosdk", "tcj_flow_ctl", "tss_tcj", "comm.dat",
        "kill", "mktime", "signature", "detected", "cheat", "report"
    };
    std::string l = s;
    for (char &c : l) {
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
    }
    for (const char *k : kw) {
        if (l.find(k) != std::string::npos)
            return true;
    }
    return false;
}

static inline void ban_catch(const char *origin, const std::string &line) {
    if (!ban_event(line))
        return;
    GhopDebug::g_ban_catch_cnt.fetch_add(1, std::memory_order_relaxed);
    std::string msg = std::string("[BAN-CATCH ") + origin + "] " + line.substr(0, 600);
    __android_log_print(ANDROID_LOG_WARN, "GhopGhop", "%s", msg.c_str());
    GhopDebug::log(2, "%s", msg.c_str());
    TlgLogger::push(msg);
}

// ===== REAL OFFSET-FIRE TELEMETRY (throttled: max 1 msg / origin / 20s) =====
static std::mutex g_fire_mu;
static std::unordered_map<std::string, std::time_t> g_fire_last;
static inline void ban_fire(const char *origin, const char *reason) {
    GhopDebug::g_ban_fire_cnt.fetch_add(1, std::memory_order_relaxed);
    std::time_t now = std::time(nullptr);
    {
        std::lock_guard<std::mutex> lk(g_fire_mu);
        std::time_t &last = g_fire_last[origin];
        if (last && now - last < 20)
            return;
        last = now;
    }
    std::string msg = std::string("[BAN-FIRE ") + origin + "] " + reason;
    __android_log_print(ANDROID_LOG_WARN, "GhopGhop", "%s", msg.c_str());
    GhopDebug::log(2, "%s", msg.c_str());
    TlgLogger::push(msg);
}

static const char *bad_keys[] = {
    "mrsen", "mrmoni", "ne_loc_m", "REPORT", "Report", "report",
    "tss", "Tss", "TSS", "mem", "property_get", "env_chk", "screenshot", "scan1",
    "anti_root", "opcode_scan", "various_opcode", "zygisk_module", "module_crash",
    "zygisk_stack", "opcode_crash", "XTask_builtin.zip_vm_main.img"
};

static inline bool bad_cfg(const char *a2) {
    if (!a2)
        return false;
    std::string s(a2);
    for (const char *k : bad_keys) {
        if (s.find(k) != std::string::npos)
            return true;
    }
    return false;
}

// ===================== HOOK IMPLEMENTATIONS =====================

// 30-MIN FIX (libUE4.so+0x7E67494): call original for valid side-effects, return sentinel 999
// Fix #30 (ROOT CAUSE of all SIGBUS): pure no-orig 999 sentinel.
// Older handler did *(_QWORD *)(a2+99) (unaligned +0x63) and a virtual call through
// *(_QWORD *)a1 + 66 (unaligned +0x42 vtable slot) -> ldur x8,[x8,#0x42] -> blr x8
// to garbage 0x70000000xxxxxxx -> SIGBUS BUS_ADRALN. Never dereference misaligned pointers here.
__int64 hsub_7E67494(__int64 a1, __int64 a2, __int64 *a3) {
    (void)a1; (void)a2; (void)a3;
    ban_fire("libUE4.so+0x7E67494", "sentinel 999 (pure no-orig)");
    return 999LL;
}

// mincore / memory-integrity neutralizer (libanogs.so+0x463C80)
__int64 (*osub_463C80)(__int64 a1, int a2, __int64 a3);
XLOX_GOAT(__int64, hsub_463C80, (__int64 a1, int a2, __int64 a3)) {
    if (!a1)
        return -1;
    *(_QWORD *)(a1 + 8) = a3;
    if (a2 < 0 || a2 >= 4)
        return -1;
    __int64 slot = a1 + 40LL * a2;
    if (*(_QWORD *)(slot + 0x10) == 0)
        return 0;
    if ((*(_BYTE *)(slot + 0x30) & 1) != 0) {
        ban_fire("libanogs.so+0x463C80", "mincore check skipped");
        return -3;
    }
    return 0;
}

extern "C" int __android_log_vprint(int prio, const char *tag, const char *fmt, va_list ap);

int (*osub_android_log_print)(int prio, const char *tag, const char *fmt, ...);
int hsub_android_log_print(int prio, const char *tag, const char *fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    char buf[2048];
    vsnprintf(buf, sizeof(buf), fmt, ap2);
    va_end(ap2);
    ban_catch("libanogs.so+0x51DF40", (tag ? std::string(tag) + ": " : "") + buf);
    int r = __android_log_vprint(prio, tag, fmt, ap);
    va_end(ap);
    return r;
}

__int64 (*osub_22EF80)(__int64 a1, uint8_t *a2, uint32_t cmd);
XLOX_GOAT(__int64, hsub_22EF80, (__int64 a1, uint8_t *a2, uint32_t cmd)) {
    if (cmd == 0x5A || cmd == 0x3E)
        return osub_22EF80(a1, a2, cmd);
    ban_fire("libanogs.so+0x22EF80", "cmd dropped");
    return 0;
}

uint32_t (*orig_3379F0)(const void *, uint32_t);
uint32_t hook_3379F0(const void *a1, uint32_t a2) {
    if (!a1 || a2 == 0 || !orig_3379F0)
        return 0;
    uint32_t r = orig_3379F0(a1, a2);
    if (r == 0xFFFFFFFFu) {
        ban_fire("libanogs.so+0x3379F0", "hash 0xFFFFFFFF -> 0");
        return 0;
    }
    return r;
}

__int64 (*osub_37211C)(__int64 a1);
XLOX_GOAT(__int64, sub_37211C, (__int64 a1)) {
    if (!a1)
        return 0;
    pthread_mutex_lock((pthread_mutex_t *)(a1 + 0x164));
    if (*(uint8_t *)(a1 + 0x38)) {
        void *ptr = *(void **)(a1 + 0x58);
        *(uint8_t *)(a1 + 0x38) = 0;
        if (ptr && *(int *)(a1 + 0x4C) >= 1)
            memset(ptr, 0, *(int *)(a1 + 0x4C));
        *(int64_t *)(a1 + 0x4C) = 0;
        ban_fire("libanogs.so+0x37211C", "report buffer cleared");
    }
    pthread_mutex_unlock((pthread_mutex_t *)(a1 + 0x164));
    return 1;
}

__int64 (*osub_36ACC8)(__int64 a1);
XLOX_GOAT(__int64, hook_36ACC8, (__int64 a1)) {
    if (!a1)
        return 0;
    float *f = (float *)(a1 + 636);
    if (*f != 0.0f) {
        *f = 0.0f;
        ban_fire("libanogs.so+0x36ACC8", "flag zeroed");
    }
    return osub_36ACC8(a1);
}

void (*orig_4D3594)(int64_t, uint64_t);
void hook_4D3594(int64_t a1, uint64_t a2) {
    if (a2 == 3 || a2 == 5) {
        ban_fire("libanogs.so+0x4D3594", "COREREPORT case dropped");
        return;
    }
    orig_4D3594(a1, a2);
}

ulong (*osub_239B40)(uint64_t, const char *, bool, int);
__int64 hsub_239B40(__int64 a1, const char *a2, uint32_t a3, uint32_t a4) {
    if (bad_cfg(a2)) {
        ban_fire("libanogs.so+0x239B40", "bad_cfg filtered");
        return 0;
    }
    return osub_239B40(a1, a2, a3, a4);
}

// ===== EVIDENCE SHIELD V3 (mode&1 = write) =====
static inline bool is_evidence_file(const char *fn) {
    if (!fn)
        return false;
    static const char *keys[] = {
        "tss_tcj.dat", "tcjcfg.dat", "tssmua_th.zip", "tssmua_tc.zip",
        "tss_heart_beat", "comm.dat", "ob_x_ver.zip", "vm_debug.img",
        "a32_", "sug2dat"
    };
    for (const char *k : keys) {
        if (strstr(fn, k))
            return true;
    }
    return false;
}

int32_t (*osub_33a390)(void *buf, uint32_t size, const char *filename, uint32_t mode);
int32_t hsub_33a390(void *buf, uint32_t size, const char *filename, uint32_t mode) {
    if (is_evidence_file(filename)) {
        ban_fire("libanogs.so+0x23A390", "evidence file filtered");
        if (mode & 1)
            return 0;
        return -1;
    }
    return osub_33a390(buf, size, filename, mode);
}

// ===== SHARED PLT HOOKS (mincore x3 callers, ptrace ~20 callers) =====
int (*osub_mincore)(void *addr, size_t len, unsigned char *vec);
int hsub_mincore(void *addr, size_t len, unsigned char *vec) {
    if (vec)
        memset(vec, 0, (len + 4095) / 4096);
    ban_fire("libanogs.so+0x51DF20", "mincore PLT neutralized");
    return 0;
}

long (*osub_ptrace)(int request, int pid, void *addr, void *data);
long hsub_ptrace(int request, int pid, void *addr, void *data) {
    ban_fire("libanogs.so+0x51DA00", "ptrace PLT neutralized");
    return 0;
}

// Fix #83: A/B isolation switches for pre-lobby "Unable to send data (101307)".
// Set BANFIX_ENABLE_ALL 0 for a 100% vanilla native build (ZERO patches/hooks):
//   - if 101307 still appears -> our binary patches are NOT the cause (device/server)
//   - if it connects -> flip individual group switches 1 at a time to bisect.
#define BANFIX_ENABLE_ALL          1 // Fix #86: restore all verified shields after vanilla A/B (patches ruled out)
#define BANFIX_ENABLE_UE4          1
#define BANFIX_ENABLE_ANOGS_KILL   1
#define BANFIX_ENABLE_ANOGS_SHIELDS 1
#define BANFIX_ENABLE_ANORT        1
#define BANFIX_ENABLE_HDMPVE       1

// ===================== INSTALLER =====================
static void apply_ue4_fix() {
#if BANFIX_ENABLE_ALL && BANFIX_ENABLE_UE4
    PATCH_LIB("libUE4.so", "0x6344090", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7C622DC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD154C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD1FAC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD20E0", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD2164", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7DB3794", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x8BAECB8", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x916A670", "00 00 80 D2 C0 03 5F D6");
    // Removed 0xBE01680: returning 0 caused SIGSEGV at libUE4.so+0xBE01F44 (fault addr 0x28)
    // Do NOT patch 0x613896C / 0x70152CC / 0x6343C48 / 0x769CA24 / 0x7C62300 (mid-function / 22x tbz fail-path)

    HOOK_LIB_NO_ORIG("libUE4.so", "0x7E67494", hsub_7E67494);
#endif
}

// Fix #76 (live-log verified, pid 14000): server-side "Stop Session, reason:7"
// arrives ~17s after successful Guest login during pre-lobby device/telemetry
// validation. Blanket report/evidence suppression can make the server see
// missing or inconsistent client data -> unauthorized session termination.
// GUEST_CLEAN_CLIENT_DATA=1 keeps ONLY essential kill/crash guards and leaves
// ALL client-data/report/heartbeat paths 100% unmodified (KEEPALIVE).
// Set to 0 to restore the previous selective-shield set (reversible).
#define GUEST_CLEAN_CLIENT_DATA 1 // Fix #89: login now works; test 10-min no-receive-client-data with 100% unmodified client data (KEEPALIVE)

static void apply_anogs_fix() {
#if BANFIX_ENABLE_ALL && (BANFIX_ENABLE_ANOGS_KILL || BANFIX_ENABLE_ANOGS_SHIELDS)
    #if BANFIX_ENABLE_ALL && BANFIX_ENABLE_ANOGS_KILL
    // === Essential crash/kill guards ===

    PATCH_LIB("libanogs.so", "0x1CBFFC", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x270818", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x270840", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x27084C", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x4C3BDC", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4C40BC", "04 00 00 14");
    PATCH_LIB("libanogs.so", "0x4C40C8", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x51D5F0", "C0 03 5F D6");

#endif

#if BANFIX_ENABLE_ALL && BANFIX_ENABLE_ANOGS_SHIELDS && !GUEST_CLEAN_CLIENT_DATA
    // === Selective report/evidence shields (disabled in Clean Client-Data Mode) ===
    PATCH_LIB("libanogs.so", "0x1D2E20", "C0 03 5F D6");
// CLIENT-DATA KEEPALIVE restored: PATCH_LIB("libanogs.so", "0x1D9104", "00 00 80 D2 C0 03 5F D6");
// CLIENT-DATA KEEPALIVE restored: PATCH_LIB("libanogs.so", "0x1DB4B4", "00 00 80 D2 C0 03 5F D6");
// CLIENT-DATA KEEPALIVE #36 restored: PATCH_LIB("libanogs.so", "0x1DB520", "00 00 80 D2 C0 03 5F D6");
// CLIENT-DATA KEEPALIVE #36 restored: PATCH_LIB("libanogs.so", "0x1DBBAC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x21813C", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x22F374", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x379EE0", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x381CE8", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x382134", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x489764", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4AEF80", "C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libanogs.so", "0x4D376C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D7F80", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D7FB0", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D8298", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D83C4", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4DCED4", "C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libanogs.so", "0x4E7BAC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4E8E04", "00 00 80 D2 C0 03 5F D6");
// CLIENT-DATA KEEPALIVE restored: PATCH_LIB("libanogs.so", "0x4D0930", "00 00 80 D2 C0 03 5F D6");
// CLIENT-DATA KEEPALIVE restored: PATCH_LIB("libanogs.so", "0x4B1748", "C0 03 5F D6");

    // Fix #80 (Ghidra end-to-end verified): FUN_00563c80 (0x463C80) is the
    // mincore() memory-residency verifier. Caller FUN_00563b84 registers 4
    // regions and marks each VERIFIED (=1 at +0xc) ONLY when FUN_00563c80
    // returns 0x1010101 (all 4 pages resident). Our hsub_463C80 hook returned
    // 0/-3, leaving all 4 regions UNVERIFIED -> client integrity state fail ->
    // server "Stop Session, reason:7". Let original mincore run (pages are
    // resident via #26/#29 mprotect/RX restore, not unmapped).
    // HOOK_LIB("libanogs.so", "0x463C80", hsub_463C80, osub_463C80);
    HOOK_LIB("libanogs.so", "0x51DF40", hsub_android_log_print, osub_android_log_print);
// DATA-SAFE #31 DISABLED:     HOOK_LIB("libanogs.so", "0x22EF80", hsub_22EF80, osub_22EF80);
    HOOK_LIB("libanogs.so", "0x3379F0", hook_3379F0, orig_3379F0);
    // Fix #67 (live-log verified): NO_ORIG report-buffer clear starved the
    // client-data stream -> [BAN-CATCH UBioVehicleMovementComponent+0x13B6/7]
    // "termination flag SET: force-end/force-leave no-receive-client-data".
    // Keep original report-buffer flush intact (zero starvation).
    // HOOK_LIB_NO_ORIG("libanogs.so", "0x37211C", sub_37211C);
    HOOK_LIB("libanogs.so", "0x36ACC8", hook_36ACC8, osub_36ACC8);
    HOOK_LIB("libanogs.so", "0x4D3594", hook_4D3594, orig_4D3594);
    HOOK_LIB("libanogs.so", "0x239B40", hsub_239B40, osub_239B40);
    HOOK_LIB("libanogs.so", "0x23A390", hsub_33a390, osub_33a390);
    // Fix #81 (Ghidra end-to-end verified): mincore@0x51DF20 PLT is called by
    // FUN_00563c80 (0x463C80), the 4-region memory-residency verifier. Our
    // hsub_mincore zeroed the vector + returned 0 -> FUN_00563c80 never returned
    // 0x1010101 -> FUN_00563b84 never marked regions VERIFIED -> server reason:7.
    // Let real mincore() run (pages resident via #26/#29 RX restore).
    // HOOK_LIB("libanogs.so", "0x51DF20", hsub_mincore, osub_mincore);
    HOOK_LIB("libanogs.so", "0x51DA00", hsub_ptrace, osub_ptrace);
#endif
    __android_log_print(ANDROID_LOG_INFO, "GhopGhop",
        "BanFix: libanogs.so %s (clean client-data=%d)",
        GUEST_CLEAN_CLIENT_DATA ? "kill/crash guards only" : "selective shields",
        GUEST_CLEAN_CLIENT_DATA);
#endif
}

static void apply_anort_fix() {
#if BANFIX_ENABLE_ALL && BANFIX_ENABLE_ANORT
    PATCH_LIB("libanort.so", "0x14275C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanort.so", "0x142AA8", "00 00 80 D2 C0 03 5F D6");
#endif
}

static void apply_hdmpve_fix() {
#if BANFIX_ENABLE_ALL && BANFIX_ENABLE_HDMPVE
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x9BECC",  "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x177A08", "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x28F038", "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x29BF70", "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x3EEE64", "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x414248", "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x45F19C", "00 00 80 D2 C0 03 5F D6");
// DATA-SAFE #31 DISABLED:     PATCH_LIB("libhdmpve.so", "0x45F668", "00 00 80 D2 C0 03 5F D6");
#endif
}
// ===================== CRASH CATCHER (CATCHES SIGSEGV/SIGBUS BEFORE CRASHKIT) =====================
namespace GhopCrash {
struct DlSearchCtx {
    uintptr_t addr;
    uintptr_t base;
    char name[128];
    bool found;
};

static int dl_cb(struct dl_phdr_info *info, size_t, void *data) {
    auto *ctx = (DlSearchCtx *)data;
    if (!info || !info->dlpi_phdr)
        return 0;
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        if (info->dlpi_phdr[i].p_type != PT_LOAD)
            continue;
        uintptr_t start = (uintptr_t)info->dlpi_addr + info->dlpi_phdr[i].p_vaddr;
        uintptr_t end = start + info->dlpi_phdr[i].p_memsz;
        if (ctx->addr >= start && ctx->addr < end) {
            ctx->base = (uintptr_t)info->dlpi_addr;
            const char *n = (info->dlpi_name && info->dlpi_name[0]) ? info->dlpi_name : "<main>";
            const char *sl = strrchr(n, '/');
            n = sl ? (sl + 1) : n;
            snprintf(ctx->name, sizeof(ctx->name), "%s", n);
            ctx->found = true;
            return 1;
        }
    }
    return 0;
}

static uintptr_t parse_hex_u(const char *s, const char **endp) {
    uintptr_t v = 0;
    while (*s) {
        char c = *s;
        uintptr_t d = 16;
        if (c >= '0' && c <= '9') d = (uintptr_t)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (uintptr_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (uintptr_t)(c - 'A' + 10);
        else break;
        v = (v << 4) | d;
        ++s;
    }
    if (endp) *endp = s;
    return v;
}

static bool lookup_maps(uintptr_t addr, char *out, size_t out_sz) {
    int fd = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    char buf[4096];
    char line[512];
    size_t lpos = 0;
    uintptr_t mod_base = 0;
    char mod_name[128] = {0};
    bool matched = false;
    ssize_t n;
    while (!matched && (n = read(fd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; ++i) {
            char ch = buf[i];
            if (ch == '\n' || lpos >= sizeof(line) - 1) {
                line[lpos] = '\0';
                lpos = 0;
                const char *p = line;
                uintptr_t s = parse_hex_u(p, &p);
                if (*p == '-') {
                    ++p;
                    uintptr_t e = parse_hex_u(p, &p);
                    while (*p == ' ') ++p;
                    const char *perms = p;
                    while (*p && *p != ' ') ++p;
                    while (*p == ' ') ++p;
                    uintptr_t off = parse_hex_u(p, &p);
                    // Skip dev & inode
                    while (*p == ' ') ++p;
                    while (*p && *p != ' ') ++p;
                    while (*p == ' ') ++p;
                    while (*p && *p != ' ') ++p;
                    while (*p == ' ') ++p;
                    const char *path = (*p) ? p : "<anon>";
                    const char *sl = strrchr(path, '/');
                    const char *base_name = sl ? (sl + 1) : path;
                    if (off == 0 || strcmp(base_name, mod_name) != 0) {
                        mod_base = s - off;
                        snprintf(mod_name, sizeof(mod_name), "%s", base_name);
                    }
                    if (addr >= s && addr < e) {
                        snprintf(out, out_sz, "%s+0x%lx", base_name, (unsigned long)(addr - mod_base));
                        matched = true;
                        break;
                    }
                }
            } else {
                line[lpos++] = ch;
            }
        }
    }
    close(fd);
    return matched;
}

static void fmt_addr(uintptr_t addr, char *out, size_t out_sz) {
    if (!addr) {
        snprintf(out, out_sz, "0x0");
        return;
    }
    DlSearchCtx ctx{};
    ctx.addr = addr;
    dl_iterate_phdr(dl_cb, &ctx);
    if (ctx.found) {
        snprintf(out, out_sz, "%s+0x%lx (0x%lx)", ctx.name, (unsigned long)(addr - ctx.base), (unsigned long)addr);
        return;
    }
    char m[160];
    if (lookup_maps(addr, m, sizeof(m))) {
        snprintf(out, out_sz, "%s (0x%lx)", m, (unsigned long)addr);
        return;
    }
    snprintf(out, out_sz, "0x%lx", (unsigned long)addr);
}

static struct sigaction g_prev_segv{};
static struct sigaction g_prev_bus{};
static struct sigaction g_prev_abrt{};
static struct sigaction g_prev_ill{};
static bool g_has_segv = false, g_has_bus = false, g_has_abrt = false, g_has_ill = false;
static volatile sig_atomic_t g_in_crash = 0;

static void handler(int sig, siginfo_t *info, void *uctx) {
    if (!g_in_crash) {
        g_in_crash = 1;
        uintptr_t pc = 0, lr = 0, sp = 0, fp = 0, fault = 0, x8 = 0;
        if (info) fault = (uintptr_t)info->si_addr;
#if defined(__aarch64__)
        if (uctx) {
            ucontext_t *uc = (ucontext_t *)uctx;
            pc = (uintptr_t)uc->uc_mcontext.pc;
            lr = (uintptr_t)uc->uc_mcontext.regs[30];
            fp = (uintptr_t)uc->uc_mcontext.regs[29];
            sp = (uintptr_t)uc->uc_mcontext.sp;
            x8 = (uintptr_t)uc->uc_mcontext.regs[8]; // vtable/indirect-call target at libUE4+0x8EDF258
        }
#endif
        char pc_s[200], lr_s[200], fa_s[200];
        fmt_addr(pc, pc_s, sizeof(pc_s));
        fmt_addr(lr, lr_s, sizeof(lr_s));
        fmt_addr(fault, fa_s, sizeof(fa_s));

        __android_log_print(ANDROID_LOG_ERROR, "GhopGhopCrash",
            "CRASH sig=%d code=%d errno=%d tid=%ld fault=%s",
            sig, info ? info->si_code : 0, info ? info->si_errno : 0, (long)syscall(SYS_gettid), fa_s);
        __android_log_print(ANDROID_LOG_ERROR, "GhopGhopCrash",
            "CRASH PC=%s | LR=%s | X8=0x%lx", pc_s, lr_s, (unsigned long)x8);

        // Async-signal-safe persistent write to GhopDebug.log
        int cfd = -1;
        if (GhopDebug::g_log_path[0] != '\0') {
            cfd = open(GhopDebug::g_log_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
            if (cfd >= 0) {
                char cbuf[512];
                int n = snprintf(cbuf, sizeof(cbuf),
                                 "[CRASH] sig=%d code=%d tid=%ld fault=%s\n[CRASH] PC=%s | LR=%s\n",
                                 sig, info ? info->si_code : 0, (long)syscall(SYS_gettid), fa_s, pc_s, lr_s);
                if (n > 0) write(cfd, cbuf, (size_t)n);
            }
        }

        // Safe frame-pointer backtrace within current thread stack window
        uintptr_t cur_fp = fp;
        for (int f = 0; f < 12; ++f) {
            if (!cur_fp || (cur_fp & 0xF) != 0 || cur_fp < sp || cur_fp > sp + 0x40000)
                break;
            uintptr_t next_fp = *(uintptr_t *)cur_fp;
            uintptr_t ret_pc = *(uintptr_t *)(cur_fp + sizeof(uintptr_t));
            char fr_s[200];
            fmt_addr(ret_pc ? (ret_pc - 4) : 0, fr_s, sizeof(fr_s));
            __android_log_print(ANDROID_LOG_ERROR, "GhopGhopCrash", "  #%02d %s", f, fr_s);
            if (cfd >= 0) {
                char fbuf[240];
                int fn = snprintf(fbuf, sizeof(fbuf), "[CRASH]   #%02d %s\n", f, fr_s);
                if (fn > 0) write(cfd, fbuf, (size_t)fn);
            }
            if (next_fp <= cur_fp || next_fp > sp + 0x40000)
                break;
            cur_fp = next_fp;
        }
        if (cfd >= 0)
            close(cfd);
    }

    struct sigaction *prev = nullptr;
    if (sig == SIGSEGV && g_has_segv) prev = &g_prev_segv;
    else if (sig == SIGBUS && g_has_bus) prev = &g_prev_bus;
    else if (sig == SIGABRT && g_has_abrt) prev = &g_prev_abrt;
    else if (sig == SIGILL && g_has_ill) prev = &g_prev_ill;

    if (prev && (prev->sa_flags & SA_SIGINFO) && prev->sa_sigaction && prev->sa_sigaction != handler) {
        prev->sa_sigaction(sig, info, uctx);
        return;
    }
    if (prev && !(prev->sa_flags & SA_SIGINFO) && prev->sa_handler &&
        prev->sa_handler != SIG_DFL && prev->sa_handler != SIG_IGN) {
        prev->sa_handler(sig);
        return;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

static void hook_sig(int sig, struct sigaction *prev_slot, bool *has_prev) {
    struct sigaction cur{};
    if (sigaction(sig, nullptr, &cur) == 0) {
        if ((cur.sa_flags & SA_SIGINFO) && cur.sa_sigaction == handler)
            return;
    }
    struct sigaction sa{};
    sigemptyset(&sa.sa_mask);
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    struct sigaction old_sa{};
    if (sigaction(sig, &sa, &old_sa) == 0 && old_sa.sa_sigaction != handler) {
        *prev_slot = old_sa;
        *has_prev = true;
    }
}

static stack_t g_alt_stack{};
static char g_alt_buf[64 * 1024];

static void install() {
    GhopDebug::init_log_path();
    // Fix #26: SA_ONSTACK requires a real alternate stack; register it once.
    if (!g_alt_stack.ss_sp) {
        memset(&g_alt_stack, 0, sizeof(g_alt_stack));
        g_alt_stack.ss_sp = g_alt_buf;
        g_alt_stack.ss_size = sizeof(g_alt_buf);
        g_alt_stack.ss_flags = 0;
        sigaltstack(&g_alt_stack, nullptr);
    }
    hook_sig(SIGSEGV, &g_prev_segv, &g_has_segv);
    hook_sig(SIGBUS, &g_prev_bus, &g_has_bus);
    hook_sig(SIGABRT, &g_prev_abrt, &g_has_abrt);
    hook_sig(SIGILL, &g_prev_ill, &g_has_ill);
    GhopDebug::g_crash_armed.store(true, std::memory_order_relaxed);
}
} // namespace GhopCrash

static void *banfix_thread(void *) {
#if !BANFIX_ENABLE_ALL
    __android_log_print(ANDROID_LOG_WARN, "GhopGhop", "BanFix: VANILLA MODE (BANFIX_ENABLE_ALL=0, zero native patches)");
#endif
    bool anogs_done = false;
    bool ue4_done = false;
    bool anort_done = false;
    bool hdmpve_done = false;

    for (int tries = 0; tries < 300; ++tries) {
        if (!anogs_done) {
            uintptr_t b = findLibrary("libanogs.so");
            if (b != 0) {
                apply_anogs_fix();
                anogs_done = true;
                GhopDebug::g_anogs_base.store(b, std::memory_order_relaxed);
                GhopDebug::g_anogs_ok.store(true, std::memory_order_relaxed);
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "BanFix: libanogs.so patched+hooked base=0x%lx", (unsigned long)b);
                GhopDebug::log(1, "BanFix: libanogs.so armed (0x%lx)", (unsigned long)b);
            }
        }
        if (!ue4_done) {
            uintptr_t b = findLibrary("libUE4.so");
            if (b != 0) {
                apply_ue4_fix();
                ue4_done = true;
                GhopDebug::g_ue4_base.store(b, std::memory_order_relaxed);
                GhopDebug::g_ue4_ok.store(true, std::memory_order_relaxed);
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "BanFix: libUE4.so patched+hooked base=0x%lx", (unsigned long)b);
                GhopDebug::log(1, "BanFix: libUE4.so armed (0x%lx)", (unsigned long)b);
                GhopCrash::install();
            }
        }
        if (!anort_done) {
            uintptr_t b = findLibrary("libanort.so");
            if (b != 0) {
                apply_anort_fix();
                anort_done = true;
                GhopDebug::g_anort_base.store(b, std::memory_order_relaxed);
                GhopDebug::g_anort_ok.store(true, std::memory_order_relaxed);
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "BanFix: libanort.so patched base=0x%lx", (unsigned long)b);
                GhopDebug::log(1, "BanFix: libanort.so armed (0x%lx)", (unsigned long)b);
            }
        }
        if (!hdmpve_done) {
            uintptr_t b = findLibrary("libhdmpve.so");
            if (b != 0) {
                apply_hdmpve_fix();
                hdmpve_done = true;
                GhopDebug::g_hdmpve_base.store(b, std::memory_order_relaxed);
                GhopDebug::g_hdmpve_ok.store(true, std::memory_order_relaxed);
                __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "BanFix: libhdmpve.so patched base=0x%lx", (unsigned long)b);
                GhopDebug::log(1, "BanFix: libhdmpve.so armed (0x%lx)", (unsigned long)b);
            }
        }
        if (anogs_done && ue4_done && anort_done && hdmpve_done)
            break;
        usleep(100000);
    }
    GhopCrash::install();
    sleep(15);
    GhopCrash::install();
    __android_log_print(ANDROID_LOG_INFO, "GhopGhop", "BanFix: GhopCrash re-armed after late init");
    GhopDebug::log(1, "BanFix: GhopCrash re-armed after late init");
    return nullptr;
}

static void install_full_fix(JavaVM *vm = nullptr) {
    static bool s_started = false;
    if (s_started) {
        TlgLogger::setVM(vm);
        GhopCrash::install();
        return;
    }
    s_started = true;
    GhopDebug::load_tail_from_file();
    GhopCrash::install();
    TlgLogger::start(vm);
    pthread_t t;
    pthread_create(&t, nullptr, banfix_thread, nullptr);
    pthread_detach(t);
}
