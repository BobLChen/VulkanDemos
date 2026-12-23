#include "Launch.h"
#include "Engine.h"
#include "Application/Android/AndroidWindow.h"
#include "Demo/FrameCapture.h"
#include "GenericPlatform/GenericPlatformTime.h"
#include "Vulkan/VulkanSwapChain.h"

#include <android/log.h>
#include <cmath>
#include <jni.h>
#include <mutex>
#include <unistd.h>

extern double g_LastTime;
extern double g_CurrTime;

#define DEMO(number, name) extern std::shared_ptr<AppModuleBase> CreateDemo##number(const std::vector<std::string>&);
#include "DemoRegistry.inc"
#undef DEMO

namespace
{
    // NativeActivity can start another thread before the previous onDestroy.
    // The process-wide engine belongs exclusively to the current window.
    std::mutex engineMutex;

    struct Session
    {
        std::unique_lock<std::mutex> owner{engineMutex, std::defer_lock};
        int sample = 0;
        int frames = 0;
        int run = 0;
        bool exercise = false;
        bool focused = false;
        bool resumed = false;
        bool ready = false;
        bool finishing = false;
        float distance = 0;
        uint32 presented = 0;

        bool Starting(android_app* app) const { return app->window && !ready && !finishing && resumed; }
        bool Drawing() const { return ready && resumed && focused && !finishing; }
    };

    bool ReadOptions(android_app* app, Session& state)
    {
        JNIEnv* env = nullptr;
        JavaVM* vm = app->activity->vm;
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK) {
            return false;
        }
        jobject activity = app->activity->clazz;
        jclass type = env->GetObjectClass(activity);
        auto number = [&](const char* field) {
            return env->GetIntField(activity, env->GetFieldID(type, field, "I"));
        };
        state.sample = number("sample");
#if MONKEY_DEBUG
        state.frames = number("frames");
        state.run = number("run");
        state.exercise = number("exercise") != 0;
#endif
        const bool valid = !env->ExceptionCheck();
        if (!valid) {
            env->ExceptionDescribe();
            env->ExceptionClear();
        }
        env->DeleteLocalRef(type);
        vm->DetachCurrentThread();
        return valid;
    }

    void Stop(Session& state, int code = -1)
    {
        if (!state.owner.owns_lock()) return;
        if (state.ready) {
            state.presented = g_GameEngine->GetVulkanRHI()->GetSwapChain()->GetPresentCount();
            EngineExit();
            state.ready = false;
        }
        if (code >= 0) {
            android_demo::Log(ANDROID_LOG_INFO, "END run=%d sample=%d frames=%u status=%d",
                              state.run, state.sample, state.presented, code);
        }
        android_demo::SetTrace(nullptr);
        g_AndroidApp = nullptr;
        state.owner.unlock();
    }

    void Finish(android_app* app, int code)
    {
        auto& state = *static_cast<Session*>(app->userData);
        if (state.finishing) return;
        state.finishing = true;
        Stop(state, code);
        ANativeActivity_finish(app->activity);
    }

    void Start(android_app* app, Session& state)
    {
        // Pump lifecycle commands while the last activity releases its window.
        if (!state.owner.try_lock()) return;
        g_AndroidApp = app;
#if MONKEY_DEBUG
        if (state.frames > 0) {
            const std::string dir = app->activity->internalDataPath;
            android_demo::SetTrace((dir + "/validation.log").c_str());
        }
#endif
        android_demo::Log(ANDROID_LOG_INFO, "BEGIN run=%d sample=%d pid=%d", state.run, state.sample, getpid());
        std::vector<std::string> args = {"VulkanDemos"};
        if (state.frames > 0) args.emplace_back("--verify");
        if (state.exercise) {
            args.emplace_back("--exercise");
        }
        g_GameEngine = std::make_shared<Engine>();
        g_AppModule = CreateAppMode(args);
        if (!g_AppModule || EnginePreInit(args) || EngineInit()) {
            g_AppModule.reset();
            g_GameEngine.reset();
            Finish(app, 2);
            return;
        }
        state.ready = true;
        g_LastTime = GenericPlatformTime::Seconds();
        g_CurrTime = 0.0;
        android_demo::Log(ANDROID_LOG_INFO, "READY sample=%d size=%dx%d device=%s",
            state.sample, g_AppModule->GetWidth(), g_AppModule->GetHeight(),
            g_GameEngine->GetVulkanRHI()->GetDevice()->GetDeviceProperties().deviceName);
    }

    void Command(android_app* app, int32_t command)
    {
        auto& state = *static_cast<Session*>(app->userData);
        switch (command) {
        case APP_CMD_TERM_WINDOW:
            Stop(state);
            break;
        case APP_CMD_RESUME:
            state.resumed = true;
            break;
        case APP_CMD_PAUSE:
            state.resumed = false;
            break;
        case APP_CMD_GAINED_FOCUS:
            state.focused = true;
            break;
        case APP_CMD_LOST_FOCUS:
            state.focused = false;
            if (state.ready) {
                g_GameEngine->GetApplication()->OnMouseUp(MouseType::MOUSE_BUTTON_LEFT, Vector2(0, 0));
            }
            break;
        }
        if (state.Drawing()) {
            g_LastTime = GenericPlatformTime::Seconds();
        }
    }

    int32_t Input(android_app* app, AInputEvent* event)
    {
        auto& state = *static_cast<Session*>(app->userData);
        if (!state.ready || AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) {
            return 0;
        }
        auto application = g_GameEngine->GetApplication();
        const int action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
        const float sx = float(g_AppModule->GetWidth()) / std::max(1, ANativeWindow_getWidth(app->window));
        const float sy = float(g_AppModule->GetHeight()) / std::max(1, ANativeWindow_getHeight(app->window));
        Vector2 pos(AMotionEvent_getX(event, 0) * sx, AMotionEvent_getY(event, 0) * sy);
        if (action == AMOTION_EVENT_ACTION_DOWN) {
            application->OnMouseDown(MouseType::MOUSE_BUTTON_LEFT, pos);
        } else if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL ||
                   action == AMOTION_EVENT_ACTION_POINTER_UP) {
            application->OnMouseUp(MouseType::MOUSE_BUTTON_LEFT, pos);
            state.distance = 0;
        } else if (AMotionEvent_getPointerCount(event) >= 2) {
            const float dx = AMotionEvent_getX(event, 1) * sx - pos.x;
            const float dy = AMotionEvent_getY(event, 1) * sy - pos.y;
            const float distance = std::sqrt(dx * dx + dy * dy);
            application->OnMouseUp(MouseType::MOUSE_BUTTON_LEFT, pos);
            if (state.distance > 0) {
                application->OnMouseWheel((distance - state.distance) / 48.0f, pos);
            }
            state.distance = distance;
        } else if (action == AMOTION_EVENT_ACTION_MOVE) {
            application->OnMouseMove(pos);
        }
        return 1;
    }
}

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& args)
{
    const auto& state = *static_cast<Session*>(g_AndroidApp->userData);
    switch (state.sample) {
#define DEMO(number, name) case number: return CreateDemo##number(args);
#include "DemoRegistry.inc"
#undef DEMO
    default: return nullptr;
    }
}

