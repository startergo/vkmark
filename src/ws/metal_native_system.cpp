/*
 * Copyright © 2025
 *
 * macOS Metal Window System for vkmark
 * Uses VK_EXT_metal_surface for MoltenVK on macOS
 */

// Enable Metal surface extension before including Vulkan headers
#define VK_USE_PLATFORM_METAL_EXT 1

#include "metal_native_system.h"

#include "vulkan_state.h"
#include "log.h"

#include <stdexcept>

// Include vulkan_metal.h for Metal surface extension
#include <vulkan/vulkan_metal.h>

#ifdef __OBJC__
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>

@interface VulkanView : NSView
@property (nonatomic, strong) CAMetalLayer *metalLayer;
@end

@implementation VulkanView
- (instancetype)initWithFrame:(NSRect)frameRect {
    self = [super initWithFrame:frameRect];
    if (self) {
        self.wantsLayer = YES;
        self.metalLayer = [CAMetalLayer layer];
        self.layer = self.metalLayer;
    }
    return self;
}
@end

#else
typedef void* NSWindow;
typedef void* NSView;
typedef void* CAMetalLayer;
#endif

MetalNativeSystem::MetalNativeSystem(int width, int height)
    : requested_width(width),
      requested_height(height),
      vk_extent{static_cast<uint32_t>(width), static_cast<uint32_t>(height)},
      window(nullptr),
      view(nullptr),
      should_close_flag(false)
{
    create_native_window();
}

MetalNativeSystem::~MetalNativeSystem()
{
#ifdef __OBJC__
    if (window) {
        NSWindow* win = (NSWindow*)window;
        [win close];
        window = nullptr;
        view = nullptr;
    }
#endif
}

VulkanWSI::Extensions MetalNativeSystem::required_extensions()
{
    return {{VK_KHR_SURFACE_EXTENSION_NAME,
             VK_EXT_METAL_SURFACE_EXTENSION_NAME},
            {}};
}

void MetalNativeSystem::create_native_window()
{
#ifdef __OBJC__
    // Initialize NSApplication if needed
    [NSApplication sharedApplication];

    NSRect frame = NSMakeRect(0, 0, requested_width, requested_height);
    NSUInteger styleMask = NSWindowStyleMaskTitled |
                          NSWindowStyleMaskClosable |
                          NSWindowStyleMaskMiniaturizable;

    window = [[NSWindow alloc] initWithContentRect:frame
                                          styleMask:styleMask
                                            backing:NSBackingStoreBuffered
                                              defer:NO];

    NSString* title = [NSString stringWithFormat:@"vkmark %s - MoltenVK Benchmark", VKMARK_VERSION_STR];
    [window setTitle:title];
    [window center];

    // Disable resizing
    [window setStyleMask:[window styleMask] & ~NSWindowStyleMaskResizable];

    VulkanView* vulkanView = [[VulkanView alloc] initWithFrame:frame];
    [window setContentView:vulkanView];
    view = vulkanView;

    [window makeKeyAndOrderFront:nil];

    Log::info("MetalNativeSystem: Created macOS window %dx%d\n",
              requested_width, requested_height);
#else
    throw std::runtime_error("MetalNativeSystem requires Objective-C++ compilation");
#endif
}

uint32_t MetalNativeSystem::get_presentation_queue_family_index(vk::PhysicalDevice const& pd)
{
    // On macOS with MoltenVK, any graphics queue supports presentation
    auto const queue_families = pd.getQueueFamilyProperties();

    for (auto i = 0u; i < queue_families.size(); ++i)
    {
        if (queue_families[i].queueCount > 0 &&
            (queue_families[i].queueFlags & vk::QueueFlagBits::eGraphics))
        {
            return i;
        }
    }

    return invalid_queue_family_index;
}

bool MetalNativeSystem::should_quit()
{
#ifdef __OBJC__
    @autoreleasepool {
        NSEvent* event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                            untilDate:[NSDate distantPast]
                                               inMode:NSDefaultRunLoopMode
                                              dequeue:YES];
        if (event) {
            [NSApp sendEvent:event];

            // Check for window close or Cmd+Q
            if (event.type == NSEventTypeApplicationDefined ||
                ([event type] == NSEventTypeKeyDown && [event keyCode] == 12)) { // Q key
                should_close_flag = true;
            }
        }
    }
#endif
    return should_close_flag;
}

vk::Extent2D MetalNativeSystem::get_vk_extent()
{
    return vk_extent;
}

ManagedResource<vk::SurfaceKHR> MetalNativeSystem::create_vk_surface(VulkanState& vulkan)
{
#ifdef __OBJC__
    if (!view) {
        throw std::runtime_error("MetalNativeSystem: No view available");
    }

    NSView* nsView = (NSView*)view;
    CAMetalLayer* metalLayer = (CAMetalLayer*)[(NSView*)nsView layer];

    VkMetalSurfaceCreateInfoEXT surfaceInfo = {
        .sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT,
        .pNext = nullptr,
        .flags = 0,
        .pLayer = metalLayer
    };

    VkSurfaceKHR surface;
    VkResult result = vkCreateMetalSurfaceEXT(
        static_cast<VkInstance>(vulkan.instance()),
        &surfaceInfo,
        nullptr,
        &surface
    );

    if (result != VK_SUCCESS) {
        throw std::runtime_error("MetalNativeSystem: Failed to create Metal surface");
    }

    Log::info("MetalNativeSystem: Created Metal surface\n");

    return ManagedResource<vk::SurfaceKHR>{
        vk::SurfaceKHR(surface),
        [&vulkan](vk::SurfaceKHR& s) { vulkan.instance().destroySurfaceKHR(s); }};
#else
    throw std::runtime_error("MetalNativeSystem requires Objective-C++ compilation");
#endif
}
