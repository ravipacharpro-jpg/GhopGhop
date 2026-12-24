#include "AImGui.hpp"
#include "ANwCreator.hpp"

#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <mutex>
#include <vector>

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT 0x00000040
#endif

namespace
{
    struct TouchState
    {
        float x = 0.0f;
        float y = 0.0f;
        bool  down = false;
        bool  pendingDownPulse = false;
    };

    struct QueuedKeyEv
    {
        int32_t      keyCode;
        int32_t      action;
        unsigned int ch;
    };

    std::mutex               g_InputMutex;
    TouchState               g_Touch;
    std::vector<QueuedKeyEv> g_PendingKeys;
} // namespace

extern "C" void ImGui_SetTouchEvent(int action, float x, float y)
{
    int masked = action & AMOTION_EVENT_ACTION_MASK;
    std::lock_guard<std::mutex> lock(g_InputMutex);

    switch (masked)
    {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
            g_Touch.down = true;
            g_Touch.pendingDownPulse = true;
            g_Touch.x = x;
            g_Touch.y = y;
            break;

        case AMOTION_EVENT_ACTION_MOVE:
            g_Touch.down = true;
            g_Touch.x = x;
            g_Touch.y = y;
            break;

        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP:
        case AMOTION_EVENT_ACTION_CANCEL:
            g_Touch.down = false;
            g_Touch.x = x;
            g_Touch.y = y;
            break;

        default:
            break;
    }
}

extern "C" void ImGui_QueueKeyEvent(int32_t keyCode, int32_t action, unsigned int unicodeChar)
{
    std::lock_guard<std::mutex> lock(g_InputMutex);
    if (g_PendingKeys.size() < 64)
        g_PendingKeys.push_back({keyCode, action, unicodeChar});
}

using JNIEnvHelper = ::android::anwcreator::detail::jni::JNIEnvironment;

namespace android
{
    static int GetActivityWindowVisibility(ANativeActivity *activity)
    {
        if (!activity || !activity->vm || !activity->clazz)
            return -1;

        JNIEnvHelper jniEnv(activity->vm);
        if (!jniEnv.IsValid())
            return -1;

        JNIEnv *env = jniEnv;

        anwcreator::detail::jni::LocalRef activityCls(env, env->GetObjectClass(activity->clazz));
        if (!activityCls)
            return -1;

        jmethodID getWindow = env->GetMethodID(activityCls, "getWindow", "()Landroid/view/Window;");
        if (!getWindow || env->ExceptionCheck())
        {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return -1;
        }

        anwcreator::detail::jni::LocalRef windowObj(env, env->CallObjectMethod(activity->clazz, getWindow));
        if (env->ExceptionCheck()) { env->ExceptionClear(); return -1; }
        if (!windowObj)
            return -1;

        anwcreator::detail::jni::LocalRef windowCls(env, env->GetObjectClass(windowObj));
        jmethodID getDecorView = env->GetMethodID(windowCls, "getDecorView", "()Landroid/view/View;");
        if (!getDecorView || env->ExceptionCheck())
        {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return -1;
        }

        anwcreator::detail::jni::LocalRef decorView(env, env->CallObjectMethod(windowObj, getDecorView));
        if (env->ExceptionCheck()) { env->ExceptionClear(); return -1; }
        if (!decorView)
            return -1;

        anwcreator::detail::jni::LocalRef viewCls(env, env->GetObjectClass(decorView));
        jmethodID getVisibility = env->GetMethodID(viewCls, "getWindowVisibility", "()I");
        if (!getVisibility || env->ExceptionCheck())
        {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return -1;
        }

        jint visibility = env->CallIntMethod(decorView, getVisibility);
        if (env->ExceptionCheck()) { env->ExceptionClear(); return -1; }
        return static_cast<int>(visibility);
    }

    AImGui::AImGui(const Options &options) : m_options(options)
    {
        InitEnvironment();
    }

    AImGui::~AImGui()
    {
        UnInitEnvironment();
    }

