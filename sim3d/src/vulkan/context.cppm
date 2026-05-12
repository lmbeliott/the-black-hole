//
// Created by Victor  on 07/05/2026.
//

module;
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#include <vma/vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>

export module vulkan.context;


export struct Queue {
    vk::Queue queue;
    unsigned int queueFamilyIndex = 0;
};

struct DeviceAndQueue {
    vk::Device device;
    Queue queue;
};


export struct ContextCreateInfo {
    vk::ApplicationInfo applicationInfo;
    std::vector<const char *> instanceExtensions;
    std::vector<const char *> deviceExtensions;
    bool enableValidationLayers;
};

bool needPortabilityExtension(const std::vector<vk::ExtensionProperties> &extensions) {
    return std::ranges::any_of(
        extensions,
        [](const vk::ExtensionProperties &ext) {
            return std::string_view(ext.extensionName) ==
                   VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
        });
}


bool supportsExtensions(vk::PhysicalDevice gpu, const std::vector<const char *> &required) {
    auto available = gpu.enumerateDeviceExtensionProperties();

    for (const char *req: required) {
        bool found = std::ranges::any_of(available, [req](const vk::ExtensionProperties &ext) {
            return std::strcmp(ext.extensionName, req) == 0;
        });
        if (!found) return false;
    }
    return true;
}


vk::Instance createInstance(const ContextCreateInfo &info) {
    auto availableExtensions = vk::enumerateInstanceExtensionProperties();
    auto extensions = info.instanceExtensions;


    vk::InstanceCreateInfo instanceCI;

    if (needPortabilityExtension(availableExtensions)) {
        extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
        instanceCI.flags |= vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR;
    }
    instanceCI.setPApplicationInfo(&info.applicationInfo).
            setEnabledExtensionCount(extensions.size()).setPEnabledExtensionNames(
                extensions);

    if (info.enableValidationLayers) {
        const char *layers[] = {"VK_LAYER_KHRONOS_validation"};
        instanceCI.setEnabledLayerCount(1);
        instanceCI.setPpEnabledLayerNames(layers);
    } else {
        instanceCI.setEnabledLayerCount(0);
    }

    return vk::createInstance(instanceCI);
};


vk::PhysicalDevice selectPhysicalDevice(const vk::Instance instance, const ContextCreateInfo &info) {
    auto devices = instance.enumeratePhysicalDevices();


    std::vector<const char *> deviceExtensions = info.deviceExtensions;

    std::vector<vk::PhysicalDevice> candidates;
    for (auto &gpu: devices) {
        if (!supportsExtensions(gpu, deviceExtensions)) continue;
        candidates.push_back(gpu);
    }

    if (candidates.empty()) throw std::runtime_error("No suitable GPU found");

    std::ranges::sort(candidates, [](vk::PhysicalDevice a, vk::PhysicalDevice b) {
        auto score = [](vk::PhysicalDeviceType t) {
            switch (t) {
                case vk::PhysicalDeviceType::eDiscreteGpu: return 0;
                case vk::PhysicalDeviceType::eIntegratedGpu: return 1;
                default: return 2;
            }
        };
        return score(a.getProperties2().properties.deviceType) < score(b.getProperties2().properties.deviceType);
    });

    return candidates.front();
}


