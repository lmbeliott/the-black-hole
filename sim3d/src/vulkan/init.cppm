//
// Created by Victor  on 08/05/2026.
//
module;
#include <array>
#include <span>
#include <vulkan/vulkan.hpp>

export module vulkan.init;

export struct ImageCreateDesc {
    const void *pNext = nullptr;
    vk::ImageCreateFlags flags = {};
    vk::ImageType type = vk::ImageType::e2D;
    vk::Format format;
    vk::Extent3D extent;
    uint32_t mipLevels = 1;
    uint32_t arrayLayers = 1;
    vk::SampleCountFlagBits samples = vk::SampleCountFlagBits::e1;
    vk::ImageTiling tiling = vk::ImageTiling::eOptimal;
    vk::ImageUsageFlags usage;
    vk::SharingMode sharingMode = vk::SharingMode::eExclusive;
    std::span<const uint32_t> queueFamilyIndices = {};
    vk::ImageLayout initialLayout = vk::ImageLayout::eUndefined;
};

export struct Image2DCreateDesc {
    const void *pNext = nullptr;
    vk::ImageCreateFlags flags = {};
    vk::Format format;
    uint32_t width;
    uint32_t height;
    uint32_t mipLevels = 1;
    uint32_t arrayLayers = 1;
    vk::SampleCountFlagBits samples = vk::SampleCountFlagBits::e1;
    vk::ImageTiling tiling = vk::ImageTiling::eOptimal;
    vk::ImageUsageFlags usage;
    vk::SharingMode sharingMode = vk::SharingMode::eExclusive;
    std::span<const uint32_t> queueFamilyIndices = {};
    vk::ImageLayout initialLayout = vk::ImageLayout::eUndefined;
};

export struct BufferCreateDesc {
    const void *pNext = nullptr;
    vk::BufferCreateFlags flags = {};
    vk::DeviceSize size;
    vk::BufferUsageFlags usage;
    vk::SharingMode sharingMode = vk::SharingMode::eExclusive;
    std::span<const uint32_t> queueFamilyIndices = {};
};

export struct ImageSubresourceRangeDesc {
    vk::ImageAspectFlags aspectMask;
    uint32_t baseMipLevel = 0;
    uint32_t levelCount = 1;
    uint32_t baseArrayLayer = 0;
    uint32_t layerCount = 1;
};

export struct ImageSubresourceLayersDesc {
    vk::ImageAspectFlags aspectMask;
    uint32_t mipLevel = 0;
    uint32_t baseArrayLayer = 0;
    uint32_t layerCount = 1;
};

export struct ComponentMappingDesc {
    vk::ComponentSwizzle r = vk::ComponentSwizzle::eIdentity;
    vk::ComponentSwizzle g = vk::ComponentSwizzle::eIdentity;
    vk::ComponentSwizzle b = vk::ComponentSwizzle::eIdentity;
    vk::ComponentSwizzle a = vk::ComponentSwizzle::eIdentity;
};

export struct ImageViewCreateDesc {
    const void *pNext = nullptr;
    vk::ImageViewCreateFlags flags = {};
    vk::Image image;
    vk::ImageViewType viewType = vk::ImageViewType::e2D;
    vk::Format format;
    ComponentMappingDesc components = {};
    ImageSubresourceRangeDesc subresourceRange{.aspectMask = vk::ImageAspectFlagBits::eColor};
};

export struct SamplerCreateDesc {
    const void *pNext = nullptr;
    vk::SamplerCreateFlags flags = {};
    vk::Filter magFilter = vk::Filter::eNearest;
    vk::Filter minFilter = vk::Filter::eNearest;
    vk::SamplerMipmapMode mipmapMode = vk::SamplerMipmapMode::eNearest;
    vk::SamplerAddressMode addressModeU = vk::SamplerAddressMode::eRepeat;
    vk::SamplerAddressMode addressModeV = vk::SamplerAddressMode::eRepeat;
    vk::SamplerAddressMode addressModeW = vk::SamplerAddressMode::eRepeat;
    float mipLodBias = 0.0f;
    vk::Bool32 anisotropyEnable = false;
    float maxAnisotropy = 1.0f;
    vk::Bool32 compareEnable = false;
    vk::CompareOp compareOp = vk::CompareOp::eNever;
    float minLod = 0.0f;
    float maxLod = 0.0f;
    vk::BorderColor borderColor = vk::BorderColor::eFloatTransparentBlack;
    vk::Bool32 unnormalizedCoordinates = false;
};

