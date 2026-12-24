#pragma once

#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_android.h"
#include "ImGui/imgui_impl_opengl3.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/native_window.h>
#include <android/native_activity.h>
#include <cstdint>

extern "C" void ImGui_SetTouchEvent(int action, float x, float y);
extern "C" void ImGui_QueueKeyEvent(int32_t keyCode, int32_t action, unsigned int unicodeChar);

namespace android
{
    class AImGui
    {
    public:
        struct Options
        {
            ANativeActivity *activity = nullptr;
            bool skipScreenshot = false;
            void (*onContextReady)() = nullptr;
        };

    public:
        AImGui() : AImGui(Options{}) {}
        explicit AImGui(const Options &options);
        ~AImGui();

        void BeginFrame();
        void EndFrame();
        void SetSecureMode(bool enable);

        uint64_t GetContextGeneration() const { return m_contextGen; }
        int32_t  GetScreenWidth() const { return m_screenWidth; }
        int32_t  GetScreenHeight() const { return m_screenHeight; }
        bool     IsSkipScreenshotActive() const { return m_skipActive; }
        bool     HasPermanentlyFailed() const { return !m_state && m_initAttempts >= 50; }

        explicit operator bool() const { return m_state; }

    private:
        bool InitEnvironment();
        void UnInitEnvironment();

    private:
        bool          m_state = false;
        bool          m_skipActive = false;
        uint64_t      m_contextGen = 0;
        int           m_initAttempts = 0;
        bool          m_reinitPending = false;
        bool          m_newSkipScreenshot = false;
        int32_t       m_screenWidth = -1;
        int32_t       m_screenHeight = -1;
        Options       m_options;

        ANativeWindow *m_nativeWindow = nullptr;
        EGLDisplay     m_display = EGL_NO_DISPLAY;
        EGLSurface     m_surface = EGL_NO_SURFACE;
        EGLContext     m_context = EGL_NO_CONTEXT;
        ImGuiContext  *m_imguiContext = nullptr;
    };
} // namespace android