DeviceAndQueue createDeviceAndQueue(vk::PhysicalDevice physicalDevice, const ContextCreateInfo &info,
                                    std::optional<vk::SurfaceKHR> surface) {
    std::vector<const char *> deviceExtensions = info.deviceExtensions;
    auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();

    bool needsPortabilitySubset = std::ranges::any_of(
        availableDeviceExtensions,
        [](const vk::ExtensionProperties &ext) {
            return std::string_view(ext.extensionName) == "VK_KHR_portability_subset";
        }
    );

    if (needsPortabilitySubset) {
        deviceExtensions.push_back("VK_KHR_portability_subset");
    }
    constexpr float queuePriorities = 1.0f;
    auto queueFamilyProperties = physicalDevice.getQueueFamilyProperties2();
    uint32_t queueFamilyIndex = 0;

    bool hasQueueFamily = false;

    auto required = vk::QueueFlagBits::eGraphics | vk::QueueFlagBits::eCompute | vk::QueueFlagBits::eTransfer;
    for (uint32_t i = 0; i < queueFamilyProperties.size(); i++) {
        if ((queueFamilyProperties[i].queueFamilyProperties.queueFlags & required) == required) {
            queueFamilyIndex = i;
            hasQueueFamily = true;
            break;
        }
    }
    if (!hasQueueFamily) {
        throw std::runtime_error("No queue family found");
    }

    if (surface.has_value() && !physicalDevice.getSurfaceSupportKHR(queueFamilyIndex, surface.value())) {
        throw std::runtime_error("Presentation support absent from selected device");
    }

    auto queueCI = vk::DeviceQueueCreateInfo{}.setQueueFamilyIndex(queueFamilyIndex).setQueueCount(1).
            setPQueuePriorities(&queuePriorities);


    vk::StructureChain<
        vk::DeviceCreateInfo,
        vk::PhysicalDeviceFeatures2,
        vk::PhysicalDeviceVulkan12Features,
        vk::PhysicalDeviceVulkan13Features,
        vk::PhysicalDeviceVulkan14Features
    > createInfos;


    auto &enabledVk12Features = createInfos.get<vk::PhysicalDeviceVulkan12Features>().setDescriptorIndexing(true).
            setShaderSampledImageArrayNonUniformIndexing(true).setDescriptorBindingVariableDescriptorCount(true).
            setDescriptorBindingVariableDescriptorCount(true).setBufferDeviceAddress(true);


    auto &enabledVk13Features = createInfos.get<vk::PhysicalDeviceVulkan13Features>().setSynchronization2(true).
            setDynamicRendering(true);

    auto &enabledVk14Features = createInfos.get<vk::PhysicalDeviceVulkan14Features>().setPushDescriptor(true);

    auto &enabledVkFeatures2 = createInfos.get<vk::PhysicalDeviceFeatures2>();
    enabledVkFeatures2.features.setSamplerAnisotropy(true);



    auto &deviceCI = createInfos.get<vk::DeviceCreateInfo>();
    deviceCI.setEnabledExtensionCount(deviceExtensions.size());
    deviceCI.setPEnabledExtensionNames(deviceExtensions);
    deviceCI.setQueueCreateInfos(queueCI);


    auto device = physicalDevice.createDevice(createInfos.get<vk::DeviceCreateInfo>());
    auto queue = device.getQueue(queueFamilyIndex, 0);


    return DeviceAndQueue(device,
                          Queue(queue, queueFamilyIndex)
    );
};


VmaAllocator createAllocator(vk::Instance instance, vk::PhysicalDevice physicalDevice, vk::Device device) {
    VmaAllocator allocator;

    VmaVulkanFunctions vkFunctions{
        .vkGetInstanceProcAddr = &vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = &vkGetDeviceProcAddr,
        .vkCreateImage = &vkCreateImage
    };
    VmaAllocatorCreateInfo allocatorCI{
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice = physicalDevice,
        .device = device,
        .pVulkanFunctions = &vkFunctions,
        .instance = instance
    };
    vmaCreateAllocator(&allocatorCI, &allocator);
    return allocator;
};


export class Context {
private:
    vk::Instance _instance;
    vk::PhysicalDevice _physicalDevice;
    vk::Device _device;
    Queue _queue;
    VmaAllocator _allocator;

public:
    Context(const ContextCreateInfo &info, vk::Instance &&instance, const std::optional<vk::SurfaceKHR> surface) {
        _instance = std::move(instance);
        _physicalDevice = selectPhysicalDevice(_instance, info);

        auto [device,queue] = createDeviceAndQueue(_physicalDevice, info, surface);
        _device = device;
        _queue = queue;
        _allocator = createAllocator(_instance, _physicalDevice, _device);
    }

    static vk::Instance initInstance(const ContextCreateInfo &info) {
        return createInstance(info);
    }

    [[nodiscard]] vk::Instance instance() const {
        return _instance;
    }

    [[nodiscard]] vk::Device device() const { return _device; }
    [[nodiscard]] vk::PhysicalDevice physicalDevice() const { return _physicalDevice; }
    [[nodiscard]] VmaAllocator allocator() const { return _allocator; }
    [[nodiscard]] Queue queue() const { return _queue; }

    ~Context() {
        vmaDestroyAllocator(_allocator);
        _device.destroy();
        _instance.destroy();
    }


    Context(const Context &) = delete;

    Context &operator=(const Context &) = delete;

    Context(Context &&) = delete;

    Context &operator=(Context &&) = delete;
};

