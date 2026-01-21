/*
 * Copyright © 2025
 *
 * macOS Metal Window System for vkmark
 * Uses VK_EXT_metal_surface for MoltenVK on macOS
 */

#pragma once

#include "native_system.h"
#include "managed_resource.h"

#include <vulkan/vulkan.hpp>
#include <cstdint>

#ifdef __OBJC__
#import <QuartzCore/CAMetalLayer.h>
#import <AppKit/AppKit.h>
#else
typedef void* NSWindow;
typedef void* NSView;
#endif

class VulkanState;

class MetalNativeSystem : public NativeSystem
{
public:
    MetalNativeSystem(int width, int height);
    ~MetalNativeSystem() override;

    VulkanWSI::Extensions required_extensions() override;
    uint32_t get_presentation_queue_family_index(vk::PhysicalDevice const& pd) override;
    bool should_quit() override;
    vk::Extent2D get_vk_extent() override;
    ManagedResource<vk::SurfaceKHR> create_vk_surface(VulkanState& vulkan) override;

private:
    void create_native_window();

    int requested_width;
    int requested_height;
    vk::Extent2D vk_extent;
    NSWindow* window;
    NSView* view;
    bool should_close_flag;
};