    void AImGui::BeginFrame()
    {
        static bool sVisibilityInitialized = false;
        static int  sLastVisibility        = -2;

        if (m_reinitPending)
        {
            m_reinitPending = false;
            m_options.skipScreenshot = m_newSkipScreenshot;
            if (m_state)
                UnInitEnvironment();
            InitEnvironment();
        }
        else if (!m_state)
        {
            InitEnvironment();
        }

        static uint32_t s_visCheckTick = 0;
        const bool doVisCheck = ((s_visCheckTick++ % 30u) == 0u);
        if (m_options.activity && doVisCheck)
        {
            int vis = GetActivityWindowVisibility(m_options.activity);
            if (vis != -1)
            {
                if (!sVisibilityInitialized)
                {
                    sLastVisibility        = vis;
                    sVisibilityInitialized = true;
                }
                else if (vis != sLastVisibility)
                {
                    if (sLastVisibility != 0 && vis == 0)
                    {
                        UnInitEnvironment();
                        InitEnvironment();
                    }
                    sLastVisibility = vis;
                }
            }
        }

        if (!m_state)
            return;

        if (m_options.activity && m_nativeWindow && doVisCheck)
            ANwCreator::EnsureVisible(m_options.activity, m_nativeWindow);

        if (m_imguiContext)
        {
            ImGui::SetCurrentContext(m_imguiContext);

            ImGuiIO &io = ImGui::GetIO();
            io.DisplaySize = ImVec2(static_cast<float>(m_screenWidth), static_cast<float>(m_screenHeight));

            TouchState touchCopy{};
            std::vector<QueuedKeyEv> keysCopy;
            {
                std::lock_guard<std::mutex> lock(g_InputMutex);
                touchCopy = g_Touch;
                g_Touch.pendingDownPulse = false;
                if (!g_PendingKeys.empty())
                    keysCopy.swap(g_PendingKeys);
            }

            bool effectiveDown = touchCopy.down || touchCopy.pendingDownPulse;
            io.MousePos     = ImVec2(touchCopy.x, touchCopy.y);
            io.MouseDown[0] = effectiveDown;

            for (const auto &k : keysCopy)
            {
                if (k.keyCode >= 0 && k.keyCode < 512)
                    io.KeysDown[k.keyCode] = (k.action == AKEY_EVENT_ACTION_DOWN);
                if (k.action == AKEY_EVENT_ACTION_DOWN && k.ch > 0)
                    io.AddInputCharacter(k.ch);
            }
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplAndroid_NewFrame(m_screenWidth, m_screenHeight);
        {
            ImGuiIO &io = ImGui::GetIO();
            if (io.DisplaySize.x <= 1.0f || io.DisplaySize.y <= 1.0f)
                io.DisplaySize = ImVec2(static_cast<float>(m_screenWidth), static_cast<float>(m_screenHeight));
        }
        ImGui::NewFrame();
    }

    void AImGui::EndFrame()
    {
        if (!m_state)
            return;

        ImGui::Render();
        glViewport(0, 0, m_screenWidth, m_screenHeight);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (m_display != EGL_NO_DISPLAY && m_surface != EGL_NO_SURFACE)
            eglSwapBuffers(m_display, m_surface);
    }

    bool AImGui::InitEnvironment()
    {
        ++m_initAttempts;
        if (!m_options.activity)
            return false;

        ANwCreator::CreateOptions createOptions;
        createOptions.name           = "GhopOverlay";
        createOptions.skipScreenshot = m_options.skipScreenshot;

        m_nativeWindow = ANwCreator::Create(m_options.activity, createOptions);
        if (!m_nativeWindow)
            return false;

        ANativeWindow_acquire(m_nativeWindow);
        m_skipActive = ANwCreator::IsSkipScreenshotApplied(m_nativeWindow);

        auto displayInfo = ANwCreator::GetDisplayInfo(m_options.activity);
        // Fix #45: guard m_nativeWindow before ANativeWindow_getWidth/Height (null -> SIGSEGV)
        m_screenWidth    = displayInfo.width > 0 ? displayInfo.width
                         : (m_nativeWindow ? ANativeWindow_getWidth(m_nativeWindow) : 0);
        m_screenHeight   = displayInfo.height > 0 ? displayInfo.height
                         : (m_nativeWindow ? ANativeWindow_getHeight(m_nativeWindow) : 0);
        if (m_screenWidth <= 0 || m_screenHeight <= 0)
        {
            UnInitEnvironment();
            return false;
        }

        m_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (EGL_NO_DISPLAY == m_display || EGL_TRUE != eglInitialize(m_display, nullptr, nullptr))
        {
            UnInitEnvironment();
            return false;
        }

        EGLint    numConfig = 0;
        EGLConfig config{};
        const EGLint attribs[] = {
            EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
            EGL_RED_SIZE,        8,
            EGL_GREEN_SIZE,      8,
            EGL_BLUE_SIZE,       8,
            EGL_ALPHA_SIZE,      8,
            EGL_DEPTH_SIZE,      24,
            EGL_STENCIL_SIZE,    8,
            EGL_SAMPLE_BUFFERS,  0,
            EGL_NONE
        };

        if (EGL_TRUE != eglChooseConfig(m_display, attribs, &config, 1, &numConfig) || numConfig == 0)
        {
            UnInitEnvironment();
            return false;
        }

        EGLint format = 0;
        if (EGL_TRUE != eglGetConfigAttrib(m_display, config, EGL_NATIVE_VISUAL_ID, &format))
        {
            UnInitEnvironment();
            return false;
        }

        ANativeWindow_setBuffersGeometry(m_nativeWindow, 0, 0, format);

        m_surface = eglCreateWindowSurface(m_display, config, m_nativeWindow, nullptr);
        if (EGL_NO_SURFACE == m_surface)
        {
            UnInitEnvironment();
            return false;
        }

        const EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        m_context = eglCreateContext(m_display, config, EGL_NO_CONTEXT, contextAttribs);
        if (EGL_NO_CONTEXT == m_context || EGL_TRUE != eglMakeCurrent(m_display, m_surface, m_surface, m_context))
        {
            UnInitEnvironment();
            return false;
        }
        eglSwapInterval(m_display, 1);

        IMGUI_CHECKVERSION();
        m_imguiContext = ImGui::CreateContext();
        if (!m_imguiContext)
        {
            UnInitEnvironment();
            return false;
        }

        ImGui::SetCurrentContext(m_imguiContext);
        ImGui::GetIO().IniFilename = nullptr;

        if (!ImGui_ImplAndroid_Init(m_nativeWindow) || !ImGui_ImplOpenGL3_Init("#version 300 es"))
        {
            UnInitEnvironment();
            return false;
        }

        if (m_options.onContextReady)
            m_options.onContextReady();

        glViewport(0, 0, m_screenWidth, m_screenHeight);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

        m_initAttempts = 0;
        ++m_contextGen;
        m_state = true;
        return true;
    }

    void AImGui::UnInitEnvironment()
    {
        m_state = false;
        m_skipActive = false;

        if (m_imguiContext)
        {
            ImGui::SetCurrentContext(m_imguiContext);
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplAndroid_Shutdown();
            ImGui::DestroyContext(m_imguiContext);
            m_imguiContext = nullptr;
        }

        if (EGL_NO_DISPLAY != m_display)
        {
            eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            if (EGL_NO_CONTEXT != m_context)
            {
                eglDestroyContext(m_display, m_context);
                m_context = EGL_NO_CONTEXT;
            }
            if (EGL_NO_SURFACE != m_surface)
            {
                eglDestroySurface(m_display, m_surface);
                m_surface = EGL_NO_SURFACE;
            }
            // Do not call eglTerminate(EGL_DEFAULT_DISPLAY): UE4 RenderThread shares it process-wide.
            m_display = EGL_NO_DISPLAY;
        }

        if (m_nativeWindow)
        {
            ANwCreator::Destroy(m_options.activity, m_nativeWindow);
            ANativeWindow_release(m_nativeWindow);
            m_nativeWindow = nullptr;
        }
    }

    void AImGui::SetSecureMode(bool enable)
    {
        if (m_reinitPending && m_newSkipScreenshot == enable)
            return;
        if (!m_reinitPending && m_options.skipScreenshot == enable)
            return;

        m_newSkipScreenshot = enable;
        m_reinitPending     = true;
    }
} // namespace android
