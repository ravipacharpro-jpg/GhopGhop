#pragma once

#include "curl/curl-android-arm64-v8a/include/curl/curl.h"

#include "VOIDAdmin/json.hpp"
#include "VOIDAdmin/oxorany.h"
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <cctype>
#define MACHINE_ID_PATH oxorany("/data/user/0/") + GetPackageName() + oxorany("/files/.new_machine_id")

using namespace std;
using json = nlohmann::json;

const std::string XOR_KEY = "a9@fJ#2!dXzQpLm&7VbW^YsC*K5$6hT";

namespace Auth
{
    bool check(const std::string &license_key, const std::string &hwid);
    bool checkandroid(const std::string &license_key, const std::string &hwid);
    int license(const std::string &license_key);
    int protect(const std::string &license_key);
    int kick(const std::string &license_key);
    int kill(const std::string &license_key);
    int sendid(const std::string &gameidplusplayer);
    int idchecker(const std::string &gameidplusplayer);
    int ServerConnection();
}

// Auth
size_t WriteCallback(void *contents, size_t size, size_t nmemb, std::string *output)
{
    size_t totalSize = size * nmemb;
    output->append((char *)contents, totalSize);
    return totalSize;
}

void EncryptDecrypt(const std::string &filePath, const std::string &Keys)
{
    std::ifstream inputFile(filePath, std::ios::binary);
    if (!inputFile)
        return;

    std::string data((std::istreambuf_iterator<char>(inputFile)), std::istreambuf_iterator<char>());
    inputFile.close();

    size_t pos = 0;
    while ((pos = data.find(Keys, pos)) != std::string::npos)
    {
        size_t length = Keys.size();
        for (size_t i = 0; i < length; i++)
        {
            data[pos + i] ^= XOR_KEY[i % XOR_KEY.size()];
        }
        pos += length;
    }

    std::ofstream outputFile(filePath, std::ios::binary | std::ios::trunc);
    if (outputFile)
    {
        outputFile.write(data.data(), data.size());
        outputFile.close();
    }
}

std::string url_encode(const std::string &value)
{
    char buffer[3];
    std::string encoded;
    for (unsigned char c : value)
    {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
        {
            encoded += c;
        }
        else
        {
            snprintf(buffer, sizeof(buffer), "%%%02X", c);
            encoded += buffer;
        }
    }
    return encoded;
}

int OpenURL(const char *url)
{
    JavaVM *java_vm = g_App->activity->vm;
    JNIEnv *java_env = NULL;

    jint jni_return = java_vm->GetEnv((void **)&java_env, JNI_VERSION_1_6);
    if (jni_return == JNI_ERR)
        return -1;

    jni_return = java_vm->AttachCurrentThread(&java_env, NULL);
    if (jni_return != JNI_OK)
        return -2;

    jclass native_activity_clazz = java_env->GetObjectClass(g_App->activity->clazz);
    if (native_activity_clazz == NULL)
        return -3;

    jmethodID method_id = java_env->GetMethodID(native_activity_clazz, "AndroidThunkJava_LaunchURL", "(Ljava/lang/String;)V");
    if (method_id == NULL)
        return -4;

    jstring retStr = java_env->NewStringUTF(url);
    java_env->CallVoidMethod(g_App->activity->clazz, method_id, retStr);

    jni_return = java_vm->DetachCurrentThread();
    if (jni_return != JNI_OK)
        return -5;

    return 0;
}

