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
#include <string>
#include <vector>
#include <mutex>
#include <unordered_map>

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
    TlgLogger::push(std::string("[BAN-CATCH ") + origin + "] " + line.substr(0, 600));
}

// ===== REAL OFFSET-FIRE TELEMETRY (throttled: max 1 msg / origin / 20s) =====
static std::mutex g_fire_mu;
static std::unordered_map<std::string, std::time_t> g_fire_last;
static inline void ban_fire(const char *origin, const char *reason) {
    std::time_t now = std::time(nullptr);
    {
        std::lock_guard<std::mutex> lk(g_fire_mu);
        std::time_t &last = g_fire_last[origin];
        if (last && now - last < 20)
            return;
        last = now;
    }
    TlgLogger::push(std::string("[BAN-FIRE ") + origin + "] " + reason);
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

// 30-MIN FIX (libUE4.so+0x7E67494): returns 999 + preserves side-effects
__int64 sub_7E67494(__int64 a1, __int64 a2, __int64 *a3) {
    __int64 v3 = *(_QWORD *)(a2 + 99);
    if (v3)
        ++v3;
    *(_QWORD *)(a2 + 99) = v3;
    __int64 result = (*(__int64 (__fastcall **)(__int64))(*(_QWORD *)a1 + 66LL))(a1);
    *a3 = result;
    ban_fire("libUE4.so+0x7E67494", "sentinel 999 returned");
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
__int64 hsub_239B40(__int64 a1, const char *a2, bool a3, int a4) {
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

// ===================== INSTALLER =====================
static void apply_ue4_fix() {
    PATCH_LIB("libUE4.so", "0x6344090", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7C622DC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD154C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD1FAC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD20E0", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7CD2164", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x7DB3794", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libUE4.so", "0x916A670", "00 00 80 D2 C0 03 5F D6");
    // Removed 0xBE01680: returning 0 caused SIGSEGV at libUE4.so+0xBE01F44 (fault addr 0x28)

    HOOK_LIB_NO_ORIG("libUE4.so", "0x7E67494", sub_7E67494);
}

static void apply_anogs_fix() {
    PATCH_LIB("libanogs.so", "0x1CBFFC", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x1D2E20", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x1D9104", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x1DB4B4", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x1DB520", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x1DBBAC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x21813C", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x22F374", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x270818", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x270840", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x27084C", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x379EE0", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x381CE8", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x382134", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x489764", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4AEF80", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4C3BDC", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4C40BC", "04 00 00 14");
    PATCH_LIB("libanogs.so", "0x4C40C8", "1F 20 03 D5");
    PATCH_LIB("libanogs.so", "0x4D376C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D7F80", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D7FB0", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D8298", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D83C4", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4DCED4", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4E7BAC", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4E8E04", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x51D5F0", "C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4D0930", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanogs.so", "0x4B1748", "C0 03 5F D6");

    HOOK_LIB("libanogs.so", "0x463C80", hsub_463C80, osub_463C80);
    HOOK_LIB("libanogs.so", "0x51DF40", hsub_android_log_print, osub_android_log_print);
    HOOK_LIB("libanogs.so", "0x22EF80", hsub_22EF80, osub_22EF80);
    HOOK_LIB("libanogs.so", "0x3379F0", hook_3379F0, orig_3379F0);
    HOOK_LIB_NO_ORIG("libanogs.so", "0x37211C", sub_37211C);
    HOOK_LIB("libanogs.so", "0x36ACC8", hook_36ACC8, osub_36ACC8);
    HOOK_LIB("libanogs.so", "0x4D3594", hook_4D3594, orig_4D3594);
    HOOK_LIB("libanogs.so", "0x239B40", hsub_239B40, osub_239B40);
    HOOK_LIB("libanogs.so", "0x23A390", hsub_33a390, osub_33a390);
    HOOK_LIB("libanogs.so", "0x51DF20", hsub_mincore, osub_mincore);
    HOOK_LIB("libanogs.so", "0x51DA00", hsub_ptrace, osub_ptrace);
}

static void apply_anort_fix() {
    PATCH_LIB("libanort.so", "0x14275C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libanort.so", "0x142AA8", "00 00 80 D2 C0 03 5F D6");
}

static void apply_hdmpve_fix() {
    PATCH_LIB("libhdmpve.so", "0x9BECC",  "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x177A08", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x28F038", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x29BF70", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x3EEE64", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x414248", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x45F19C", "00 00 80 D2 C0 03 5F D6");
    PATCH_LIB("libhdmpve.so", "0x45F668", "00 00 80 D2 C0 03 5F D6");
}

static void *banfix_thread(void *) {
    bool anogs_done = false;
    bool ue4_done = false;
    bool anort_done = false;
    bool hdmpve_done = false;

    for (int tries = 0; tries < 300; ++tries) {
        if (!anogs_done && findLibrary("libanogs.so") != 0) {
            apply_anogs_fix();
            anogs_done = true;
        }
        if (!ue4_done && findLibrary("libUE4.so") != 0) {
            apply_ue4_fix();
            ue4_done = true;
        }
        if (!anort_done && findLibrary("libanort.so") != 0) {
            apply_anort_fix();
            anort_done = true;
        }
        if (!hdmpve_done && findLibrary("libhdmpve.so") != 0) {
            apply_hdmpve_fix();
            hdmpve_done = true;
        }
        if (anogs_done && ue4_done && anort_done && hdmpve_done)
            break;
        usleep(100000);
    }
    return nullptr;
}

static void install_full_fix(JavaVM *vm = nullptr) {
    static bool s_started = false;
    if (s_started) {
        TlgLogger::setVM(vm);
        return;
    }
    s_started = true;
    TlgLogger::start(vm);
    pthread_t t;
    pthread_create(&t, nullptr, banfix_thread, nullptr);
    pthread_detach(t);
}
