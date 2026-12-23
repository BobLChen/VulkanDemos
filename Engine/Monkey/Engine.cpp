#include "Engine.h"
#include <algorithm>

#include "Application/Application.h"
#include "GenericPlatform/GenericPlatformTime.h"

#include "Vulkan/VulkanDevice.h"

Engine* Engine::g_Instance = nullptr;

Engine::Engine()
    : m_VulkanRHI(nullptr)
    , m_IsRequestingExit(false)
    , m_PhysicalDeviceFeatures2(nullptr)
{
    Engine::g_Instance = this;
}

Engine::~Engine()
{
    Engine::g_Instance = nullptr;
}

std::shared_ptr<VulkanRHI> Engine::GetVulkanRHI()
{
    return m_VulkanRHI;
}

std::shared_ptr<VulkanDevice> Engine::GetVulkanDevice()
{
    return m_VulkanRHI->GetDevice();
}

VkDevice Engine::GetDeviceHandle()
{
    return m_VulkanRHI->GetDevice()->GetInstanceHandle();
}

std::shared_ptr<Application> Engine::GetApplication()
{
    return m_Application;
}

std::shared_ptr<GenericApplication> Engine::GetPlatformApplication()
{
    return m_Application->GetPlatformApplication();
}

std::shared_ptr<GenericWindow> Engine::GetPlatformWindow()
{
    return m_Application->GetPlatformWindow();
}

int32 Engine::PreInit(const std::vector<std::string>& cmdLine, int32 width, int32 height, const char* title)
{
    m_AppTitle = title;

    m_Application = std::make_shared<Application>();
    m_Application->Init(this);
    const bool show = std::find(cmdLine.begin(), cmdLine.end(), "--hidden") == cmdLine.end();
    m_Application->MakeWindow(width, height, title, show);

    m_VulkanRHI = std::make_shared<VulkanRHI>();

    for (int32 i = 0; i < m_AppInstanceExtensions.size(); ++i)
    {
        m_VulkanRHI->AddAppInstanceExtensions(m_AppInstanceExtensions[i]);
    }

    for (int32 i = 0; i < m_AppDeviceExtensions.size(); ++i)
    {
        m_VulkanRHI->AddAppDeviceExtensions(m_AppDeviceExtensions[i]);
    }

    m_VulkanRHI->SetPhysicalDeviceFeatures(m_PhysicalDeviceFeatures2, m_Profile);

    m_VulkanRHI->Init(std::find(cmdLine.begin(), cmdLine.end(), "--gpu-assisted") != cmdLine.end());
    if (!m_VulkanRHI->GetSwapChain()) {
        Exist();
        return 2;
    }

    ParseAppPath(cmdLine);

    InputManager::Init();
    GenericPlatformTime::InitTiming();

    return 0;
}

void Engine::ParseAppPath(const std::vector<std::string>& cmdLine)
{
    if (cmdLine.size() > 0)
    {
        std::string exePath = cmdLine[0];
        const size_t separator = exePath.find_last_of("/\\");
        m_AppPath = separator == std::string::npos ? "" : exePath.substr(0, separator + 1);
        std::replace(m_AppPath.begin(), m_AppPath.end(), '\\', '/');
    }

    MLOG("AssetsPath:%s", m_AppPath.c_str());
}

const std::string& Engine::GetAppPath() const
{
    return m_AppPath;
}

int32 Engine::Init()
{
    m_VulkanRHI->PostInit();
    return 0;
}

void Engine::Exist()
{
    m_VulkanRHI->Shutdown();
    m_VulkanRHI = nullptr;

    m_Application->Shutdown(true);
}

void Engine::Tick(float time, float delta)
{
    m_Application->Tick(time, delta);
}

void Engine::PumpMessage()
{
    m_Application->PumpMessages();
}

bool Engine::IsRequestingExit()
{
    return m_IsRequestingExit;
}

void Engine::RequestExit(bool value)
{
    if (m_IsRequestingExit == value)
    {
        return;
    }
    m_IsRequestingExit = value;
}

Engine* Engine::Get()
{
    return g_Instance;
}
