#include "Configuration/Platform.h"
#include "GenericPlatform/GenericPlatformTime.h"

#include "Engine.h"
#include "Vulkan/VulkanSwapChain.h"
#include <cstdio>
#include <cstdlib>
#include "Launch.h"
#include "Demo/FrameCapture.h"
#include "Demo/FileManager.h"

#include <string>
#include <vector>
#include <chrono>

enum LaunchErrorType
{
    OK = 0,
    FailedCreateAppModule = 1,
    FailedPreInitAppModule = 2,
    FailedInitAppModule = 3,
};

std::shared_ptr<Engine> g_GameEngine;
std::shared_ptr<AppModuleBase> g_AppModule;

double g_LastTime = 0.0;
double g_CurrTime = 0.0;

int32 EnginePreInit(const std::vector<std::string>& cmdLine)
{
    int32 width  = g_AppModule->GetWidth();
    int32 height = g_AppModule->GetHeight();
    const char* title = g_AppModule->GetTitle().c_str();

    for (const char* extension : g_AppModule->instanceExtensions)
    {
        g_GameEngine->AddAppInstanceExtensions(extension);
    }

    for (const char* extension : g_AppModule->deviceExtensions)
    {
        g_GameEngine->AddAppDeviceExtensions(extension);
    }

    g_GameEngine->SetPhysicalDeviceFeatures(g_AppModule->physicalDeviceFeatures, g_AppModule->vulkanProfile);

    int32 errorLevel = g_GameEngine->PreInit(cmdLine, width, height, title);
    if (errorLevel)
    {
        return errorLevel;
    }

    int32 realWidth  = g_GameEngine->GetApplication()->GetPlatformWindow()->GetWidth();
    int32 realHeight = g_GameEngine->GetApplication()->GetPlatformWindow()->GetHeight();

    g_AppModule->SetSize(realWidth, realHeight);

    if (!g_AppModule->PreInit())
    {
        return FailedPreInitAppModule;
    }

    return errorLevel;
}

int32 EngineInit()
{
    int32 errorLevel = g_GameEngine->Init();
    if (errorLevel)
    {
        return errorLevel;
    }

    if (!g_AppModule->Init())
    {
        // A failed modern Init() already released its partially built lesson.
        // The engine still owns the swapchain views and native window.
        if (g_AppModule->vulkanProfile) {
            g_AppModule.reset();
            g_GameEngine->Exist();
        }
        return FailedInitAppModule;
    }

    return errorLevel;
}

void EngineLoop()
{
    double nowT  = GenericPlatformTime::Seconds();
    double delta = nowT - g_LastTime;

    g_AppModule->Loop((float)g_CurrTime, (float)delta);

    // reset between module and engine
    InputManager::Reset();

    g_GameEngine->Tick((float)g_CurrTime, (float)delta);

    g_LastTime = nowT;
    g_CurrTime = g_CurrTime + delta;
}

void EngineExit()
{
    // Resources referenced by queued work must outlive the last present.
    VERIFYVULKANRESULT(vkDeviceWaitIdle(g_GameEngine->GetDeviceHandle()));
    g_AppModule->Exist();
    g_AppModule = nullptr;

    g_GameEngine->Exist();
    g_GameEngine = nullptr;
}

int32 GuardedMain(const std::vector<std::string>& cmdLine)
{
    uint32 frameLimit = 0;
    bool hidden = false;
    std::string capture;
    for (const std::string& arg : cmdLine)
    {
        if (arg.compare(0, 9, "--frames=") == 0)
        {
            const std::string count = arg.substr(9);
            if (count.empty() || count.size() > 9 || count.find_first_not_of("0123456789") != std::string::npos) {
                return 4;
            }
            frameLimit = static_cast<uint32>(std::strtoul(count.c_str(), nullptr, 10));
            if (!frameLimit) {
                return 4;
            }
        }
        if (arg.compare(0, 10, "--capture=") == 0) {
            capture = arg.substr(10);
            if (capture.size() <= 4 || capture.size() > 128 || capture.substr(capture.size() - 4) != ".png" ||
                capture.substr(0, capture.size() - 4).find_first_not_of(
                    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos) {
                return 4;
            }
        }
        if (arg.compare(0, 14, "--shader-root=") == 0 && arg.size() > 14) {
            FileManager::SetShaderRoot(arg.substr(14));
        }
        hidden |= arg == "--hidden";
    }
    if ((hidden || !capture.empty()) && !frameLimit) {
        return 4;
    }
    g_GameEngine = std::make_shared<Engine>();

    g_AppModule = CreateAppMode(cmdLine);
    if (!g_AppModule)
    {
        return FailedCreateAppModule;
    }

    int32 errorLevel = EnginePreInit(cmdLine);
    if (errorLevel)
    {
        return errorLevel;
    }

    errorLevel = EngineInit();
    if (errorLevel)
    {
        return errorLevel;
    }

    g_LastTime = GenericPlatformTime::Seconds();
    uint32 iterations = 0;
    while (!g_GameEngine->IsRequestingExit() && (!frameLimit || iterations < frameLimit))
    {
        if (!capture.empty() && iterations + 1 == frameLimit) {
            vk_demo::FrameCapture::Request(capture);
        }
        EngineLoop();
        ++iterations;
    }

    const uint32 presented = g_GameEngine->GetVulkanRHI()->GetSwapChain()->GetPresentCount();
    EngineExit();
    if (frameLimit) {
        std::fprintf(stderr, "[Demo] presented=%u\n", presented);
        if (presented < frameLimit) {
            return 5;
        }
    }
    return errorLevel;
}