export struct ImageMemoryBarrier2Desc {
    const void *pNext = nullptr;
    vk::PipelineStageFlags2 srcStageMask = vk::PipelineStageFlagBits2::eNone;
    vk::AccessFlags2 srcAccessMask = vk::AccessFlagBits2::eNone;
    vk::PipelineStageFlags2 dstStageMask = vk::PipelineStageFlagBits2::eNone;
    vk::AccessFlags2 dstAccessMask = vk::AccessFlagBits2::eNone;
    vk::ImageLayout oldLayout = vk::ImageLayout::eUndefined;
    vk::ImageLayout newLayout = vk::ImageLayout::eUndefined;
    uint32_t srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    uint32_t dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    vk::Image image;
    ImageSubresourceRangeDesc subresourceRange{.aspectMask = vk::ImageAspectFlagBits::eColor};
};

export struct DescriptorSetLayoutBindingDesc {
    uint32_t binding = 0;
    vk::DescriptorType descriptorType;
    uint32_t descriptorCount = 1;
    vk::ShaderStageFlags stageFlags;
    std::span<const vk::Sampler> immutableSamplers = {};
};

export struct DescriptorSetLayoutCreateDesc {
    const void *pNext = nullptr;
    vk::DescriptorSetLayoutCreateFlags flags = {};
    std::span<const vk::DescriptorSetLayoutBinding> bindings = {};
};

export struct PipelineShaderStageCreateDesc {
    const void *pNext = nullptr;
    vk::PipelineShaderStageCreateFlags flags = {};
    vk::ShaderStageFlagBits stage;
    vk::ShaderModule module;
    const char *name = "main";
    const vk::SpecializationInfo *specializationInfo = nullptr;
};

export struct PipelineLayoutCreateDesc {
    const void *pNext = nullptr;
    vk::PipelineLayoutCreateFlags flags = {};
    std::span<const vk::DescriptorSetLayout> setLayouts = {};
    std::span<const vk::PushConstantRange> pushConstantRanges = {};
};

export struct ComputePipelineCreateDesc {
    const void *pNext = nullptr;
    vk::PipelineCreateFlags flags = {};
    vk::PipelineShaderStageCreateInfo stage;
    vk::PipelineLayout layout;
    vk::Pipeline basePipelineHandle = nullptr;
    int32_t basePipelineIndex = -1;
};

export struct CommandPoolCreateDesc {
    const void *pNext = nullptr;
    vk::CommandPoolCreateFlags flags = {};
    uint32_t queueFamilyIndex;
};

export struct CommandBufferAllocateDesc {
    const void *pNext = nullptr;
    vk::CommandPool commandPool;
    vk::CommandBufferLevel level = vk::CommandBufferLevel::ePrimary;
    uint32_t commandBufferCount = 1;
};

export struct CommandBufferBeginDesc {
    const void *pNext = nullptr;
    vk::CommandBufferUsageFlags flags = {};
    const vk::CommandBufferInheritanceInfo *inheritanceInfo = nullptr;
};

export struct SemaphoreSubmitDesc {
    const void *pNext = nullptr;
    vk::Semaphore semaphore;
    uint64_t value = 0;
    vk::PipelineStageFlags2 stageMask = vk::PipelineStageFlagBits2::eNone;
    uint32_t deviceIndex = 0;
};

export struct CommandBufferSubmitDesc {
    const void *pNext = nullptr;
    vk::CommandBuffer commandBuffer;
    uint32_t deviceMask = 0;
};

