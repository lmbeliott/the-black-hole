//
// Created by Victor  on 08/05/2026.
//

module;
#include <vulkan/vulkan.hpp>
export module vulkan.common;

export void check(const vk::Result result) {
    if (result != vk::Result::eSuccess) {
        throw std::runtime_error(vk::to_string(result));
    }
}

export void swapchain_check(const vk::Result result, bool &updateSwapchain) {
    if (result == vk::Result::eSuboptimalKHR) {
        updateSwapchain = true;
        return;
    }
    check(result);
}
