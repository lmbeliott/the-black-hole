#include <vma/vk_mem_alloc.h>
#define TINYEXR_USE_MINIZ 0
#include <zlib.h>
#include <tinyexr.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include "glm/ext.hpp"

#include <slang/slang.h>

#include<iostream>
#include <array>
#include <filesystem>
#include <fstream>
#include <span>

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

import vulkan.helpers;
import vulkan.common;
import vulkan.shader;
import vulkan.context;
import vulkan.init;
import vulkan.ressources;
import vulkan.utils;
import engine;

struct PushParams {
    glm::uvec2 screenResolution;
    glm::vec2 fovs;
    alignas(16) glm::vec3 cameraPosition;
    alignas(16) glm::vec3 cameraForward;
    float SchwarzschildRadius;
    float stepFactor;
};

constexpr uint32_t maxFramesInFlight = 3;
constexpr uint32_t CUBEMAP_FACE_SIZE = 4096;
constexpr float MOUSE_SENSITIVITY = 3.0f;
constexpr float DEPLACEMENT_SENSITIVITY = 1.0f;


int main() {
    if (!std::filesystem::is_directory("assets")) {
        std::cerr << "Could not locate assets folder from current working directory\n";
        exit(-1);
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init Error while initialisation: " << SDL_GetError() << std::endl;
        return 1;
    };


    auto window = SDL_CreateWindow("Black-Hole", 1920, 1200,SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);


    vk::ApplicationInfo appInfo("Black-Hole", 1, "Stellar Engine", 1,VK_API_VERSION_1_4);

    uint32_t extensionsCount = 0;
    const char *const *extensions = SDL_Vulkan_GetInstanceExtensions(&extensionsCount);
    if (!extensions) {
        std::cerr << "SDL_Vulkan_GetInstanceExtensions Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    ContextCreateInfo contextCI{
        .applicationInfo = appInfo,
        .instanceExtensions = std::vector<const char *>(extensions, extensions + extensionsCount),
        .deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME},
        .enableValidationLayers = enableValidationLayers
    };

    auto instance = Context::initInstance(contextCI);
    std::cout << "Instance created" << std::endl;

    VkSurfaceKHR rawSurface;
    if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &rawSurface)) {
        std::cerr << "SDL_Surface Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    vk::SurfaceKHR surface = rawSurface;

    Context context(contextCI, std::move(instance), surface);
    auto physicalDevice = context.physicalDevice();
    auto device = context.device();
    auto queueInfo = context.queue();
    auto queue = queueInfo.queue;
    auto allocator = context.allocator();
    ResourceAllocator resourceAllocator(context);


    int width, height;
    float *pixels = nullptr;
    const char *err = nullptr;

    int ret = LoadEXR(&pixels, &width, &height, "assets/starmap_2020_16k.exr", &err);

    if (ret != TINYEXR_SUCCESS) {
        std::cerr << "Failed to load EXR image: ";
        if (err) {
            std::cerr << err;
            FreeEXRErrorMessage(err);
        }
        std::cerr << std::endl;
        return 1;
    }

    auto size = static_cast<VkDeviceSize>(width) * static_cast<VkDeviceSize>(height) * 16;

    auto bufferCreateCi = bufferCreateInfo(BufferCreateDesc{
        .size = size,
        .usage = vk::BufferUsageFlagBits::eTransferSrc
    });

    VmaAllocationCreateInfo stagingBufferAllocCI{};
    stagingBufferAllocCI.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
                                 | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    stagingBufferAllocCI.usage = VMA_MEMORY_USAGE_AUTO;
    auto stagingBuffer = resourceAllocator.createBuffer(bufferCreateCi, stagingBufferAllocCI);

    void *mappedPixels = nullptr;
    check(static_cast<vk::Result>(vmaMapMemory(allocator, stagingBuffer.getAllocation(), &mappedPixels)));
    memcpy(mappedPixels, pixels, size);
    vmaUnmapMemory(allocator, stagingBuffer.getAllocation());

    free(pixels);

    auto stagingImageCi = imageCreateInfo(Image2DCreateDesc{
        .format = vk::Format::eR32G32B32A32Sfloat,
        .width = static_cast<unsigned int>(width),
        .height = static_cast<unsigned int>(height),
        .usage = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled
    });

    auto stagingImageViewCi = imageViewCreateInfo(ImageViewCreateDesc{
        .image = nullptr,
        .viewType = vk::ImageViewType::e2D,
        .format = vk::Format::eR32G32B32A32Sfloat,
        .subresourceRange = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
        }
    });
    auto stagingImage = resourceAllocator.createImage(stagingImageCi, stagingImageViewCi);

    auto commandPool = resourceAllocator.createCommandPool();


    auto cmd = beginSingleTimeCommands(device, commandPool.get());
    submitMemoryBarrier(cmd, stagingImage.get(), ImageUsage::Undefined, ImageUsage::TransferWrite);
    std::cout << "Barrier Compute Transfer Write" << std::endl;
    auto bufferRegions = bufferImageCopy2(BufferImageCopy2Desc{
        .imageSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor},
        .imageExtent = vk::Extent3D(width, height, 1)
    });
    auto bufferCopyInfo = copyBufferToImageInfo2(CopyBufferToImage2Desc{
        .srcBuffer = stagingBuffer.get(),
        .dstImage = stagingImage.get(),
        .dstImageLayout = vk::ImageLayout::eTransferDstOptimal,
        .regions = std::span{&bufferRegions, 1}
    });
    cmd.copyBufferToImage2(bufferCopyInfo);
    submitMemoryBarrier(cmd, stagingImage.get(), ImageUsage::TransferWrite, ImageUsage::ComputeShaderRead);
    std::cout << "Barrier Compute Shader Read" << std::endl;

    auto samplerCI = samplerCreateInfo(SamplerCreateDesc{
        .magFilter = vk::Filter::eLinear,
        .minFilter = vk::Filter::eLinear
    });
    auto sampler = resourceAllocator.createSampler(samplerCI);


    auto cubemapImageCI = imageCreateInfo(Image2DCreateDesc{
        .flags = vk::ImageCreateFlagBits::eCubeCompatible,
        .format = vk::Format::eR32G32B32A32Sfloat,
        .width = CUBEMAP_FACE_SIZE,
        .height = CUBEMAP_FACE_SIZE,
        .arrayLayers = 6,
        .usage = vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eSampled
    });

    auto cubemapImageViewCI = imageViewCreateInfo(ImageViewCreateDesc{
        .image = nullptr,
        .viewType = vk::ImageViewType::e2DArray,
        .format = vk::Format::eR32G32B32A32Sfloat,
        .subresourceRange = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .layerCount = 6,
        }
    });
    auto cubemapImage = resourceAllocator.createImage(cubemapImageCI, cubemapImageViewCI);

    submitMemoryBarrier(cmd, cubemapImage.get(), ImageUsage::Undefined, ImageUsage::ComputeShaderWrite);
    std::cout << "Barrier Compute Shader Write" << std::endl;

    vk::ImageView skyboxImageView;
    auto skyboxImageViewCI = imageViewCreateInfo(ImageViewCreateDesc{
        .image = cubemapImage.get(),
        .viewType = vk::ImageViewType::eCube,
        .format = vk::Format::eR32G32B32A32Sfloat,
        .subresourceRange = {
            .aspectMask = vk::ImageAspectFlagBits::eColor,
            .layerCount = 6,
        }
    });
    check(device.createImageView(&skyboxImageViewCI, nullptr, &skyboxImageView));


    auto equitriangularBinding = descriptorSetLayoutBinding(DescriptorSetLayoutBindingDesc{
        .binding = 0,
        .descriptorType = vk::DescriptorType::eCombinedImageSampler,
        .stageFlags = vk::ShaderStageFlagBits::eCompute,
    });


    auto cubemapBinding = descriptorSetLayoutBinding(DescriptorSetLayoutBindingDesc{
        .binding = 1,
        .descriptorType = vk::DescriptorType::eStorageImage,
        .stageFlags = vk::ShaderStageFlagBits::eCompute,
    });

    auto bindings = {equitriangularBinding, cubemapBinding};

    auto cubemapDescriptorSetLayoutCI = descriptorSetLayoutCreateInfo(DescriptorSetLayoutCreateDesc{
        .flags = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptor,
        .bindings = bindings,
    });


    auto cubemapDescriptorSetLayout = resourceAllocator.createDescriptorSetLayout(cubemapDescriptorSetLayoutCI);

    auto cubemapComputeShaderModule = ShaderModuleHandle(
        ShaderLoader::getInstance().getShaderModule(device, "cubemap", "assets/cubemap.slang"), device);
    auto cubemapShaderCI = pipelineShaderStageCreateInfo(PipelineShaderStageCreateDesc{
        .stage = vk::ShaderStageFlagBits::eCompute,
        .module = cubemapComputeShaderModule.get(),
    });
    auto cubemapPushConstantRange = vk::PushConstantRange()
            .setStageFlags(vk::ShaderStageFlagBits::eCompute)
            .setSize(sizeof(uint));


    auto cubemapSetLayout = cubemapDescriptorSetLayout.get();
    auto cubemapPipelineLayoutCI = pipelineLayoutCreateInfo(PipelineLayoutCreateDesc{
        .setLayouts = std::span{&cubemapSetLayout, 1},
        .pushConstantRanges = std::span{&cubemapPushConstantRange, 1},
    });

    auto cubemapPipelineCI = computePipelineCreateInfo(ComputePipelineCreateDesc{
        .stage = cubemapShaderCI,
        .layout = nullptr,
    });
    auto cubemapPipeline = resourceAllocator.createComputePipeline(cubemapPipelineLayoutCI, cubemapPipelineCI);

    cmd.bindPipeline(vk::PipelineBindPoint::eCompute, cubemapPipeline.get());
    auto equirectangularImageDescriptor = descriptorImageInfo(DescriptorImageDesc{
        .sampler = sampler.get(),
        .imageView = stagingImage.getView(),
        .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal,
    });


    auto equirectangularDescriptorSet = writeDescriptorSet(WriteDescriptorSetDesc{
        .dstBinding = 0,
        .descriptorType = vk::DescriptorType::eCombinedImageSampler,
        .imageInfo = std::span{&equirectangularImageDescriptor, 1},
    });

    cmd.pushDescriptorSet(vk::PipelineBindPoint::eCompute, cubemapPipeline.getLayout(), 0,
                          equirectangularDescriptorSet);

    auto cubemapImageDescriptor = descriptorImageInfo(DescriptorImageDesc{
        .imageView = cubemapImage.getView(),
        .imageLayout = vk::ImageLayout::eGeneral,
    });


    auto cubemapDescriptorSet = writeDescriptorSet(WriteDescriptorSetDesc{
        .dstBinding = 1,
        .descriptorType = vk::DescriptorType::eStorageImage,
        .imageInfo = std::span{&cubemapImageDescriptor, 1},
    });
    cmd.pushDescriptorSet(vk::PipelineBindPoint::eCompute, cubemapPipeline.getLayout(), 0, cubemapDescriptorSet);


    cmd.pushConstants(cubemapPipeline.getLayout(), vk::ShaderStageFlagBits::eCompute, 0, sizeof(uint),
                      &CUBEMAP_FACE_SIZE);
    cmd.dispatch((CUBEMAP_FACE_SIZE + 15) / 16, (CUBEMAP_FACE_SIZE + 15) / 16, 6);


    submitMemoryBarrier(cmd, cubemapImage.get(), ImageUsage::ComputeShaderWrite, ImageUsage::ComputeShaderRead);
    std::cout << "Barrier Compute Shader Read" << std::endl;

    endSingleTimeCommands(device, commandPool.get(), queue, cmd);


    vk::SurfaceCapabilitiesKHR surfaceCaps = physicalDevice.getSurfaceCapabilitiesKHR(surface);

    vk::Extent2D swapchainExtent = surfaceCaps.currentExtent;


    if (surfaceCaps.currentExtent.width == 0xFFFFFFFF) {
        int width, height;
        SDL_GetWindowSize(window, &width, &height);
        swapchainExtent.width = static_cast<uint32_t>(width);
        swapchainExtent.height = static_cast<uint32_t>(height);
    }

    auto swapchainImageFormat = vk::Format::eB8G8R8A8Srgb;
    auto computeImageFormat = vk::Format::eR8G8B8A8Unorm;
    auto swapchainCI = swapchainCreateInfo(SwapchainCreateDesc{
        .surface = surface,
        .minImageCount = maxFramesInFlight,
        .imageFormat = swapchainImageFormat,
        .imageColorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        .imageExtent = swapchainExtent,
        .imageUsage = vk::ImageUsageFlagBits::eTransferDst,
        .preTransform = vk::SurfaceTransformFlagBitsKHR::eIdentity,
        .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode = vk::PresentModeKHR::eFifo,
    });


    vk::SwapchainKHR swapchain = device.createSwapchainKHR(swapchainCI);
    std::cout << "Swapchain created" << std::endl;

    std::vector<vk::Image> swapchainImages = device.getSwapchainImagesKHR(swapchain);


    vk::Extent3D computeExtent3D(swapchainExtent.width, swapchainExtent.height, 1);

    auto computeImageCi = imageCreateInfo(ImageCreateDesc{
        .format = computeImageFormat,
        .extent = computeExtent3D,
        .usage = vk::ImageUsageFlagBits::eStorage | vk::ImageUsageFlagBits::eTransferSrc
    });

    auto createComputeImages = [&resourceAllocator, &computeImageCi, computeImageFormat] {
        auto viewCi = imageViewCreateInfo(ImageViewCreateDesc{
            .image = nullptr,
            .viewType = vk::ImageViewType::e2D,
            .format = computeImageFormat,
            .subresourceRange = {
                .aspectMask = vk::ImageAspectFlagBits::eColor,
            }
        });
        return resourceAllocator.createImages(computeImageCi, viewCi, maxFramesInFlight);
    };

    auto computeImages = createComputeImages();


    auto skyboxBinding = descriptorSetLayoutBinding(DescriptorSetLayoutBindingDesc{
        .binding = 0,
        .descriptorType = vk::DescriptorType::eCombinedImageSampler,
        .stageFlags = vk::ShaderStageFlagBits::eCompute,
    });
    auto storageImageBinding = descriptorSetLayoutBinding(DescriptorSetLayoutBindingDesc{
        .binding = 1,
        .descriptorType = vk::DescriptorType::eStorageImage,
        .stageFlags = vk::ShaderStageFlagBits::eCompute,
    });

    auto computeBindings = {skyboxBinding, storageImageBinding};
    auto computeDescriptorSetLayoutCI = descriptorSetLayoutCreateInfo(DescriptorSetLayoutCreateDesc{
        .flags = vk::DescriptorSetLayoutCreateFlagBits::ePushDescriptor,
        .bindings = computeBindings,
    });

    auto computeDescriptorSetLayout = resourceAllocator.createDescriptorSetLayout(computeDescriptorSetLayoutCI);


    std::array<vk::CommandBuffer, maxFramesInFlight> commandBuffers;


    vk::SemaphoreCreateInfo semaphoreCI{};
    vk::FenceCreateInfo fenceCI{};
    fenceCI.flags = vk::FenceCreateFlagBits::eSignaled;

    std::vector<FenceHandle> fences;
    std::vector<SemaphoreHandle> presentSemaphores;
    std::vector<SemaphoreHandle> renderSemaphores;
    fences.reserve(maxFramesInFlight);
    presentSemaphores.reserve(maxFramesInFlight);
    for (auto i = 0u; i < maxFramesInFlight; i++) {
        vk::Fence fence;
        check(device.createFence(&fenceCI, nullptr, &fence));
        fences.emplace_back(fence, device);

        vk::Semaphore semaphore;
        check(device.createSemaphore(&semaphoreCI, nullptr, &semaphore));
        presentSemaphores.emplace_back(semaphore, device);
    }
    auto createRenderSemaphores = [&device, &semaphoreCI](const size_t count) {
        std::vector<SemaphoreHandle> semaphores;
        semaphores.reserve(count);
        for (auto i = 0u; i < count; ++i) {
            vk::Semaphore semaphore;
            check(device.createSemaphore(&semaphoreCI, nullptr, &semaphore));
            semaphores.emplace_back(semaphore, device);
        }
        return semaphores;
    };
    renderSemaphores = createRenderSemaphores(swapchainImages.size());


    auto commandBufferCI = commandBufferAllocateInfo(CommandBufferAllocateDesc{
        .commandPool = commandPool.get(),
        .commandBufferCount = maxFramesInFlight
    });

    check(device.allocateCommandBuffers(&commandBufferCI, &commandBuffers[0]));


    auto skyboxShaderModule = ShaderModuleHandle(
        ShaderLoader::getInstance().getShaderModule(device, "skybox", "assets/raymarcher.slang"), device);


    auto computeShaderCI = pipelineShaderStageCreateInfo(PipelineShaderStageCreateDesc{
        .stage = vk::ShaderStageFlagBits::eCompute,
        .module = skyboxShaderModule.get(),
    });


    auto pushConstantRange = vk::PushConstantRange()
            .setStageFlags(vk::ShaderStageFlagBits::eCompute)
            .setSize(sizeof(PushParams));
    auto computeSetLayout = computeDescriptorSetLayout.get();
    auto pipelineLayoutCI = pipelineLayoutCreateInfo(PipelineLayoutCreateDesc{
        .setLayouts = std::span{&computeSetLayout, 1},
        .pushConstantRanges = std::span{&pushConstantRange, 1},
    });

    auto pipelineCI = computePipelineCreateInfo(ComputePipelineCreateDesc{
        .stage = computeShaderCI,
        .layout = nullptr,
    });
    auto pipeline = resourceAllocator.createComputePipeline(pipelineLayoutCI, pipelineCI);
    std::cout << "Pipeline created" << std::endl;

    uint_fast8_t frameIndex = 0;
    bool running = true;
    SDL_Event event;

    std::cout << "Running" << std::endl;

    bool updateSwapchain = false;


    float schwarzschildRadius = 1.0f;
    float cameraDistance = 10.0f;
    float stepFactor = 0.1f;
    {
        std::ifstream f(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "params.json");
        if (f.is_open()) {
            std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            auto pos = s.find("\"mass\"");
            if (pos != std::string::npos) {
                pos = s.find(':', pos) + 1;
                schwarzschildRadius = 2.0f * std::stof(s.substr(pos));
            }
            pos = s.find("\"distance_s\"");
            if (pos != std::string::npos) {
                pos = s.find(':', pos) + 1;
                cameraDistance = std::stof(s.substr(pos));
            }
            pos = s.find("\"lambda\"");
            if (pos != std::string::npos) {
                pos = s.find(':', pos) + 1;
                stepFactor = std::stof(s.substr(pos)) * 5.0f;
            }
        }
    }

    const glm::vec3 initialForward = glm::normalize(glm::vec3(0.192f, 0.228f, 0.954f));
    const glm::vec3 initialWorldUp(0.0f, 1.0f, 0.0f);
    const glm::vec3 initialRight = glm::normalize(glm::cross(initialWorldUp, initialForward));
    const glm::vec3 initialUp = glm::normalize(glm::cross(initialForward, initialRight));

    Engine engine{
        .camera = {
            .position = -initialForward * cameraDistance,
            .forward = initialForward,
            .up = initialUp,
            .right = initialRight,
            .fovs = glm::vec2(glm::radians(85.0f), glm::radians(60.0f))
        },
        .userDeplacements = {},
        .time = {
            .time = SDL_GetPerformanceCounter(), .frequency = SDL_GetPerformanceFrequency()
        },
        .SchwarzschildRadius = schwarzschildRadius
    };


    bool leftMouseDown = false;


    int jsonPollCounter = 0;
    while (running) {
        if (++jsonPollCounter >= 60) {
            jsonPollCounter = 0;
            std::ifstream jf(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "params.json");
            if (jf.is_open()) {
                std::string js((std::istreambuf_iterator<char>(jf)), std::istreambuf_iterator<char>());
                auto jpos = js.find("\"mass\"");
                if (jpos != std::string::npos) {
                    jpos = js.find(':', jpos) + 1;
                    engine.SchwarzschildRadius = 2.0f * std::stof(js.substr(jpos));
                }
                jpos = js.find("\"step_3d\"");
                if (jpos != std::string::npos) {
                    jpos = js.find(':', jpos) + 1;
                    stepFactor = std::stof(js.substr(jpos));
                }
                jpos = js.find("\"distance_s\"");
                if (jpos != std::string::npos) {
                    jpos = js.find(':', jpos) + 1;
                    cameraDistance = std::stof(js.substr(jpos));
                    engine.camera.position = -initialForward * cameraDistance;
                }
            }
        }
        auto frameFence = fences[frameIndex].get();
        check(device.waitForFences(1, &frameFence, true,UINT64_MAX));
        check(device.resetFences(1, &frameFence));
        auto [swapchainResult,imageIndex] = device.acquireNextImageKHR(
            swapchain,UINT64_MAX, presentSemaphores[frameIndex].get(), nullptr);
        swapchain_check(swapchainResult, updateSwapchain);

        SDL_GetWindowSize(window, &width, &height);


        auto cb = commandBuffers[frameIndex];
        cb.reset(vk::CommandBufferResetFlagBits::eReleaseResources);
        auto cbBI = commandBufferBeginInfo(CommandBufferBeginDesc{
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        });
        cb.begin(cbBI);


        submitMemoryBarrier(cb, computeImages[frameIndex].get(), ImageUsage::SwapchainWait,
                            ImageUsage::ComputeShaderWrite);


        cb.bindPipeline(vk::PipelineBindPoint::eCompute, pipeline.get());

        auto skyboxImageDescriptor = descriptorImageInfo(DescriptorImageDesc{
            .sampler = sampler.get(),
            .imageView = skyboxImageView,
            .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal,
        });


        auto skyboxDescriptorSet = writeDescriptorSet(WriteDescriptorSetDesc{
            .dstBinding = 0,
            .descriptorType = vk::DescriptorType::eCombinedImageSampler,
            .imageInfo = std::span{&skyboxImageDescriptor, 1},
        });

        cb.pushDescriptorSet(vk::PipelineBindPoint::eCompute, pipeline.getLayout(), 0, skyboxDescriptorSet);


        auto storageImageDescriptor = descriptorImageInfo(DescriptorImageDesc{
            .imageView = computeImages[frameIndex].getView(),
            .imageLayout = vk::ImageLayout::eGeneral,
        });

        auto storageDescriptorSet = writeDescriptorSet(WriteDescriptorSetDesc{
            .dstBinding = 1,
            .descriptorType = vk::DescriptorType::eStorageImage,
            .imageInfo = std::span{&storageImageDescriptor, 1},
        });

        cb.pushDescriptorSet(vk::PipelineBindPoint::eCompute, pipeline.getLayout(), 0, storageDescriptorSet);

        auto pushConstants = PushParams{
            glm::uvec2(width, height), engine.camera.fovs, engine.camera.position,
            engine.camera.forward, engine.SchwarzschildRadius, stepFactor
        };
        cb.pushConstants(pipeline.getLayout(), vk::ShaderStageFlagBits::eCompute, 0, sizeof(PushParams),
                         &pushConstants);

        cb.dispatch((width + 15) / 16, (height + 15) / 16, 1);


        submitMemoryBarrier(cb, computeImages[frameIndex].get(), ImageUsage::ComputeShaderWrite,
                            ImageUsage::TransferRead);
        auto transferBarrier = vk::ImageMemoryBarrier2{}.setImage(swapchainImages[imageIndex]).
                setSrcAccessMask(vk::AccessFlagBits2::eNone).setSrcStageMask(vk::PipelineStageFlagBits2::eBlit).
                setOldLayout(vk::ImageLayout::eUndefined).setDstAccessMask(vk::AccessFlagBits2::eTransferWrite).
                setDstStageMask(vk::PipelineStageFlagBits2::eBlit).setNewLayout(vk::ImageLayout::eTransferDstOptimal).
                setSubresourceRange({vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1});
        auto transferBarrierDependencyInfo = vk::DependencyInfo{}.setImageMemoryBarriers(transferBarrier);
        cb.pipelineBarrier2(transferBarrierDependencyInfo);


        auto imageBlit = imageBlit2(ImageBlit2Desc{
            .srcOffsets = {
                vk::Offset3D(0, 0, 0), vk::Offset3D(width, height, 1)
            },
            .srcSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor},
            .dstOffsets = {
                vk::Offset3D(0, 0, 0), vk::Offset3D(width, height, 1)
            },
            .dstSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor},
        });


        auto blitInfo = blitImageInfo2(BlitImage2Desc{
            .srcImage = computeImages[frameIndex].get(),
            .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
            .dstImage = swapchainImages[imageIndex],
            .dstImageLayout = vk::ImageLayout::eTransferDstOptimal,
            .regions = std::span{&imageBlit, 1},
            .filter = vk::Filter::eNearest,
        });

        cb.blitImage2(blitInfo);

        submitMemoryBarrier(cb, swapchainImages[imageIndex], ImageUsage::TransferWrite, ImageUsage::Presentation);

        cb.end();

        auto waitSemaphoreInfo = semaphoreSubmitInfo(SemaphoreSubmitDesc{
            .semaphore = presentSemaphores[frameIndex].get(),
            .stageMask = vk::PipelineStageFlagBits2::eBlit,
        });
        auto commandBufferInfo = commandBufferSubmitInfo(CommandBufferSubmitDesc{
            .commandBuffer = cb,
        });
        auto signalSemaphoreInfo = semaphoreSubmitInfo(SemaphoreSubmitDesc{
            .semaphore = renderSemaphores[imageIndex].get(),
            .stageMask = vk::PipelineStageFlagBits2::eBottomOfPipe
        });
        auto submitInfo = submitInfo2(SubmitDesc{
            .waitSemaphoreInfos = std::span{&waitSemaphoreInfo, 1},
            .commandBufferInfos = std::span{&commandBufferInfo, 1},
            .signalSemaphoreInfos = std::span{&signalSemaphoreInfo, 1},
        });
        check(queue.submit2(1, &submitInfo, fences[frameIndex].get()));

        frameIndex = (frameIndex + 1) % maxFramesInFlight;

        auto renderSemaphore = renderSemaphores[imageIndex].get();
        auto presentInfoKHR = presentInfo(PresentDesc{
            .waitSemaphores = std::span{&renderSemaphore, 1},
            .swapchains = std::span{&swapchain, 1},
            .imageIndices = std::span{&imageIndex, 1},
        });
        swapchain_check(queue.presentKHR(presentInfoKHR), updateSwapchain);


        engine.userDeplacements.moveX = 0;
        engine.userDeplacements.moveY = 0;
        engine.userDeplacements.moveZ = 0;
        engine.userDeplacements.deltaYaw = 0.0f;
        engine.userDeplacements.deltaPitch = 0.0f;
        Uint64 currentCounter = SDL_GetPerformanceCounter();
        engine.time.deltaTime = static_cast<double>(currentCounter - engine.time.time) /
                                static_cast<double>(engine.time.frequency);
        engine.time.time = currentCounter;

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_WINDOW_RESIZED:
                    updateSwapchain = true;
                    break;

                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        leftMouseDown = true;
                    }
                    break;

                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (event.button.button == SDL_BUTTON_LEFT)
                        leftMouseDown = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    switch (event.key.key) {
                        case SDLK_ESCAPE:
                            running = false;
                            break;
                        default:
                            break;
                    }
                    break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (leftMouseDown) {
                        engine.userDeplacements.deltaYaw += (event.motion.xrel / static_cast<float>(width)) * engine.
                                camera.fovs.x * MOUSE_SENSITIVITY;
                        engine.userDeplacements.deltaPitch +=
                                (event.motion.yrel / static_cast<float>(height)) * engine.camera.fovs.y *
                                MOUSE_SENSITIVITY;
                    }
                    break;
                default:
                    break;
            }
        }

        const bool *keyboardState = SDL_GetKeyboardState(nullptr);
        if (keyboardState) {
            engine.userDeplacements.moveX = static_cast<float>(keyboardState[SDL_SCANCODE_D]) -
                                            static_cast<float>(keyboardState[SDL_SCANCODE_A]);
            engine.userDeplacements.moveZ = static_cast<float>(keyboardState[SDL_SCANCODE_W]) -
                                            static_cast<float>(keyboardState[SDL_SCANCODE_S]);
        }

        UpdateCamera(engine.camera.position, engine.camera.forward, engine.camera.up, engine.camera.right,
                     static_cast<float>(engine.time.deltaTime),
                     engine.userDeplacements.moveX * DEPLACEMENT_SENSITIVITY,
                     engine.userDeplacements.moveY * DEPLACEMENT_SENSITIVITY,
                     engine.userDeplacements.moveZ * DEPLACEMENT_SENSITIVITY,
                     engine.userDeplacements.deltaYaw,
                     engine.userDeplacements.deltaPitch);

        if (updateSwapchain) {
            device.waitIdle();
            surfaceCaps = physicalDevice.getSurfaceCapabilitiesKHR(surface);
            SDL_GetWindowSize(window, &width, &height);
            swapchainCI.setOldSwapchain(swapchain).setImageExtent(vk::Extent2D{
                static_cast<unsigned int>(width), static_cast<unsigned int>(height)
            });
            swapchain_check(device.createSwapchainKHR(&swapchainCI, nullptr, &swapchain), updateSwapchain);

            swapchainImages = device.getSwapchainImagesKHR(swapchain);
            if (renderSemaphores.size() != swapchainImages.size()) {
                renderSemaphores = createRenderSemaphores(swapchainImages.size());
            }

            device.destroySwapchainKHR(swapchainCI.oldSwapchain);

            computeImageCi.setExtent(vk::Extent3D{
                static_cast<unsigned int>(width), static_cast<unsigned int>(height), 1
            });

            computeImages = createComputeImages();
            updateSwapchain = false;
        }
    }
    std::cout << "Cleaning" << std::endl;
    device.waitIdle();
    device.destroyImageView(skyboxImageView);
    device.destroySwapchainKHR(swapchain);
    context.instance().destroySurfaceKHR(surface);


    SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    SDL_Quit();
    std::cout << "Exiting" << std::endl;
    return 0;
}
