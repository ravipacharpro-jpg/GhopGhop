#pragma once

#include <jni.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android/native_activity.h>
#include <android/native_window_jni.h>
#include <dlfcn.h>
#include <sys/system_properties.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

#define GHOP_ANW_TAG "GhopOverlay"
#define GHOP_ANW_LOGD(...) ((void)__android_log_print(ANDROID_LOG_DEBUG, GHOP_ANW_TAG, __VA_ARGS__))
#define GHOP_ANW_LOGE(...) ((void)__android_log_print(ANDROID_LOG_ERROR, GHOP_ANW_TAG, __VA_ARGS__))

namespace android::anwcreator::detail::types
{
    enum class SurfaceControlFlags : uint32_t
    {
        eHidden           = 0x00000004,
        eSkipScreenshot   = 0x00000040,
        eSecure           = 0x00000080,
        eNonPremultiplied = 0x00000100,
        eOpaque           = 0x00000400,
        eNoColorFill      = 0x00004000,
    };

    enum class DisplayRotation : int32_t
    {
        Rotation0   = 0,
        Rotation90  = 1,
        Rotation180 = 2,
        Rotation270 = 3
    };
} // namespace android::anwcreator::detail::types

namespace android::anwcreator::detail::jni
{
    struct JNIEnvironment
    {
        JNIEnv *env;
        JavaVM *vm;

        explicit JNIEnvironment(JavaVM *javaVM) : env(nullptr), vm(javaVM)
        {
            if (vm)
                vm->AttachCurrentThread(&env, nullptr);
        }

        ~JNIEnvironment() = default;

        inline bool IsValid() const { return env != nullptr; }
        inline operator JNIEnv *() const { return env; }
        inline JNIEnv *operator->() const { return env; }

        inline bool CheckException() const
        {
            if (!env || !env->ExceptionCheck())
                return false;
            env->ExceptionClear();
            return true;
        }
    };

    struct LocalRef
    {
        JNIEnv *env;
        jobject obj;

        LocalRef(JNIEnv *e, jobject o) : env(e), obj(o) {}
        ~LocalRef()
        {
            if (env && obj)
                env->DeleteLocalRef(obj);
        }

        LocalRef(const LocalRef &) = delete;
        LocalRef &operator=(const LocalRef &) = delete;
        LocalRef(LocalRef &&other) noexcept : env(other.env), obj(other.obj) { other.obj = nullptr; }

        inline operator jobject() const { return obj; }
        inline operator jclass() const { return reinterpret_cast<jclass>(obj); }
        inline jobject get() const { return obj; }
        inline bool IsValid() const { return obj != nullptr; }
        inline explicit operator bool() const { return obj != nullptr; }
    };

    struct GlobalRef
    {
        JNIEnv *env;
        jobject obj;

        GlobalRef(JNIEnv *e, jobject o) : env(e), obj(nullptr)
        {
            if (e && o)
                obj = e->NewGlobalRef(o);
        }

        ~GlobalRef() { Release(); }

        void Release()
        {
            if (env && obj)
            {
                env->DeleteGlobalRef(obj);
                obj = nullptr;
            }
        }

        GlobalRef(const GlobalRef &) = delete;
        GlobalRef &operator=(const GlobalRef &) = delete;
        GlobalRef(GlobalRef &&other) noexcept : env(other.env), obj(other.obj) { other.obj = nullptr; }

        inline operator jobject() const { return obj; }
        inline jobject get() const { return obj; }
        inline bool IsValid() const { return obj != nullptr; }
        inline explicit operator bool() const { return obj != nullptr; }
    };
} // namespace android::anwcreator::detail::jni

namespace android::anwcreator::detail::framework
{
    struct DisplayInfo
    {
        int32_t                width = 0;
        int32_t                height = 0;
        types::DisplayRotation rotation = types::DisplayRotation::Rotation0;
        float                  refreshRate = 60.0f;
    };

    class Display
    {
    public:
        static DisplayInfo GetDisplayInfo(JNIEnv *env, ANativeActivity *activity)
        {
            DisplayInfo info{};
            if (!env || !activity || !activity->clazz)
                return info;

            jni::LocalRef activityCls(env, env->GetObjectClass(activity->clazz));
            if (!activityCls)
                return info;

            jmethodID getWindowManager =
                env->GetMethodID(activityCls, "getWindowManager", "()Landroid/view/WindowManager;");
            if (!getWindowManager)
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return info;
            }