export struct SubmitDesc {
    const void *pNext = nullptr;
    vk::SubmitFlags flags = {};
    std::span<const vk::SemaphoreSubmitInfo> waitSemaphoreInfos = {};
    std::span<const vk::CommandBufferSubmitInfo> commandBufferInfos = {};
    std::span<const vk::SemaphoreSubmitInfo> signalSemaphoreInfos = {};
};

export struct PresentDesc {
    const void *pNext = nullptr;
    std::span<const vk::Semaphore> waitSemaphores = {};
    std::span<const vk::SwapchainKHR> swapchains = {};
    std::span<const uint32_t> imageIndices = {};
    vk::Result *results = nullptr;
};

export struct SwapchainCreateDesc {
    const void *pNext = nullptr;
    vk::SwapchainCreateFlagsKHR flags = {};
    vk::SurfaceKHR surface;
    uint32_t minImageCount;
    vk::Format imageFormat;
    vk::ColorSpaceKHR imageColorSpace;
    vk::Extent2D imageExtent;
    uint32_t imageArrayLayers = 1;
    vk::ImageUsageFlags imageUsage;
    vk::SharingMode imageSharingMode = vk::SharingMode::eExclusive;
    std::span<const uint32_t> queueFamilyIndices = {};
    vk::SurfaceTransformFlagBitsKHR preTransform;
    vk::CompositeAlphaFlagBitsKHR compositeAlpha;
    vk::PresentModeKHR presentMode;
    vk::Bool32 clipped = true;
    vk::SwapchainKHR oldSwapchain = nullptr;
};

export struct DescriptorImageDesc {
    vk::Sampler sampler = nullptr;
    vk::ImageView imageView;
    vk::ImageLayout imageLayout;
};

export struct WriteDescriptorSetDesc {
    const void *pNext = nullptr;
    vk::DescriptorSet dstSet = nullptr;
    uint32_t dstBinding = 0;
    uint32_t dstArrayElement = 0;
    uint32_t descriptorCount = 1;
    vk::DescriptorType descriptorType;
    std::span<const vk::DescriptorImageInfo> imageInfo = {};
    std::span<const vk::DescriptorBufferInfo> bufferInfo = {};
    std::span<const vk::BufferView> texelBufferView = {};
};

export struct BufferImageCopy2Desc {
    const void *pNext = nullptr;
    vk::DeviceSize bufferOffset = 0;
    uint32_t bufferRowLength = 0;
    uint32_t bufferImageHeight = 0;
    ImageSubresourceLayersDesc imageSubresource{.aspectMask = vk::ImageAspectFlagBits::eColor};
    vk::Offset3D imageOffset = {};
    vk::Extent3D imageExtent;
};

export struct CopyBufferToImage2Desc {
    const void *pNext = nullptr;
    vk::Buffer srcBuffer;
    vk::Image dstImage;
    vk::ImageLayout dstImageLayout;
    std::span<const vk::BufferImageCopy2> regions = {};
};

export struct ImageBlit2Desc {
    const void *pNext = nullptr;
    std::array<vk::Offset3D, 2> srcOffsets;
    ImageSubresourceLayersDesc srcSubresource{.aspectMask = vk::ImageAspectFlagBits::eColor};
    std::array<vk::Offset3D, 2> dstOffsets;
    ImageSubresourceLayersDesc dstSubresource{.aspectMask = vk::ImageAspectFlagBits::eColor};
};

export struct BlitImage2Desc {
    const void *pNext = nullptr;
    vk::Image srcImage;
    vk::ImageLayout srcImageLayout;
    vk::Image dstImage;
    vk::ImageLayout dstImageLayout;
    std::span<const vk::ImageBlit2> regions = {};
    vk::Filter filter = vk::Filter::eNearest;
};


export vk::ImageCreateInfo imageCreateInfo(const ImageCreateDesc &desc) {
    return vk::ImageCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setImageType(desc.type)
            .setFormat(desc.format)
            .setExtent(desc.extent)
            .setMipLevels(desc.mipLevels)
            .setArrayLayers(desc.arrayLayers)
            .setSamples(desc.samples)
            .setTiling(desc.tiling)
            .setUsage(desc.usage)
            .setSharingMode(desc.sharingMode)
            .setQueueFamilyIndices(desc.queueFamilyIndices)
            .setInitialLayout(desc.initialLayout);
}