void android_main(android_app* app)
{
    Session state;
    app->userData = &state;
    app->onAppCmd = Command;
    app->onInputEvent = Input;
    if (!ReadOptions(app, state)) {
        Finish(app, 1);
    }
    while (!app->destroyRequested) {
        android_poll_source* source = nullptr;
        const int timeout = state.Drawing() ? 0 : (state.Starting(app) ? 10 : -1);
        const int id = ALooper_pollOnce(timeout, nullptr, nullptr, reinterpret_cast<void**>(&source));
        if (id >= 0 && source) {
            source->process(app, source);
        }
        if (app->destroyRequested) break;
        if (state.Starting(app)) Start(app, state);
        if (!state.Drawing()) {
            continue;
        }

        auto swap = g_GameEngine->GetVulkanRHI()->GetSwapChain();
        if (state.frames > 0 && swap->GetPresentCount() + 1 == static_cast<uint32>(state.frames)) {
            vk_demo::FrameCapture::Request(std::string(app->activity->internalDataPath) + "/frame.png");
        }
        EngineLoop();
        const uint32 presented = swap->GetPresentCount();
        swap.reset();
        if (g_GameEngine->IsRequestingExit()) {
            Finish(app, 3);
        } else if (state.frames > 0 && presented >= static_cast<uint32>(state.frames)) {
            Finish(app, 0);
        }
    }

    Stop(state);
    app->userData = nullptr;
}