            jni::LocalRef windowManager(env, env->CallObjectMethod(activity->clazz, getWindowManager));
            if (env->ExceptionCheck()) { env->ExceptionClear(); return info; }
            if (!windowManager)
                return info;

            jni::LocalRef windowManagerCls(env, env->GetObjectClass(windowManager));
            jmethodID getDefaultDisplay =
                env->GetMethodID(windowManagerCls, "getDefaultDisplay", "()Landroid/view/Display;");
            if (!getDefaultDisplay)
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return info;
            }

            jni::LocalRef display(env, env->CallObjectMethod(windowManager, getDefaultDisplay));
            if (env->ExceptionCheck()) { env->ExceptionClear(); return info; }
            if (!display)
                return info;

            jni::LocalRef displayMetricsCls(env, env->FindClass("android/util/DisplayMetrics"));
            if (!displayMetricsCls)
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return info;
            }
            jmethodID displayMetricsCtor = env->GetMethodID(displayMetricsCls, "<init>", "()V");
            if (!displayMetricsCtor)
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return info;
            }
            jni::LocalRef displayMetrics(env, env->NewObject(displayMetricsCls, displayMetricsCtor));
            if (!displayMetrics)
                return info;

            jni::LocalRef displayCls(env, env->GetObjectClass(display));
            jmethodID getRealMetrics =
                env->GetMethodID(displayCls, "getRealMetrics", "(Landroid/util/DisplayMetrics;)V");
            if (getRealMetrics)
            {
                env->CallVoidMethod(display, getRealMetrics, displayMetrics.get());
                if (env->ExceptionCheck()) env->ExceptionClear();
            }

            jfieldID widthPixelsField  = env->GetFieldID(displayMetricsCls, "widthPixels", "I");
            jfieldID heightPixelsField = env->GetFieldID(displayMetricsCls, "heightPixels", "I");
            if (widthPixelsField && heightPixelsField)
            {
                info.width  = env->GetIntField(displayMetrics, widthPixelsField);
                info.height = env->GetIntField(displayMetrics, heightPixelsField);
            }

            jmethodID getRotation = env->GetMethodID(displayCls, "getRotation", "()I");
            if (getRotation)
            {
                info.rotation = static_cast<types::DisplayRotation>(env->CallIntMethod(display, getRotation));
                if (env->ExceptionCheck()) env->ExceptionClear();
            }

            jmethodID getRefreshRate = env->GetMethodID(displayCls, "getRefreshRate", "()F");
            if (getRefreshRate)
            {
                info.refreshRate = env->CallFloatMethod(display, getRefreshRate);
                if (env->ExceptionCheck()) env->ExceptionClear();
            }

            return info;
        }
    };

    class SurfaceControl
    {
    public:
        struct Builder
        {
            JNIEnv *env;
            jobject builder;
            jclass  builderClass;
            bool    skipFlagsApplied = false;

            explicit Builder(JNIEnv *e) : env(e), builder(nullptr), builderClass(nullptr)
            {
                jclass localCls = env->FindClass("android/view/SurfaceControl$Builder");
                if (env->ExceptionCheck()) { env->ExceptionClear(); localCls = nullptr; }
                builderClass = localCls;
                if (!builderClass)
                    return;

                jmethodID ctor = env->GetMethodID(builderClass, "<init>", "()V");
                if (!ctor || env->ExceptionCheck()) { env->ExceptionClear(); return; }
                builder = env->NewObject(builderClass, ctor);
                if (env->ExceptionCheck()) { env->ExceptionClear(); builder = nullptr; }
            }

            ~Builder()
            {
                if (env && builder)
                    env->DeleteLocalRef(builder);
                if (env && builderClass)
                    env->DeleteLocalRef(builderClass);
            }

            Builder &SetName(const char *name)
            {
                if (!builder || !builderClass)
                    return *this;

                jmethodID setName = env->GetMethodID(
                    builderClass,
                    "setName",
                    "(Ljava/lang/String;)Landroid/view/SurfaceControl$Builder;");
                if (!setName || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jni::LocalRef jName(env, env->NewStringUTF(name ? name : "AImGui"));
                jobject next = env->CallObjectMethod(builder, setName, jName.get());
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, builder))
                {
                    env->DeleteLocalRef(builder);
                    builder = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Builder &SetParent(jobject parent)
            {
                if (!builder || !builderClass || !parent)
                    return *this;

                jmethodID setParent = env->GetMethodID(
                    builderClass,
                    "setParent",
                    "(Landroid/view/SurfaceControl;)Landroid/view/SurfaceControl$Builder;");
                if (!setParent || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(builder, setParent, parent);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, builder))
                {
                    env->DeleteLocalRef(builder);
                    builder = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Builder &SetBufferSize(int32_t width, int32_t height)
            {
                if (!builder || !builderClass || width <= 0 || height <= 0)
                    return *this;

                jmethodID setBufferSize = env->GetMethodID(
                    builderClass,
                    "setBufferSize",
                    "(II)Landroid/view/SurfaceControl$Builder;");
                if (!setBufferSize || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(builder, setBufferSize, width, height);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, builder))
                {
                    env->DeleteLocalRef(builder);
                    builder = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Builder &SetFlags(uint32_t flags, uint32_t mask)
            {
                if (!builder || !builderClass)
                    return *this;

                jmethodID setFlags = env->GetMethodID(
                    builderClass,
                    "setFlags",
                    "(II)Landroid/view/SurfaceControl$Builder;");
                if (!setFlags || env->ExceptionCheck())
                {
                    if (env->ExceptionCheck()) env->ExceptionClear();
                    return *this;
                }

                jobject next = env->CallObjectMethod(
                    builder,
                    setFlags,
                    static_cast<jint>(flags),
                    static_cast<jint>(mask));
                if (env->ExceptionCheck())
                {
                    env->ExceptionClear();
                    return *this;
                }
                skipFlagsApplied = true;
                if (next && !env->IsSameObject(next, builder))
                {
                    env->DeleteLocalRef(builder);
                    builder = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Builder &SetSkipScreenshot(bool skip)
            {
                constexpr uint32_t FLAG_SKIP_SCREENSHOT =
                    static_cast<uint32_t>(types::SurfaceControlFlags::eSkipScreenshot);
                return SetFlags(skip ? FLAG_SKIP_SCREENSHOT : 0u, FLAG_SKIP_SCREENSHOT);
            }

            jobject Build()
            {
                if (!builder || !builderClass)
                    return nullptr;

                jmethodID buildMethod = env->GetMethodID(
                    builderClass,
                    "build",
                    "()Landroid/view/SurfaceControl;");
                if (!buildMethod || env->ExceptionCheck())
                {
                    if (env->ExceptionCheck()) env->ExceptionClear();
                    return nullptr;
                }

                jobject sc = env->CallObjectMethod(builder, buildMethod);
                if (env->ExceptionCheck())
                {
                    env->ExceptionClear();
                    return nullptr;
                }
                return sc;
            }

            inline bool IsValid() const { return builder != nullptr; }
        };

        class Transaction
        {
        public:
            JNIEnv *env;
            jobject transaction;
            jclass  transactionClass;

            explicit Transaction(JNIEnv *e) : env(e), transaction(nullptr), transactionClass(nullptr)
            {
                jclass localCls = env->FindClass("android/view/SurfaceControl$Transaction");
                if (env->ExceptionCheck()) { env->ExceptionClear(); localCls = nullptr; }
                transactionClass = localCls;
                if (!transactionClass)
                    return;

                jmethodID ctor = env->GetMethodID(transactionClass, "<init>", "()V");
                if (!ctor || env->ExceptionCheck()) { env->ExceptionClear(); return; }
                transaction = env->NewObject(transactionClass, ctor);
                if (env->ExceptionCheck()) { env->ExceptionClear(); transaction = nullptr; }
            }

            ~Transaction()
            {
                if (env && transaction)
                    env->DeleteLocalRef(transaction);
                if (env && transactionClass)
                    env->DeleteLocalRef(transactionClass);
            }

            Transaction &SetAlpha(jobject surfaceControl, float alpha)
            {
                if (!transaction || !transactionClass || !surfaceControl)
                    return *this;

                jmethodID setAlpha = env->GetMethodID(
                    transactionClass,
                    "setAlpha",
                    "(Landroid/view/SurfaceControl;F)Landroid/view/SurfaceControl$Transaction;");
                if (!setAlpha || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(transaction, setAlpha, surfaceControl, alpha);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Transaction &SetLayer(jobject surfaceControl, int32_t z)
            {
                if (!transaction || !transactionClass || !surfaceControl)
                    return *this;

                jmethodID setLayer = env->GetMethodID(
                    transactionClass,
                    "setLayer",
                    "(Landroid/view/SurfaceControl;I)Landroid/view/SurfaceControl$Transaction;");
                if (!setLayer || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(transaction, setLayer, surfaceControl, z);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Transaction &Show(jobject surfaceControl)
            {
                if (!transaction || !transactionClass || !surfaceControl)
                    return *this;

                jmethodID show = env->GetMethodID(
                    transactionClass,
                    "show",
                    "(Landroid/view/SurfaceControl;)Landroid/view/SurfaceControl$Transaction;");
                if (!show || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(transaction, show, surfaceControl);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            Transaction &SetParent(jobject child, jobject newParent)
            {
                if (!transaction || !transactionClass || !child || !newParent)
                    return *this;

                jmethodID setParent = env->GetMethodID(
                    transactionClass,
                    "setParent",
                    "(Landroid/view/SurfaceControl;Landroid/view/SurfaceControl;)Landroid/view/SurfaceControl$Transaction;");
                if (!setParent || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(transaction, setParent, child, newParent);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            bool SetFlags(jobject surfaceControl, uint32_t flags, uint32_t mask)
            {
                if (!transaction || !transactionClass || !surfaceControl)
                    return false;

                jmethodID setFlags = env->GetMethodID(
                    transactionClass,
                    "setFlags",
                    "(Landroid/view/SurfaceControl;II)Landroid/view/SurfaceControl$Transaction;");
                if (!setFlags || env->ExceptionCheck())
                {
                    if (env->ExceptionCheck()) env->ExceptionClear();
                    return false;
                }

                jobject next = env->CallObjectMethod(
                    transaction,
                    setFlags,
                    surfaceControl,
                    static_cast<jint>(flags),
                    static_cast<jint>(mask));
                if (env->ExceptionCheck())
                {
                    env->ExceptionClear();
                    return false;
                }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return true;
            }

            bool SetSecure(jobject surfaceControl, bool secure)
            {
                if (!transaction || !transactionClass || !surfaceControl)
                    return false;

                jmethodID setSecure = env->GetMethodID(
                    transactionClass,
                    "setSecure",
                    "(Landroid/view/SurfaceControl;Z)Landroid/view/SurfaceControl$Transaction;");
                if (!setSecure || env->ExceptionCheck())
                {
                    if (env->ExceptionCheck()) env->ExceptionClear();
                    return false;
                }

                jobject next = env->CallObjectMethod(
                    transaction,
                    setSecure,
                    surfaceControl,
                    static_cast<jboolean>(secure ? JNI_TRUE : JNI_FALSE));
                if (env->ExceptionCheck())
                {
                    env->ExceptionClear();
                    return false;
                }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return true;
            }

            Transaction &Remove(jobject surfaceControl)
            {
                if (!transaction || !transactionClass || !surfaceControl)
                    return *this;

                jmethodID remove = env->GetMethodID(
                    transactionClass,
                    "remove",
                    "(Landroid/view/SurfaceControl;)Landroid/view/SurfaceControl$Transaction;");
                if (!remove || env->ExceptionCheck()) { env->ExceptionClear(); return *this; }

                jobject next = env->CallObjectMethod(transaction, remove, surfaceControl);
                if (env->ExceptionCheck()) { env->ExceptionClear(); return *this; }
                if (next && !env->IsSameObject(next, transaction))
                {
                    env->DeleteLocalRef(transaction);
                    transaction = next;
                }
                else if (next)
                {
                    env->DeleteLocalRef(next);
                }
                return *this;
            }

            void Apply()
            {
                if (!transaction || !transactionClass)
                    return;

                jmethodID apply = env->GetMethodID(transactionClass, "apply", "()V");
                if (apply)
                {
                    env->CallVoidMethod(transaction, apply);
                    if (env->ExceptionCheck()) env->ExceptionClear();
                }
                else if (env->ExceptionCheck())
                {
                    env->ExceptionClear();
                }
            }

            inline bool IsValid() const { return transaction != nullptr; }
        };

        static jobject GetParentSurfaceControl(JNIEnv *env, ANativeActivity *activity)
        {
            if (!env || !activity || !activity->clazz)
                return nullptr;

            jni::LocalRef activityCls(env, env->GetObjectClass(activity->clazz));
            if (!activityCls)
                return nullptr;

            jmethodID getWindow =
                env->GetMethodID(activityCls, "getWindow", "()Landroid/view/Window;");
            if (!getWindow || env->ExceptionCheck())
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return nullptr;
            }

            jni::LocalRef window(env, env->CallObjectMethod(activity->clazz, getWindow));
            if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
            if (!window)
                return nullptr;

            jni::LocalRef windowCls(env, env->GetObjectClass(window));
            jmethodID getDecorView =
                env->GetMethodID(windowCls, "getDecorView", "()Landroid/view/View;");
            if (!getDecorView || env->ExceptionCheck())
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return nullptr;
            }

            jni::LocalRef decorView(env, env->CallObjectMethod(window, getDecorView));
            if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
            if (!decorView)
                return nullptr;

            jni::LocalRef viewCls(env, env->GetObjectClass(decorView));
            jmethodID getViewRootImpl =
                env->GetMethodID(viewCls, "getViewRootImpl", "()Landroid/view/ViewRootImpl;");
            if (!getViewRootImpl || env->ExceptionCheck())
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return nullptr;
            }

            jni::LocalRef viewRootImpl(env, env->CallObjectMethod(decorView, getViewRootImpl));
            if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
            if (!viewRootImpl)
                return nullptr;

            jni::LocalRef viewRootImplCls(env, env->GetObjectClass(viewRootImpl));
            jmethodID getSurfaceControl =
                env->GetMethodID(viewRootImplCls, "getSurfaceControl", "()Landroid/view/SurfaceControl;");
            if (!getSurfaceControl || env->ExceptionCheck())
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return nullptr;
            }

            jobject parentSC = env->CallObjectMethod(viewRootImpl, getSurfaceControl);
            if (env->ExceptionCheck())
            {
                env->ExceptionClear();
                return nullptr;
            }
            return parentSC;
        }
    };

    class Surface
    {
    public:
        static jobject CreateFromSurfaceControl(JNIEnv *env, jobject surfaceControl)
        {
            if (!env || !surfaceControl)
                return nullptr;

            jni::LocalRef surfaceCls(env, env->FindClass("android/view/Surface"));
            if (!surfaceCls || env->ExceptionCheck())
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return nullptr;
            }

            jmethodID ctor =
                env->GetMethodID(surfaceCls, "<init>", "(Landroid/view/SurfaceControl;)V");
            if (!ctor || env->ExceptionCheck())
            {
                if (env->ExceptionCheck()) env->ExceptionClear();
                return nullptr;
            }

            jobject surf = env->NewObject(surfaceCls, ctor, surfaceControl);
            if (env->ExceptionCheck())
            {
                env->ExceptionClear();
                return nullptr;
            }
            return surf;
        }
    };
} // namespace android::anwcreator::detail::framework

namespace android::anwcreator::detail
{
    struct WindowContext
    {
        std::unique_ptr<jni::GlobalRef> surfaceControl;
        std::unique_ptr<jni::GlobalRef> surface;
        std::unique_ptr<jni::GlobalRef> parentSurfaceControl;
        ANativeWindow                  *nativeWindow = nullptr;
        int32_t                         width = 0;
        int32_t                         height = 0;
        bool                            skipScreenshot = false;
        bool                            skipFlagsApplied = false;

        ~WindowContext() { Release(); }

        void Release()
        {
            if (nativeWindow)
            {
                ANativeWindow_release(nativeWindow);
                nativeWindow = nullptr;
            }
            surface.reset();
            surfaceControl.reset();
            parentSurfaceControl.reset();
        }
    };
} // namespace android::anwcreator::detail

namespace android
{
    class ANwCreator
    {
    public:
        struct DisplayInfo
        {
            int32_t theta = 0;
            int32_t width = 0;
            int32_t height = 0;
            float   refreshRate = 60.0f;
        };

        struct CreateOptions
        {
            const char *name = "AImGui";
            int32_t     width = -1;
            int32_t     height = -1;
            bool        skipScreenshot = false;
        };

        static DisplayInfo GetDisplayInfo(ANativeActivity *activity)
        {
            DisplayInfo result{};
            if (!activity || !activity->vm || !activity->clazz)
                return result;

            anwcreator::detail::jni::JNIEnvironment jniEnv(activity->vm);
            if (!jniEnv.IsValid())
                return result;

            auto di = anwcreator::detail::framework::Display::GetDisplayInfo(jniEnv, activity);
            result.width       = di.width;
            result.height      = di.height;
            result.theta       = 90 * static_cast<int32_t>(di.rotation);
            result.refreshRate = di.refreshRate;
            return result;
        }

        static ANativeWindow *Create(ANativeActivity *activity)
        {
            CreateOptions options;
            return Create(activity, options);
        }

        static ANativeWindow *Create(ANativeActivity *activity,
                                     const CreateOptions &options)
        {
            if (!activity || !activity->vm || !activity->clazz)
                return nullptr;

            anwcreator::detail::jni::JNIEnvironment jniEnv(activity->vm);
            if (!jniEnv.IsValid())
                return nullptr;

            int32_t width  = options.width;
            int32_t height = options.height;
            if (width <= 0 || height <= 0)
            {
                auto di = anwcreator::detail::framework::Display::GetDisplayInfo(jniEnv, activity);
                width   = di.width;
                height  = di.height;
            }
            if (width <= 0 || height <= 0)
                return nullptr;

            jobject parentSC =
                anwcreator::detail::framework::SurfaceControl::GetParentSurfaceControl(jniEnv, activity);
            if (!parentSC)
                return nullptr;

            anwcreator::detail::framework::SurfaceControl::Builder builder(jniEnv);
            if (!builder.IsValid())
            {
                jniEnv->DeleteLocalRef(parentSC);
                return nullptr;
            }

            builder.SetName(options.name)
                .SetBufferSize(width, height)
                .SetSkipScreenshot(options.skipScreenshot)
                .SetParent(parentSC);

            jobject localSurfaceControl = builder.Build();
            if (!localSurfaceControl)
            {
                jniEnv->DeleteLocalRef(parentSC);
                return nullptr;
            }

            auto context             = std::make_unique<anwcreator::detail::WindowContext>();
            context->width           = width;
            context->height          = height;
            context->skipScreenshot  = options.skipScreenshot;
            context->surfaceControl  =
                std::make_unique<anwcreator::detail::jni::GlobalRef>(jniEnv, localSurfaceControl);
            context->parentSurfaceControl =
                std::make_unique<anwcreator::detail::jni::GlobalRef>(jniEnv, parentSC);

            bool txFlagsOk = builder.skipFlagsApplied;
            {
                anwcreator::detail::framework::SurfaceControl::Transaction transaction(jniEnv);
                if (transaction.IsValid())
                {
                    if (!txFlagsOk && options.skipScreenshot)
                    {
                        constexpr uint32_t kSkipFlag = static_cast<uint32_t>(
                            anwcreator::detail::types::SurfaceControlFlags::eSkipScreenshot);
                        txFlagsOk = transaction.SetFlags(
                            context->surfaceControl->get(), kSkipFlag, kSkipFlag);
                        if (!txFlagsOk)
                            txFlagsOk = transaction.SetSecure(context->surfaceControl->get(), true);
                    }
                    else if (!options.skipScreenshot && !txFlagsOk)
                    {
                        txFlagsOk = transaction.SetSecure(context->surfaceControl->get(), false);
                    }

                    transaction.SetAlpha(context->surfaceControl->get(), 1.0f)
                        .SetLayer(context->surfaceControl->get(), 0x7FFFFFFE)
                        .Show(context->surfaceControl->get())
                        .Apply();
                }
            }
            context->skipFlagsApplied = txFlagsOk;

            jobject localSurface = anwcreator::detail::framework::Surface::CreateFromSurfaceControl(
                jniEnv, context->surfaceControl->get());
            if (!localSurface)
            {
                jniEnv->DeleteLocalRef(localSurfaceControl);
                jniEnv->DeleteLocalRef(parentSC);
                return nullptr;
            }

            context->surface =
                std::make_unique<anwcreator::detail::jni::GlobalRef>(jniEnv, localSurface);
            context->nativeWindow = ANativeWindow_fromSurface(jniEnv, context->surface->get());
            if (!context->nativeWindow)
            {
                jniEnv->DeleteLocalRef(localSurface);
                jniEnv->DeleteLocalRef(localSurfaceControl);
                jniEnv->DeleteLocalRef(parentSC);
                return nullptr;
            }

            ANativeWindow *result = context->nativeWindow;
            m_windowContexts.emplace(result, std::move(context));

            jniEnv->DeleteLocalRef(localSurface);
            jniEnv->DeleteLocalRef(localSurfaceControl);
            jniEnv->DeleteLocalRef(parentSC);

            return result;
        }

        static void Destroy(ANativeActivity *activity, ANativeWindow *nativeWindow)
        {
            if (!nativeWindow)
                return;

            auto it = m_windowContexts.find(nativeWindow);
            if (it == m_windowContexts.end())
            {
                ANativeWindow_release(nativeWindow);
                return;
            }

            auto &context = it->second;
            if (activity && activity->vm && context->surfaceControl && context->surfaceControl->IsValid())
            {
                anwcreator::detail::jni::JNIEnvironment jniEnv(activity->vm);
                if (jniEnv.IsValid())
                {
                    anwcreator::detail::framework::SurfaceControl::Transaction transaction(jniEnv);
                    if (transaction.IsValid())
                        transaction.Remove(context->surfaceControl->get()).Apply();
                }
            }

            context->Release();
            m_windowContexts.erase(it);
        }

        static bool IsSkipScreenshotApplied(ANativeWindow *nativeWindow)
        {
            if (!nativeWindow)
                return false;
            auto it = m_windowContexts.find(nativeWindow);
            if (it == m_windowContexts.end())
                return false;
            return it->second->skipScreenshot && it->second->skipFlagsApplied;
        }

        static void EnsureVisible(ANativeActivity *activity, ANativeWindow *nativeWindow)
        {
            if (!activity || !activity->vm || !nativeWindow)
                return;

            auto it = m_windowContexts.find(nativeWindow);
            if (it == m_windowContexts.end())
                return;

            auto &context = it->second;
            if (!context || !context->surfaceControl || !context->surfaceControl->IsValid())
                return;

            anwcreator::detail::jni::JNIEnvironment jniEnv(activity->vm);
            if (!jniEnv.IsValid())
                return;

            jobject currentParent =
                anwcreator::detail::framework::SurfaceControl::GetParentSurfaceControl(jniEnv, activity);

            bool needReparent = false;
            if (currentParent && context->parentSurfaceControl && context->parentSurfaceControl->IsValid())
            {
                if (!jniEnv->IsSameObject(currentParent, context->parentSurfaceControl->get()))
                    needReparent = true;
            }
            else if (currentParent && !context->parentSurfaceControl)
            {
                needReparent = true;
            }

            if (needReparent && currentParent)
            {
                anwcreator::detail::framework::SurfaceControl::Transaction transaction(jniEnv);
                if (transaction.IsValid())
                {
                    transaction.SetParent(context->surfaceControl->get(), currentParent);
                    context->parentSurfaceControl =
                        std::make_unique<anwcreator::detail::jni::GlobalRef>(jniEnv, currentParent);

                    transaction
                        .SetAlpha(context->surfaceControl->get(), 1.0f)
                        .SetLayer(context->surfaceControl->get(), 0x7FFFFFFE)
                        .Show(context->surfaceControl->get())
                        .Apply();
                }
            }

            if (currentParent)
                jniEnv->DeleteLocalRef(currentParent);
        }

    private:
        inline static std::unordered_map<ANativeWindow *,
            std::unique_ptr<anwcreator::detail::WindowContext>> m_windowContexts;
    };
} // namespace android