export vk::ImageCreateInfo imageCreateInfo(const Image2DCreateDesc &desc) {
    return imageCreateInfo(ImageCreateDesc{
        .pNext = desc.pNext,
        .flags = desc.flags,
        .type = vk::ImageType::e2D,
        .format = desc.format,
        .extent = vk::Extent3D{desc.width, desc.height, 1},
        .mipLevels = desc.mipLevels,
        .arrayLayers = desc.arrayLayers,
        .samples = desc.samples,
        .tiling = desc.tiling,
        .usage = desc.usage,
        .sharingMode = desc.sharingMode,
        .queueFamilyIndices = desc.queueFamilyIndices,
        .initialLayout = desc.initialLayout
    });
}

export vk::BufferCreateInfo bufferCreateInfo(const BufferCreateDesc &desc) {
    return vk::BufferCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setSize(desc.size)
            .setUsage(desc.usage)
            .setSharingMode(desc.sharingMode)
            .setQueueFamilyIndices(desc.queueFamilyIndices);
}

export vk::ImageSubresourceRange imageSubresourceRange(const ImageSubresourceRangeDesc &desc) {
    return vk::ImageSubresourceRange{}
            .setAspectMask(desc.aspectMask)
            .setBaseMipLevel(desc.baseMipLevel)
            .setLevelCount(desc.levelCount)
            .setBaseArrayLayer(desc.baseArrayLayer)
            .setLayerCount(desc.layerCount);
}

export vk::ImageSubresourceLayers imageSubresourceLayers(const ImageSubresourceLayersDesc &desc) {
    return vk::ImageSubresourceLayers{}
            .setAspectMask(desc.aspectMask)
            .setMipLevel(desc.mipLevel)
            .setBaseArrayLayer(desc.baseArrayLayer)
            .setLayerCount(desc.layerCount);
}

export vk::ComponentMapping componentMapping(const ComponentMappingDesc &desc) {
    return vk::ComponentMapping{}
            .setR(desc.r)
            .setG(desc.g)
            .setB(desc.b)
            .setA(desc.a);
}

export vk::ImageViewCreateInfo imageViewCreateInfo(const ImageViewCreateDesc &desc) {
    return vk::ImageViewCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setImage(desc.image)
            .setViewType(desc.viewType)
            .setFormat(desc.format)
            .setComponents(componentMapping(desc.components))
            .setSubresourceRange(imageSubresourceRange(desc.subresourceRange));
}

export vk::SamplerCreateInfo samplerCreateInfo(const SamplerCreateDesc &desc) {
    return vk::SamplerCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setMagFilter(desc.magFilter)
            .setMinFilter(desc.minFilter)
            .setMipmapMode(desc.mipmapMode)
            .setAddressModeU(desc.addressModeU)
            .setAddressModeV(desc.addressModeV)
            .setAddressModeW(desc.addressModeW)
            .setMipLodBias(desc.mipLodBias)
            .setAnisotropyEnable(desc.anisotropyEnable)
            .setMaxAnisotropy(desc.maxAnisotropy)
            .setCompareEnable(desc.compareEnable)
            .setCompareOp(desc.compareOp)
            .setMinLod(desc.minLod)
            .setMaxLod(desc.maxLod)
            .setBorderColor(desc.borderColor)
            .setUnnormalizedCoordinates(desc.unnormalizedCoordinates);
}

