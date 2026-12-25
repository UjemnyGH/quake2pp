#include "pipeline.hpp"

q2pp::GraphicsPipeline::GraphicsPipeline() {
  mPipelineInfo = vk::GraphicsPipelineCreateInfo();
  
  mColorAttachmentFormats = {};
}


q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::addInputAttribute(vk::VertexInputAttributeDescription desc) {
  mInputAttributes.push_back(desc);

  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::addInputBinding(vk::VertexInputBindingDescription desc) {
  mInputBindings.push_back(desc);

  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::clearInput() {
  mInputAttributes.clear();
  mInputBindings.clear();

  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::setColorAttachmentFormats(std::vector<vk::Format> const &rFormat) {
  mColorAttachmentFormats.clear();
  mColorAttachmentFormats.insert(mColorAttachmentFormats.cbegin(), rFormat.begin(), rFormat.end());
  
  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::addShaderStage(vk::PipelineShaderStageCreateInfo const &rShaderStage) {
  mShaderStages.push_back(rShaderStage);

  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::clearShaderStages() {
  mShaderStages.clear();

  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::createLayout(std::vector<vk::DescriptorSetLayout> const &rLayouts, std::vector<vk::PushConstantRange> const &rPushConstants) {
  mPipelineLayoutInfo
    .setPushConstantRangeCount((uint32_t)rPushConstants.size())
    .setSetLayoutCount((uint32_t)rLayouts.size())
    .setPPushConstantRanges(rPushConstants.data())
    .setPSetLayouts(rLayouts.data());

  mPipelineLayout = Vulkan::device().createPipelineLayout(mPipelineLayoutInfo);

  return *this;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::createPipeline(bool enableBlend, bool enableDepthTest) {
  mDepthTestEnabled = enableDepthTest;

  mInputAssemblyState
    .setPrimitiveRestartEnable(vk::False)
    .setTopology(vk::PrimitiveTopology::eTriangleList);

  mRasterizationState
    .setCullMode(vk::CullModeFlagBits::eNone)
    .setPolygonMode(vk::PolygonMode::eFill)
    .setLineWidth(1.0f)
    .setFrontFace(vk::FrontFace::eClockwise)
    .setRasterizerDiscardEnable(vk::False)
    .setDepthBiasEnable(vk::False)
    .setDepthClampEnable(vk::False);

  mColorAttachment
    .setBlendEnable(enableBlend ? vk::True : vk::False)
    .setColorBlendOp(vk::BlendOp::eAdd)
    .setAlphaBlendOp(vk::BlendOp::eAdd)
    .setDstAlphaBlendFactor(vk::BlendFactor::eOneMinusSrcAlpha)
    .setSrcAlphaBlendFactor(vk::BlendFactor::eSrcAlpha)
    .setDstColorBlendFactor(vk::BlendFactor::eZero)
    .setSrcColorBlendFactor(vk::BlendFactor::eOne)
    .setColorWriteMask(vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA);

  mColorBlendState
    .setLogicOpEnable(vk::False)
    .setLogicOp(vk::LogicOp::eCopy)
    .setAttachmentCount(1)
    .setPAttachments(&mColorAttachment)
    .setBlendConstants({0.0f, 0.0f, 0.0f, 0.0f});

  mViewportState
    .setViewportCount(1)
    .setScissorCount(1);

  mDepthState
    .setDepthTestEnable(enableDepthTest ? vk::True : vk::False)
    .setDepthWriteEnable(enableDepthTest ? vk::True : vk::False)
    .setDepthCompareOp(enableDepthTest ? vk::CompareOp::eLess : vk::CompareOp::eAlways)
    .setDepthBoundsTestEnable(vk::False)
    .setMinDepthBounds(0.0f)
    .setMaxDepthBounds(1.0f)
    .setStencilTestEnable(vk::False)
    .setBack({})
    .setFront({});
  
  mMultisamplingState
    .setRasterizationSamples(vk::SampleCountFlagBits::e1);

  vk::DynamicState dynamicStates[2] = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };

  vk::PipelineDynamicStateCreateInfo dynamicStateInfo{};
  dynamicStateInfo
    .setDynamicStateCount(2)
    .setPDynamicStates(dynamicStates);

  mVertexInputState
    .setVertexAttributeDescriptionCount((uint32_t)mInputAttributes.size())
    .setVertexBindingDescriptionCount((uint32_t)mInputBindings.size())
    .setPVertexAttributeDescriptions(mInputAttributes.data())
    .setPVertexBindingDescriptions(mInputBindings.data());

  mRenderingInfo
    .setViewMask(0)
    .setColorAttachmentCount((uint32_t)mColorAttachmentFormats.size())
    .setPColorAttachmentFormats(mColorAttachmentFormats.data())
    .setDepthAttachmentFormat(enableDepthTest ? Vulkan::depthFormat() : vk::Format::eUndefined)
    .setStencilAttachmentFormat(vk::Format::eUndefined);

  mPipelineInfo
    .setPNext((vk::PipelineRenderingCreateInfo)mRenderingInfo)
    .setPStages(mShaderStages.data())
    .setStageCount((uint32_t)mShaderStages.size())
    .setBasePipelineHandle(nullptr)
    .setBasePipelineIndex(-1)
    .setLayout(mPipelineLayout)
    .setSubpass(0)
    .setRenderPass(nullptr)
    .setPInputAssemblyState(&mInputAssemblyState)
    .setPRasterizationState(&mRasterizationState)
    .setPColorBlendState(&mColorBlendState)
    .setPViewportState(&mViewportState)
    .setPDepthStencilState(&mDepthState)
    .setPMultisampleState(&mMultisamplingState)
    .setPDynamicState(&dynamicStateInfo)
    .setPVertexInputState(&mVertexInputState);

  mPipeline = Vulkan::device().createGraphicsPipeline(nullptr, mPipelineInfo).value;

  return *this;
}

vk::Pipeline q2pp::GraphicsPipeline::getPipeline() {
  return mPipeline;
}

vk::PipelineLayout q2pp::GraphicsPipeline::getPipelineLayout() {
  return mPipelineLayout;
}

std::vector<vk::VertexInputAttributeDescription>& q2pp::GraphicsPipeline::getInputAttributes() {
  return mInputAttributes;
}

std::vector<vk::VertexInputBindingDescription>& q2pp::GraphicsPipeline::getInputBindings() {
  return mInputBindings;
}

std::vector<vk::Format>& q2pp::GraphicsPipeline::getColorAttachmentFormats() {
  return mColorAttachmentFormats;
}

bool q2pp::GraphicsPipeline::hasDepthTestEnabled() {
  return mDepthTestEnabled;
}

q2pp::GraphicsPipeline& q2pp::GraphicsPipeline::destroy() {
  Vulkan::device().destroyPipeline(mPipeline);
  Vulkan::device().destroyPipelineLayout(mPipelineLayout);

  return *this;
}
