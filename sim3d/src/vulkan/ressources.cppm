//
// Created by Victor  on 08/05/2026.
//

module;
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#include <vma/vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>
export module vulkan.ressources;
import vulkan.context;
import vulkan.common;
import vulkan.init;


export class CommandPoolHandle {
private:
    vk::CommandPool commandPool;
    vk::Device device;

    void destroy() noexcept {
        if (commandPool) {
            device.destroyCommandPool(commandPool);
        }
    }

public:
    CommandPoolHandle(vk::CommandPool commandPool, const vk::Device &device)
        : commandPool(commandPool), device(device) {
    }

    ~CommandPoolHandle() { destroy(); }

    CommandPoolHandle(CommandPoolHandle &&other) noexcept
        : commandPool(other.commandPool), device(other.device) {
        other.commandPool = nullptr;
    }

    CommandPoolHandle &operator=(CommandPoolHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            commandPool = other.commandPool;
            device = other.device;
            other.commandPool = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::CommandPool get() const { return commandPool; }
};


export class BufferHandle {
private:
    vk::Buffer buffer;
    VmaAllocation allocation;
    VmaAllocator allocator;

    void destroy() noexcept {
        if (buffer) {
            vmaDestroyBuffer(allocator, buffer, allocation);
        }
    }

public:
    BufferHandle(vk::Buffer buffer, VmaAllocation allocation, const VmaAllocator &allocator)
        : buffer(buffer), allocation(allocation), allocator(allocator) {
    }

    ~BufferHandle() { destroy(); }

    BufferHandle(BufferHandle &&other) noexcept
        : buffer(other.buffer), allocation(other.allocation), allocator(other.allocator) {
        other.buffer = nullptr;
        other.allocation = nullptr;
    }

    BufferHandle &operator=(BufferHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            buffer = other.buffer;
            allocation = other.allocation;
            allocator = other.allocator;
            other.buffer = nullptr;
            other.allocation = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::Buffer get() const { return buffer; }
    [[nodiscard]] VmaAllocation getAllocation() const { return allocation; }
};


export class PipelineHandle {
private:
    vk::Pipeline pipeline;
    vk::PipelineLayout layout;
    vk::Device device;

    void destroy() noexcept {
        if (pipeline) {
            device.destroyPipeline(pipeline);
        }
        if (layout) {
            device.destroyPipelineLayout(layout);
        }
    }

public:
    PipelineHandle(vk::Pipeline pipeline, vk::PipelineLayout layout, const vk::Device &device)
        : pipeline(pipeline), layout(layout), device(device) {
    }

    ~PipelineHandle() { destroy(); }

    PipelineHandle(PipelineHandle &&other) noexcept
        : pipeline(other.pipeline), layout(other.layout), device(other.device) {
        other.pipeline = nullptr;
        other.layout = nullptr;
    }

    PipelineHandle &operator=(PipelineHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            pipeline = other.pipeline;
            layout = other.layout;
            device = other.device;
            other.pipeline = nullptr;
            other.layout = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::Pipeline get() const { return pipeline; }
    [[nodiscard]] vk::PipelineLayout getLayout() const { return layout; }
};


export class ShaderModuleHandle {
private:
    vk::ShaderModule shaderModule;
    vk::Device device;

    void destroy() noexcept {
        if (shaderModule) {
            device.destroyShaderModule(shaderModule);
        }
    }

public:
    ShaderModuleHandle(vk::ShaderModule shaderModule, const vk::Device &device)
        : shaderModule(shaderModule), device(device) {
    }

    ~ShaderModuleHandle() { destroy(); }

    ShaderModuleHandle(ShaderModuleHandle &&other) noexcept
        : shaderModule(other.shaderModule), device(other.device) {
        other.shaderModule = nullptr;
    }

    ShaderModuleHandle &operator=(ShaderModuleHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            shaderModule = other.shaderModule;
            device = other.device;
            other.shaderModule = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::ShaderModule get() const { return shaderModule; }
};


export class SamplerHandle {
private:
    vk::Sampler sampler;
    vk::Device device;

    void destroy() noexcept {
        if (sampler) {
            device.destroySampler(sampler);
        }
    }

public:
    SamplerHandle(vk::Sampler sampler, const vk::Device &device)
        : sampler(sampler), device(device) {
    }

    ~SamplerHandle() { destroy(); }

    SamplerHandle(SamplerHandle &&other) noexcept
        : sampler(other.sampler), device(other.device) {
        other.sampler = nullptr;
    }