export vk::ImageMemoryBarrier2 imageMemoryBarrier2(const ImageMemoryBarrier2Desc &desc) {
    return vk::ImageMemoryBarrier2{}
            .setPNext(desc.pNext)
            .setSrcStageMask(desc.srcStageMask)
            .setSrcAccessMask(desc.srcAccessMask)
            .setDstStageMask(desc.dstStageMask)
            .setDstAccessMask(desc.dstAccessMask)
            .setOldLayout(desc.oldLayout)
            .setNewLayout(desc.newLayout)
            .setSrcQueueFamilyIndex(desc.srcQueueFamilyIndex)
            .setDstQueueFamilyIndex(desc.dstQueueFamilyIndex)
            .setImage(desc.image)
            .setSubresourceRange(imageSubresourceRange(desc.subresourceRange));
}

export vk::DescriptorSetLayoutBinding descriptorSetLayoutBinding(const DescriptorSetLayoutBindingDesc &desc) {
    return vk::DescriptorSetLayoutBinding{}
            .setBinding(desc.binding)
            .setDescriptorType(desc.descriptorType)
            .setDescriptorCount(desc.descriptorCount)
            .setStageFlags(desc.stageFlags)
            .setPImmutableSamplers(desc.immutableSamplers.empty() ? nullptr : desc.immutableSamplers.data());
}

export vk::DescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo(const DescriptorSetLayoutCreateDesc &desc) {
    return vk::DescriptorSetLayoutCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setBindings(desc.bindings);
}

export vk::PipelineShaderStageCreateInfo pipelineShaderStageCreateInfo(const PipelineShaderStageCreateDesc &desc) {
    return vk::PipelineShaderStageCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setStage(desc.stage)
            .setModule(desc.module)
            .setPName(desc.name)
            .setPSpecializationInfo(desc.specializationInfo);
}

export vk::PipelineLayoutCreateInfo pipelineLayoutCreateInfo(const PipelineLayoutCreateDesc &desc) {
    return vk::PipelineLayoutCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setSetLayouts(desc.setLayouts)
            .setPushConstantRanges(desc.pushConstantRanges);
}

export vk::ComputePipelineCreateInfo computePipelineCreateInfo(const ComputePipelineCreateDesc &desc) {
    return vk::ComputePipelineCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setStage(desc.stage)
            .setLayout(desc.layout)
            .setBasePipelineHandle(desc.basePipelineHandle)
            .setBasePipelineIndex(desc.basePipelineIndex);
}

export vk::CommandPoolCreateInfo commandPoolCreateInfo(const CommandPoolCreateDesc &desc) {
    return vk::CommandPoolCreateInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setQueueFamilyIndex(desc.queueFamilyIndex);
}

export vk::CommandBufferAllocateInfo commandBufferAllocateInfo(const CommandBufferAllocateDesc &desc) {
    return vk::CommandBufferAllocateInfo{}
            .setPNext(desc.pNext)
            .setCommandPool(desc.commandPool)
            .setLevel(desc.level)
            .setCommandBufferCount(desc.commandBufferCount);
}