std::string getClipboardText()
{
    if (!g_App)
        return "";
    auto activity = g_App->activity;
    if (!activity)
        return "";
    auto vm = activity->vm;
    if (!vm)
        return "";
    auto object = activity->clazz;
    if (!object)
        return "";
    std::string result;
    JNIEnv *env;
    vm->AttachCurrentThread(&env, 0);
    {
        auto ContextClass = env->FindClass("android/content/Context");
        auto getSystemServiceMethod = env->GetMethodID(ContextClass, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
        auto str = env->NewStringUTF("clipboard");
        auto clipboardManager = env->CallObjectMethod(object, getSystemServiceMethod, str);
        env->DeleteLocalRef(str);
        auto ClipboardManagerClass = env->FindClass("android/content/ClipboardManager");
        auto getText = env->GetMethodID(ClipboardManagerClass, "getText", "()Ljava/lang/CharSequence;");
        auto CharSequenceClass = env->FindClass("java/lang/CharSequence");
        auto toStringMethod = env->GetMethodID(CharSequenceClass, "toString", "()Ljava/lang/String;");
        auto text = env->CallObjectMethod(clipboardManager, getText);
        if (text)
        {
            str = (jstring)env->CallObjectMethod(text, toStringMethod);
            result = env->GetStringUTFChars(str, 0);
            env->DeleteLocalRef(str);
            env->DeleteLocalRef(text);
        }
        env->DeleteLocalRef(CharSequenceClass);
        env->DeleteLocalRef(ClipboardManagerClass);
        env->DeleteLocalRef(clipboardManager);
        env->DeleteLocalRef(ContextClass);
    }
    vm->DetachCurrentThread();
    return result;
}

std::string trim(const std::string &str)
{
    auto start = str.begin();
    while (start != str.end() && std::isspace(*start))
    {
        ++start;
    }

    auto end = str.end();
    do
    {
        --end;
    } while (end != start && std::isspace(*end));

    return std::string(start, end + 1);
}

// --- BYPASS EDILEN AUTH FONKSIYONLARI ---

int Auth::sendid(const std::string &gameidplusplayer)
{
    (void)gameidplusplayer;
    return 1;
}

int Auth::idchecker(const std::string &gameidplusplayer)
{
    (void)gameidplusplayer;
    return 1;
}

bool Auth::check(const std::string &license_key, const std::string &hwid)
{
    (void)license_key;
    (void)hwid;
    return true;
}

bool Auth::checkandroid(const std::string &license_key, const std::string &hwid)
{
    (void)license_key;
    (void)hwid;
    return true;
}

int Auth::license(const std::string &license_key)
{
    (void)license_key;
    return 1;
}

int Auth::protect(const std::string &license_key)
{
    (void)license_key;
    return 1;
}

int Auth::kick(const std::string &license_key)
{
    (void)license_key;
    return 0;
}

int Auth::ServerConnection()
{
    return 0;
}

int Auth::kill(const std::string &license_key)
{
    (void)license_key;
    return 0;
}

// --- CIHAZ / HWID FONKSIYONLARI ---

const char *GetSystemProperty(JNIEnv *env, const char *property)
{
    jclass systemPropClass = env->FindClass("android/os/SystemProperties");
    if (!systemPropClass)
        return nullptr;

    jmethodID getMethod = env->GetStaticMethodID(systemPropClass, "get", "(Ljava/lang/String;)Ljava/lang/String;");
    if (!getMethod)
        return nullptr;

    jstring propName = env->NewStringUTF(property);
    jstring propValue = (jstring)env->CallStaticObjectMethod(systemPropClass, getMethod, propName);

    return env->GetStringUTFChars(propValue, 0);
}

const char *GetUUIDFromBytes(JNIEnv *env, const char *uuid)
{
    jclass uuidClass = env->FindClass("java/util/UUID");
    if (!uuidClass)
        return nullptr;

    auto len = strlen(uuid);
    jbyteArray myJByteArray = env->NewByteArray(len);
    env->SetByteArrayRegion(myJByteArray, 0, len, (const jbyte *)uuid);

    jmethodID nameUUIDFromBytesMethod = env->GetStaticMethodID(uuidClass, "nameUUIDFromBytes", "([B)Ljava/util/UUID;");
    if (!nameUUIDFromBytesMethod)
        return nullptr;

    jobject uuidObj = env->CallStaticObjectMethod(uuidClass, nameUUIDFromBytesMethod, myJByteArray);
    if (!uuidObj)
        return nullptr;

    jmethodID toStringMethod = env->GetMethodID(uuidClass, "toString", "()Ljava/lang/String;");
    if (!toStringMethod)
        return nullptr;

    jstring str = (jstring)env->CallObjectMethod(uuidObj, toStringMethod);
    return env->GetStringUTFChars(str, 0);
}

const char *GetDeviceUniqueIdentifier(JNIEnv *env, const char *uuid)
{
    return GetUUIDFromBytes(env, uuid);
}

const char *GetHardware(JNIEnv *env)
{
    return GetSystemProperty(env, "ro.hardware");
}

const char *GetBootHardware(JNIEnv *env)
{
    return GetSystemProperty(env, "ro.boot.hardware");
}

const char *GetBuildFingerprint(JNIEnv *env)
{
    return GetSystemProperty(env, "ro.build.fingerprint");
}

const char *GetCpuAbi(JNIEnv *env)
{
    return GetSystemProperty(env, "ro.product.cpu.abi");
}

const char *GetAndroidID(JNIEnv *env)
{
    return GetSystemProperty(env, "android_id");
}

std::string ReadFile(const char *path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::string GetCpuSerial()
{
    std::string cpuInfo = ReadFile("/proc/cpuinfo");
    size_t pos = cpuInfo.find("Serial");
    if (pos != std::string::npos)
    {
        return cpuInfo.substr(pos, cpuInfo.find("\n", pos) - pos);
    }
    return "";
}

std::string GetMachineID()
{
    return ReadFile("/etc/machine-id");
}

std::string ReadMachineIDFromFile()
{
    std::ifstream file(MACHINE_ID_PATH);
    if (file.is_open())
    {
        std::string id;
        std::getline(file, id);
        file.close();
        return id;
    }
    return "";
}

void WriteMachineIDToFile(const std::string &id)
{
    std::ofstream file(MACHINE_ID_PATH);
    if (file.is_open())
    {
        file << id;
        file.close();
    }
}

std::string GenerateRandomID()
{
    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_int_distribution<> dis(0, 0xFFFFFFFF);
    std::uniform_int_distribution<> disShort(0, 0xFFFF);

    char buffer[37];
    snprintf(buffer, sizeof(buffer), "%08x-%04x-%04x-%04x-%08x%04x",
             dis(gen), disShort(gen), disShort(gen), disShort(gen), dis(gen), disShort(gen));
    return std::string(buffer);
}

std::string GetSecureMachineID()
{
    std::string id = ReadMachineIDFromFile();

    if (id.empty())
    {
        id = GenerateRandomID();
        WriteMachineIDToFile(id);
    }

    return id;
}

std::string AddEmulatorID(const char *License, const char *ID)
{
    auto activity = g_App->activity;
    auto vm = activity->vm;
    auto object = activity->clazz;

    JNIEnv *env;
    vm->AttachCurrentThread(&env, 0);

    std::string hwid = License;
    std::string machineID = GetMachineID();
    std::string machineID1 = GetSecureMachineID();
    hwid += GetHardware(env);
    hwid += GetBootHardware(env);
    hwid += GetBuildFingerprint(env);
    hwid += machineID;
    hwid += machineID1;
    hwid += ID;
    hwid += GetCpuAbi(env);
    hwid += GetAndroidID(env);

    std::string UUID = GetDeviceUniqueIdentifier(env, hwid.c_str());
    vm->DetachCurrentThread();

    return UUID;
}