    SamplerHandle &operator=(SamplerHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            sampler = other.sampler;
            device = other.device;
            other.sampler = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::Sampler get() const { return sampler; }
};


export class DescriptorSetLayoutHandle {
private:
    vk::DescriptorSetLayout layout;
    vk::Device device;

    void destroy() noexcept {
        if (layout) {
            device.destroyDescriptorSetLayout(layout);
        }
    }

public:
    DescriptorSetLayoutHandle(vk::DescriptorSetLayout layout, const vk::Device &device)
        : layout(layout), device(device) {
    }

    ~DescriptorSetLayoutHandle() { destroy(); }

    DescriptorSetLayoutHandle(DescriptorSetLayoutHandle &&other) noexcept
        : layout(other.layout), device(other.device) {
        other.layout = nullptr;
    }

    DescriptorSetLayoutHandle &operator=(DescriptorSetLayoutHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            layout = other.layout;
            device = other.device;
            other.layout = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::DescriptorSetLayout get() const { return layout; }
};


export class ImageHandle {
private:
    vk::Image image;
    vk::ImageView view;
    VmaAllocation allocation;
    vk::Device device;
    VmaAllocator allocator;

    void destroy() noexcept {
        if (image) {
            device.destroyImageView(view);
            vmaDestroyImage(allocator, image, allocation);
        }
    }

public:
    ImageHandle(vk::Image image, vk::ImageView view, VmaAllocation allocation, const vk::Device &device,
                const VmaAllocator &allocator) : image(image), view(view), allocation(allocation), device(device),
                                                 allocator(allocator) {
    }

    ~ImageHandle() {
        destroy();
    }

    ImageHandle(ImageHandle &&other) noexcept
        : image(other.image), view(other.view), allocation(other.allocation),
          device(other.device), allocator(other.allocator) {
        other.image = nullptr;
        other.view = nullptr;
        other.allocation = nullptr;
    }

    ImageHandle &operator=(ImageHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            image = other.image;
            view = other.view;
            allocation = other.allocation;
            device = other.device;
            allocator = other.allocator;
            other.image = nullptr;
            other.view = nullptr;
            other.allocation = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::Image get() const { return image; }
    [[nodiscard]] vk::ImageView getView() const { return view; }
};


export class SemaphoreHandle {
private:
    vk::Semaphore semaphore;
    vk::Device device;

    void destroy() noexcept {
        if (semaphore) {
            device.destroySemaphore(semaphore);
        }
    }

public:
    SemaphoreHandle(vk::Semaphore semaphore, const vk::Device &device)
        : semaphore(semaphore), device(device) {
    }

    ~SemaphoreHandle() { destroy(); }

    SemaphoreHandle(SemaphoreHandle &&other) noexcept
        : semaphore(other.semaphore), device(other.device) {
        other.semaphore = nullptr;
    }

    SemaphoreHandle &operator=(SemaphoreHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            semaphore = other.semaphore;
            device = other.device;
            other.semaphore = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::Semaphore get() const { return semaphore; }
};


export class FenceHandle {
private:
    vk::Fence fence;
    vk::Device device;

    void destroy() noexcept {
        if (fence) {
            device.destroyFence(fence);
        }
    }

public:
    FenceHandle(vk::Fence fence, const vk::Device &device)
        : fence(fence), device(device) {
    }

    ~FenceHandle() { destroy(); }

    FenceHandle(FenceHandle &&other) noexcept
        : fence(other.fence), device(other.device) {
        other.fence = nullptr;
    }

    FenceHandle &operator=(FenceHandle &&other) noexcept {
        if (this != &other) {
            destroy();
            fence = other.fence;
            device = other.device;
            other.fence = nullptr;
        }
        return *this;
    }

    [[nodiscard]] vk::Fence get() const { return fence; }

    void wait(uint64_t timeout = std::numeric_limits<uint64_t>::max()) const {
        if (fence) {
            check(device.waitForFences(1, &fence, VK_TRUE, timeout));
        }
    }

    void reset() const {
        if (fence) {
            check(device.resetFences(1, &fence));
        }
    }
};


export class ResourceAllocator {
private:
    Context &context;

public:
    explicit ResourceAllocator(Context &context) : context(context) {
    }

