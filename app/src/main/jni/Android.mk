LOCAL_PATH := $(call my-dir)
MAIN_LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libcurl
LOCAL_SRC_FILES := curl/curl-android-$(TARGET_ARCH_ABI)/lib/libcurl.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libssl
LOCAL_SRC_FILES := curl/openssl-android-$(TARGET_ARCH_ABI)/lib/libssl.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libcrypto
LOCAL_SRC_FILES := curl/openssl-android-$(TARGET_ARCH_ABI)/lib/libcrypto.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE            := libdobby
LOCAL_SRC_FILES         := dobby/libraries/$(TARGET_ARCH_ABI)/libdobby.a
LOCAL_EXPORT_C_INCLUDES := $(LOCAL_PATH)/dobby/
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE    := GVoicePlugin

LOCAL_CFLAGS := -Wno-error=format-security -fvisibility=hidden -ffunction-sections -fdata-sections -w
LOCAL_CFLAGS += -fno-rtti -fno-exceptions -fpermissive
LOCAL_CPPFLAGS := -Wno-error=format-security -fvisibility=hidden -ffunction-sections -fdata-sections -w -Werror -s -std=c++17
LOCAL_CPPFLAGS += -Wno-error=c++11-narrowing -fms-extensions -fno-rtti -fno-exceptions -fpermissive
LOCAL_LDFLAGS += -Wl,--gc-sections,--strip-all -llog
LOCAL_ARM_MODE := arm

LOCAL_C_INCLUDES += $(MAIN_LOCAL_PATH)
LOCAL_C_INCLUDES += $(LOCAL_PATH)/curl/curl-android-$(TARGET_ARCH_ABI)/include
LOCAL_C_INCLUDES += $(LOCAL_PATH)/curl/openssl-android-$(TARGET_ARCH_ABI)/include

LOCAL_SRC_FILES := main.cpp \
        VOIDAdmin/Tools.cpp \
        VOIDAdmin/ElfImg.cpp \
        VOIDAdmin/fake_dlfcn.cpp \
        base64/base64.cpp \
        VOIDAdmin/plthook_elf.cpp \
        VOIDAdmin/android_native_app_glue.c \
        VOIDAdmin/Substrate/And64InlineHook.cpp \
        VOIDAdmin/Substrate/hde64.c \
        VOIDAdmin/Substrate/SubstrateDebug.cpp \
        VOIDAdmin/Substrate/SubstrateHook.cpp \
        VOIDAdmin/Substrate/SubstratePosixMemory.cpp \
        VOIDAdmin/Substrate/SymbolFinder.cpp \
        VOIDAdmin/KittyMemory/KittyMemory.cpp \
        VOIDAdmin/KittyMemory/MemoryPatch.cpp \
        VOIDAdmin/KittyMemory/MemoryBackup.cpp \
        VOIDAdmin/KittyMemory/KittyUtils.cpp \
        SDK/BGMI_Basic.cpp \
        SDK/BGMI_Basic_functions.cpp \
        SDK/BGMI_CoreUObject_functions.cpp \
        SDK/BGMI_Engine_functions.cpp \
        SDK/BGMI_ShadowTrackerExtra_functions.cpp \
        SDK/BGMI_Client_functions.cpp \
        SDK/BGMI_Gameplay_functions.cpp \
        ImGui/imgui.cpp \
        ImGui/imgui_draw.cpp \
        ImGui/imgui_tables.cpp \
        ImGui/imgui_widgets.cpp \
        ImGui/imgui_impl_android.cpp \
        ImGui/imgui_impl_opengl3.cpp \
        AImGui/AImGui.cpp

LOCAL_CPP_FEATURES := exceptions
LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv2 -lGLESv3 -lGLESv1_CM -lz
LOCAL_STATIC_LIBRARIES := libcurl libssl libcrypto libdobby
include $(BUILD_SHARED_LIBRARY)
