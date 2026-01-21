/*
 * Copyright © 2025
 *
 * macOS Metal Window System Plugin for vkmark
 */

#include "window_system_plugin.h"
#include "metal_native_system.h"
#include "swapchain_window_system.h"
#include "window_system_priority.h"

// VK_EXT_METAL_SURFACE_EXTENSION_NAME may not be defined in older headers
#ifndef VK_EXT_METAL_SURFACE_EXTENSION_NAME
#define VK_EXT_METAL_SURFACE_EXTENSION_NAME "VK_EXT_metal_surface"
#endif

#include "log.h"
#include "options.h"

namespace
{

std::string const fullscreen_opt{"fullscreen"};

bool get_fullscreen_option(Options const& options)
{
    auto iter = std::find_if(
        options.window_system_options.begin(),
        options.window_system_options.end(),
        [] (auto opt) { return opt.name == fullscreen_opt; });
    return iter != options.window_system_options.end() &&
           iter->value == "true";
}

}

void vkmark_window_system_load_options(Options& options)
{
    options.add_window_system_help(
        "Metal window system options (pass in --winsys-options)\n"
        "  fullscreen=true              Run fullscreen (default: false)\n"
        );
}

int vkmark_window_system_probe(Options const& options)
{
    auto const app_info = vk::ApplicationInfo{}
        .setPApplicationName("vkmark")
#ifdef VK_MAKE_API_VERSION
        .setApiVersion(VK_MAKE_API_VERSION(0, 1, 0, 0));
#else
        .setApiVersion(VK_MAKE_VERSION(1, 0, 0));
#endif

    auto const exts = std::array<char const*, 2>{
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_EXT_METAL_SURFACE_EXTENSION_NAME,
        };

    auto const create_info = vk::InstanceCreateInfo{}
        .setPApplicationInfo(&app_info)
        .setEnabledExtensionCount(exts.size())
        .setPpEnabledExtensionNames(exts.data());

    try
    {
        auto vk_instance = ManagedResource<vk::Instance>{
            vk::createInstance(create_info),
            [] (auto& i) { i.destroy(); }};
        auto physical_devices = vk_instance.raw.enumeratePhysicalDevices();
        auto physical_device = options.use_device_with_uuid ?
            std::find_if(
                physical_devices.begin(), physical_devices.end(),
                [&options] (auto pd) {
                    return static_cast<DeviceUUID>(pd.getProperties().pipelineCacheUUID) ==
                        options.use_device_with_uuid; }) :
            physical_devices.begin();

        if (physical_device != physical_devices.end())
        {
            return VKMARK_WINDOW_SYSTEM_PROBE_OK + VKMARK_METAL_WINDOW_SYSTEM_PRIORITY;
        }
    }
    catch (...)
    {
    }

    return VKMARK_WINDOW_SYSTEM_PROBE_BAD;
}

std::unique_ptr<WindowSystem> vkmark_window_system_create(Options const& options)
{
    int width = 800;
    int height = 600;

    for (auto const& opt : options.window_system_options)
    {
        if (opt.name == "size")
        {
            try
            {
                size_t x_pos = opt.value.find('x');
                if (x_pos != std::string::npos)
                {
                    width = std::stoi(opt.value.substr(0, x_pos));
                    height = std::stoi(opt.value.substr(x_pos + 1));
                }
            }
            catch (...)
            {
                throw std::runtime_error{"Invalid value for winsys option 'size'"};
            }
        }
        else if (opt.name != fullscreen_opt)
        {
            Log::info("MetalWindowSystemPlugin: Ignoring unknown window system option '%s'\n",
                      opt.name.c_str());
        }
    }

    bool fullscreen = get_fullscreen_option(options);
    if (fullscreen)
    {
        width = -1;
        height = -1;
    }

    return std::make_unique<SwapchainWindowSystem>(
        std::make_unique<MetalNativeSystem>(width, height),
        options.present_mode,
        options.pixel_format);
}