export vk::CommandBufferBeginInfo commandBufferBeginInfo(const CommandBufferBeginDesc &desc) {
    return vk::CommandBufferBeginInfo{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setPInheritanceInfo(desc.inheritanceInfo);
}

export vk::SemaphoreSubmitInfo semaphoreSubmitInfo(const SemaphoreSubmitDesc &desc) {
    return vk::SemaphoreSubmitInfo{}
            .setPNext(desc.pNext)
            .setSemaphore(desc.semaphore)
            .setValue(desc.value)
            .setStageMask(desc.stageMask)
            .setDeviceIndex(desc.deviceIndex);
}

export vk::CommandBufferSubmitInfo commandBufferSubmitInfo(const CommandBufferSubmitDesc &desc) {
    return vk::CommandBufferSubmitInfo{}
            .setPNext(desc.pNext)
            .setCommandBuffer(desc.commandBuffer)
            .setDeviceMask(desc.deviceMask);
}

export vk::SubmitInfo2 submitInfo2(const SubmitDesc &desc) {
    return vk::SubmitInfo2{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setWaitSemaphoreInfos(desc.waitSemaphoreInfos)
            .setCommandBufferInfos(desc.commandBufferInfos)
            .setSignalSemaphoreInfos(desc.signalSemaphoreInfos);
}

export vk::PresentInfoKHR presentInfo(const PresentDesc &desc) {
    return vk::PresentInfoKHR{}
            .setPNext(desc.pNext)
            .setWaitSemaphores(desc.waitSemaphores)
            .setSwapchains(desc.swapchains)
            .setImageIndices(desc.imageIndices)
            .setPResults(desc.results);
}

export vk::SwapchainCreateInfoKHR swapchainCreateInfo(const SwapchainCreateDesc &desc) {
    return vk::SwapchainCreateInfoKHR{}
            .setPNext(desc.pNext)
            .setFlags(desc.flags)
            .setSurface(desc.surface)
            .setMinImageCount(desc.minImageCount)
            .setImageFormat(desc.imageFormat)
            .setImageColorSpace(desc.imageColorSpace)
            .setImageExtent(desc.imageExtent)
            .setImageArrayLayers(desc.imageArrayLayers)
            .setImageUsage(desc.imageUsage)
            .setImageSharingMode(desc.imageSharingMode)
            .setQueueFamilyIndices(desc.queueFamilyIndices)
            .setPreTransform(desc.preTransform)
            .setCompositeAlpha(desc.compositeAlpha)
            .setPresentMode(desc.presentMode)
            .setClipped(desc.clipped)
            .setOldSwapchain(desc.oldSwapchain);
}

export vk::DescriptorImageInfo descriptorImageInfo(const DescriptorImageDesc &desc) {
    return vk::DescriptorImageInfo{}
            .setSampler(desc.sampler)
            .setImageView(desc.imageView)
            .setImageLayout(desc.imageLayout);
}

export vk::WriteDescriptorSet writeDescriptorSet(const WriteDescriptorSetDesc &desc) {
    return vk::WriteDescriptorSet{}
            .setPNext(desc.pNext)
            .setDstSet(desc.dstSet)
            .setDstBinding(desc.dstBinding)
            .setDstArrayElement(desc.dstArrayElement)
            .setDescriptorType(desc.descriptorType)
            .setImageInfo(desc.imageInfo)
            .setBufferInfo(desc.bufferInfo)
            .setTexelBufferView(desc.texelBufferView)
            .setDescriptorCount(desc.descriptorCount);
}

export vk::BufferImageCopy2 bufferImageCopy2(const BufferImageCopy2Desc &desc) {
    return vk::BufferImageCopy2{}
            .setPNext(desc.pNext)
            .setBufferOffset(desc.bufferOffset)
            .setBufferRowLength(desc.bufferRowLength)
            .setBufferImageHeight(desc.bufferImageHeight)
            .setImageSubresource(imageSubresourceLayers(desc.imageSubresource))
            .setImageOffset(desc.imageOffset)
            .setImageExtent(desc.imageExtent);
}

export vk::CopyBufferToImageInfo2 copyBufferToImageInfo2(const CopyBufferToImage2Desc &desc) {
    return vk::CopyBufferToImageInfo2{}
            .setPNext(desc.pNext)
            .setSrcBuffer(desc.srcBuffer)
            .setDstImage(desc.dstImage)
            .setDstImageLayout(desc.dstImageLayout)
            .setRegions(desc.regions);
}

export vk::ImageBlit2 imageBlit2(const ImageBlit2Desc &desc) {
    return vk::ImageBlit2{}
            .setPNext(desc.pNext)
            .setSrcOffsets(desc.srcOffsets)
            .setSrcSubresource(imageSubresourceLayers(desc.srcSubresource))
            .setDstOffsets(desc.dstOffsets)
            .setDstSubresource(imageSubresourceLayers(desc.dstSubresource));
}

export vk::BlitImageInfo2 blitImageInfo2(const BlitImage2Desc &desc) {
    return vk::BlitImageInfo2{}
            .setPNext(desc.pNext)
            .setSrcImage(desc.srcImage)
            .setSrcImageLayout(desc.srcImageLayout)
            .setDstImage(desc.dstImage)
            .setDstImageLayout(desc.dstImageLayout)
            .setRegions(desc.regions)
            .setFilter(desc.filter);
}