    [[nodiscard]] ImageHandle createImage(const vk::ImageCreateInfo &imageCI,
                                          vk::ImageViewCreateInfo &viewCI) const {
        vk::Image image;
        vk::ImageView view;
        VmaAllocation allocation;
        VmaAllocationCreateInfo allocCI{
            .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };
        check(static_cast<vk::Result>(vmaCreateImage(
            context.allocator(),
            reinterpret_cast<const VkImageCreateInfo *>(&imageCI),
            &allocCI,
            reinterpret_cast<VkImage *>(&image),
            &allocation,
            nullptr
        )));
        viewCI.setImage(image);
        check(context.device().createImageView(&viewCI, nullptr, &view));
        return ImageHandle(image, view, allocation, context.device(), context.allocator());
    }

    [[nodiscard]] std::vector<ImageHandle> createImages(const vk::ImageCreateInfo &imageCI,
                                                        vk::ImageViewCreateInfo &viewCI, const unsigned int count)
    const {
        std::vector<ImageHandle> handles{};

        for (auto i = 0u; i < count; ++i) {
            handles.push_back(createImage(imageCI, viewCI));
        }

        return handles;
    }

    [[nodiscard]] CommandPoolHandle createCommandPool() const {
        vk::CommandPool commandPool;
        auto commandPoolCI = commandPoolCreateInfo(CommandPoolCreateDesc{
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = context.queue().queueFamilyIndex
        });

        check(context.device().createCommandPool(&commandPoolCI, nullptr, &commandPool));
        return CommandPoolHandle(commandPool, context.device());
    }

    [[nodiscard]] BufferHandle createBuffer(const vk::BufferCreateInfo &bufferCI,
                                            const VmaAllocationCreateInfo &allocCI) const {
        vk::Buffer buffer;
        VmaAllocation allocation;

        check(static_cast<vk::Result>(vmaCreateBuffer(
            context.allocator(),
            reinterpret_cast<const VkBufferCreateInfo *>(&bufferCI),
            &allocCI,
            reinterpret_cast<VkBuffer *>(&buffer),
            &allocation,
            nullptr
        )));

        return BufferHandle(buffer, allocation, context.allocator());
    }

    [[nodiscard]] PipelineHandle createGraphicsPipeline(const vk::PipelineLayoutCreateInfo &layoutCI,
                                                        vk::GraphicsPipelineCreateInfo &pipelineCI,
                                                        vk::PipelineCache cache = nullptr) const {
        vk::PipelineLayout layout;
        check(context.device().createPipelineLayout(&layoutCI, nullptr, &layout));

        pipelineCI.setLayout(layout);

        vk::Pipeline pipeline;
        auto result = context.device().createGraphicsPipelines(cache, 1, &pipelineCI, nullptr, &pipeline);
        check(result);

        return PipelineHandle(pipeline, layout, context.device());
    }

    [[nodiscard]] PipelineHandle createComputePipeline(const vk::PipelineLayoutCreateInfo &layoutCI,
                                                       vk::ComputePipelineCreateInfo &pipelineCI,
                                                       vk::PipelineCache cache = nullptr) const {
        vk::PipelineLayout layout;
        check(context.device().createPipelineLayout(&layoutCI, nullptr, &layout));

        pipelineCI.setLayout(layout);

        vk::Pipeline pipeline;
        auto result = context.device().createComputePipelines(cache, 1, &pipelineCI, nullptr, &pipeline);
        check(result);

        return PipelineHandle(pipeline, layout, context.device());
    }

    [[nodiscard]] ShaderModuleHandle createShaderModule(const std::vector<uint32_t> &code) const {
        vk::ShaderModuleCreateInfo createInfo{};
        createInfo.setCodeSize(code.size() * sizeof(uint32_t));
        createInfo.setPCode(code.data());

        vk::ShaderModule shaderModule;
        check(context.device().createShaderModule(&createInfo, nullptr, &shaderModule));

        return ShaderModuleHandle(shaderModule, context.device());
    }

    [[nodiscard]] SamplerHandle createSampler(const vk::SamplerCreateInfo &samplerCI) const {
        vk::Sampler sampler;
        check(context.device().createSampler(&samplerCI, nullptr, &sampler));

        return SamplerHandle(sampler, context.device());
    }

    [[nodiscard]] DescriptorSetLayoutHandle createDescriptorSetLayout(
        const vk::DescriptorSetLayoutCreateInfo &layoutCI) const {
        vk::DescriptorSetLayout layout;
        check(context.device().createDescriptorSetLayout(&layoutCI, nullptr, &layout));

        return DescriptorSetLayoutHandle(layout, context.device());
    }

    ResourceAllocator(const ResourceAllocator &) = delete;

    ResourceAllocator &operator=(const ResourceAllocator &) = delete;

    ResourceAllocator(ResourceAllocator &&) = delete;

    ResourceAllocator &operator=(ResourceAllocator &&) = delete;
};
