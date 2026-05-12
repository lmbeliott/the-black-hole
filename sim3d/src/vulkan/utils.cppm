//
// Created by Victor  on 08/05/2026.
//

module;
#include <vulkan/vulkan.hpp>
export module vulkan.utils;
import vulkan.ressources;
import vulkan.common;
import vulkan.init;

export enum class ImageUsage {
    ComputeShaderWrite,
    ComputeShaderRead,
    TransferRead,
    TransferWrite,
    Presentation,
    SwapchainWait,
    Undefined,
};

export class BarrierState {
public:
    vk::ImageLayout imageLayout;
    vk::PipelineStageFlagBits2 pipelineStage;
    vk::AccessFlagBits2 accessMask;

    BarrierState(ImageUsage usage) {
        switch (usage) {
            case ImageUsage::ComputeShaderWrite:
                imageLayout = vk::ImageLayout::eGeneral;
                pipelineStage = vk::PipelineStageFlagBits2::eComputeShader;
                accessMask = vk::AccessFlagBits2::eShaderWrite;
                break;
            case ImageUsage::ComputeShaderRead:
                imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
                pipelineStage = vk::PipelineStageFlagBits2::eComputeShader;
                accessMask = vk::AccessFlagBits2::eShaderRead;
                break;

            case ImageUsage::TransferRead:
                imageLayout = vk::ImageLayout::eTransferSrcOptimal;
                pipelineStage = vk::PipelineStageFlagBits2::eAllTransfer;
                accessMask = vk::AccessFlagBits2::eTransferRead;
                break;
            case ImageUsage::TransferWrite:
                imageLayout = vk::ImageLayout::eTransferDstOptimal;
                pipelineStage = vk::PipelineStageFlagBits2::eAllTransfer;
                accessMask = vk::AccessFlagBits2::eTransferWrite;
                break;
            case ImageUsage::Presentation:
                imageLayout = vk::ImageLayout::ePresentSrcKHR;
                pipelineStage = vk::PipelineStageFlagBits2::eBottomOfPipe;
                accessMask = vk::AccessFlagBits2::eNone;
                break;
            case ImageUsage::SwapchainWait:
                imageLayout = vk::ImageLayout::eUndefined;
                pipelineStage = vk::PipelineStageFlagBits2::eBottomOfPipe;
                accessMask = vk::AccessFlagBits2::eNone;


            case ImageUsage::Undefined:
                imageLayout = vk::ImageLayout::eUndefined;
                pipelineStage = vk::PipelineStageFlagBits2::eNone;
                accessMask = vk::AccessFlagBits2::eNone;
                break;
            default:
                std::unreachable();
        }
    }
};

export void submitMemoryBarrier(vk::CommandBuffer cmdBuffer, vk::Image image, ImageUsage srcUsage,
                                ImageUsage dstUsage
) {
    auto srcState = BarrierState(srcUsage);
    auto dstState = BarrierState(dstUsage);


    auto barrierDesc = ImageMemoryBarrier2Desc{
        .srcStageMask = srcState.pipelineStage, .srcAccessMask = srcState.accessMask,
        .dstStageMask = dstState.pipelineStage, .dstAccessMask = dstState.accessMask, .oldLayout = srcState.imageLayout,
        .newLayout = dstState.imageLayout,
        .image = image,
        .subresourceRange = {
            .aspectMask = vk::ImageAspectFlagBits::eColor, .baseMipLevel = 0, .levelCount = vk::RemainingMipLevels,
            .baseArrayLayer = 0, .layerCount = vk::RemainingArrayLayers
        },
    };
    auto barrier = imageMemoryBarrier2(barrierDesc);
    auto barrierDependencyInfo = vk::DependencyInfo{}.setImageMemoryBarriers(barrier);
    cmdBuffer.pipelineBarrier2(barrierDependencyInfo);
}
