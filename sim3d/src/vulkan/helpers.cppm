//
// Created by Victor  on 05/05/2026.
//
module;

#include <vulkan/vulkan.hpp>
#include <iostream>


export module vulkan.helpers;
import vulkan.common;
import vulkan.init;


export vk::CommandBuffer beginSingleTimeCommands(vk::Device device, vk::CommandPool pool) {
    auto cmd = device.allocateCommandBuffers(
        commandBufferAllocateInfo(CommandBufferAllocateDesc{.commandPool = pool})
    ).front();

    cmd.begin(commandBufferBeginInfo(CommandBufferBeginDesc{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
    }));

    return cmd;
}

export void endSingleTimeCommands(vk::Device device, vk::CommandPool pool,
                           vk::Queue queue, vk::CommandBuffer cmd) {
    cmd.end();
    queue.submit(vk::SubmitInfo{}.setCommandBuffers(cmd));
    queue.waitIdle();
    device.freeCommandBuffers(pool, cmd);
}

export vk::CommandPool createCommandPool(vk::Device device,unsigned int queueFamilyIndex) {
    vk::CommandPool commandPool;

    auto commandPoolCI = commandPoolCreateInfo(CommandPoolCreateDesc{
        .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = queueFamilyIndex
    });
    check(device.createCommandPool(&commandPoolCI, nullptr, &commandPool));
    return commandPool;
}
