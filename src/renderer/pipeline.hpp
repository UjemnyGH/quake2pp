#pragma once
#ifndef _Q2PP_RENDERER_PIPELINE_
#define _Q2PP_RENDERER_PIPELINE_

#include "vulkanCore.hpp"

namespace q2pp {
  class GraphicsPipeline {
  private:
    bool mDepthTestEnabled;

    vk::Pipeline mPipeline;
    vk::PipelineLayout mPipelineLayout;
 
    vk::PipelineLayoutCreateInfo mPipelineLayoutInfo;

    std::vector<vk::PipelineShaderStageCreateInfo> mShaderStages;

    vk::PipelineInputAssemblyStateCreateInfo mInputAssemblyState;
    vk::PipelineRasterizationStateCreateInfo mRasterizationState;

    std::vector<vk::VertexInputAttributeDescription> mInputAttributes;
    std::vector<vk::VertexInputBindingDescription> mInputBindings;
    vk::PipelineVertexInputStateCreateInfo mVertexInputState;

    vk::PipelineColorBlendAttachmentState mColorAttachment;
    vk::PipelineColorBlendStateCreateInfo mColorBlendState;

    vk::PipelineViewportStateCreateInfo mViewportState;
    vk::PipelineDepthStencilStateCreateInfo mDepthState;
    vk::PipelineMultisampleStateCreateInfo mMultisamplingState;

    vk::PipelineRenderingCreateInfo mRenderingInfo;

    vk::GraphicsPipelineCreateInfo mPipelineInfo;

    std::vector<vk::Format> mColorAttachmentFormats;

  public:
    GraphicsPipeline();

    GraphicsPipeline& addInputAttribute(vk::VertexInputAttributeDescription desc);

    GraphicsPipeline& addInputBinding(vk::VertexInputBindingDescription desc);

    GraphicsPipeline& clearInput();

    GraphicsPipeline& setColorAttachmentFormats(std::vector<vk::Format> const &rFormat);

    GraphicsPipeline& addShaderStage(vk::PipelineShaderStageCreateInfo const &rShaderStage);
    
    GraphicsPipeline& clearShaderStages();

    GraphicsPipeline& createLayout(std::vector<vk::DescriptorSetLayout> const &rLayouts, std::vector<vk::PushConstantRange> const &rPushConstants);

    GraphicsPipeline& createPipeline(bool enableBlend, bool enableDepthTest = false);

    vk::Pipeline getPipeline();

    vk::PipelineLayout getPipelineLayout();

    std::vector<vk::VertexInputAttributeDescription>& getInputAttributes();

    std::vector<vk::VertexInputBindingDescription>& getInputBindings();

    std::vector<vk::Format>& getColorAttachmentFormats();

    bool hasDepthTestEnabled();

    GraphicsPipeline& destroy();
  };
}

#endif
