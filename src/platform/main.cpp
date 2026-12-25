#include <iostream>
#include "../renderer/vulkanCore.hpp"
#include "../renderer/window.hpp"
#include "../renderer/vulkanCommon.hpp"
#include "../renderer/image.hpp"
#include "../renderer/pipeline.hpp"
#include "../renderer/shader.hpp"
#include "../renderer/buffer.hpp"
#include <cmath>

class Wnd : public q2pp::Window {
public:
  q2pp::GraphicsPipeline pipeline;
  q2pp::Shader vs, fs;
  q2pp::Buffer buffer;
  q2pp::Buffer uniform;

  vk::CommandPool cmdPool;
  std::vector<vk::CommandBuffer> cmd;

  vk::DescriptorPool descPool;
  vk::DescriptorSet descSet;

  std::vector<float> vertices = {
    0.0f, -0.5f, 1.0f, 0.0f, 0.0f,
    0.5f, 0.5f, 0.0f, 1.0f, 0.0f,
    -0.5f, 0.5f, 0.0f, 0.0f, 1.0f
  };

  virtual void start() override {
    cmdPool = q2pp::createCommandPool(true, q2pp::Vulkan::graphicsQueueIndex());
    
    for(size_t i = 0; i < getSwapchainImages().size(); i++) {
      cmd.push_back(q2pp::allocateCommandBuffer(cmdPool));
    }

    vs.createShader("../shaders/basic_vert.spv", vk::ShaderStageFlagBits::eVertex, 
        {vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eUniformBuffer, 1, vk::ShaderStageFlagBits::eVertex)});
    fs.createShader("../shaders/basic_frag.spv", vk::ShaderStageFlagBits::eFragment, {});

    pipeline
      .addInputBinding(vk::VertexInputBindingDescription(0, 5 * sizeof(float)))
      .addInputAttribute(vk::VertexInputAttributeDescription(0, 0, vk::Format::eR32G32Sfloat, 0))
      .addInputAttribute(vk::VertexInputAttributeDescription(1, 0, vk::Format::eR32G32B32Sfloat, sizeof(float) * 2))
      .setColorAttachmentFormats({q2pp::Vulkan::surfaceFormat().format})
      .addShaderStage(vs.getShaderStageInfo())
      .addShaderStage(fs.getShaderStageInfo())
      .createLayout({vs.getSetLayout(), fs.getSetLayout()}, {})
      .createPipeline(true);

    uniform.create(sizeof(float), vk::BufferUsageFlagBits::eUniformBuffer, vk::MemoryPropertyFlagBits::eHostCoherent | vk::MemoryPropertyFlagBits::eHostVisible);

    descPool = q2pp::createDescriptorPool({vk::DescriptorPoolSize(vs.getBindings()[0].descriptorType, vs.getBindings()[0].descriptorCount)}, 1);
    descSet = q2pp::allocateDescriptorSets(descPool, {vs.getSetLayout()})[0];

    vk::DescriptorBufferInfo bufInfo{};
    bufInfo
      .setBuffer(uniform.getBuffer())
      .setOffset(0)
      .setRange(VK_WHOLE_SIZE);

    vk::WriteDescriptorSet writeSet{};
    writeSet
      .setDescriptorCount(1)
      .setDstBinding(0)
      .setDstSet(descSet)
      .setPBufferInfo(&bufInfo)
      .setDescriptorType(vk::DescriptorType::eUniformBuffer)
      .setDstArrayElement(0);

    q2pp::Vulkan::device().updateDescriptorSets(1, &writeSet, 0, nullptr);

    buffer.createVertexBuffer(cmdPool, q2pp::Vulkan::graphicsQueue(), vertices.data(), vertices.size() * sizeof(vertices[0]));
  }

  float counter = 0.0;

  virtual void update(uint32_t imageIndex, VkFence const &rFence, VkSemaphore const &rImageAcquired, VkSemaphore const &rRendered) override { 
    (void)imageIndex; (void)rFence; (void)rImageAcquired; (void)rRendered;

    if(isWindowResized()) {
      q2pp::Vulkan::device().freeCommandBuffers(cmdPool, (uint32_t)cmd.size(), cmd.data());
      cmd.clear();

      for(size_t i = 0; i < getSwapchainImages().size(); i++) {
        cmd.push_back(q2pp::allocateCommandBuffer(cmdPool));
      }
    }

    q2pp::beginCommandBuffer(cmd[getFrameSync()], false);

    counter += 0.01f;
    float s = std::sin(counter) + 0.5f;
    void *tmp;
    uniform.map(&tmp, 0);
    std::memcpy(tmp, &s, sizeof(float));
    uniform.unmap();

    q2pp::Image image;
    image
      .fetchExternal(q2pp::Vulkan::surfaceFormat().format, vk::Extent3D((uint32_t)getWidth(), (uint32_t)getHeight(), 1), getCurrentSwapchainImage())
      .transition(cmd[getFrameSync()], vk::ImageLayout::eColorAttachmentOptimal, vk::AccessFlagBits2::eColorAttachmentWrite, vk::PipelineStageFlagBits2::eColorAttachmentOutput);

    vk::RenderingAttachmentInfo attInfo{};
    attInfo
      .setImageLayout(vk::ImageLayout::eColorAttachmentOptimal)
      .setImageView(image.getImageView())
      .setClearValue(vk::ClearValue(vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f)))
      .setLoadOp(vk::AttachmentLoadOp::eClear)
      .setStoreOp(vk::AttachmentStoreOp::eStore);

    vk::RenderingInfo beginRendInfo{};
    beginRendInfo
      .setViewMask(0)
      .setLayerCount(1)
      .setPStencilAttachment(nullptr)
      .setRenderArea(vk::Rect2D({0, 0}, vk::Extent2D((uint32_t)getWidth(), (uint32_t)getHeight())))
      .setColorAttachmentCount(1)
      .setPColorAttachments(&attInfo);

    cmd[getFrameSync()].beginRendering(beginRendInfo);

    cmd[getFrameSync()].bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.getPipeline());

    vk::Viewport vp{0.0f, 0.0f, (float)getWidth(), (float)getHeight(), 0.0f, 1.0f};
    vk::Rect2D scissor{{0, 0}, vk::Extent2D((uint32_t)getWidth(), (uint32_t)getHeight())};

    cmd[getFrameSync()].setViewport(0, 1, &vp);
    cmd[getFrameSync()].setScissor(0, 1, &scissor);

    vk::DeviceSize offset = 0;
    cmd[getFrameSync()].bindVertexBuffers(0, 1, &buffer.getBuffer(), &offset);
    cmd[getFrameSync()].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline.getPipelineLayout(), 0, 1, &descSet, 0, nullptr);
    
    cmd[getFrameSync()].draw((uint32_t)(vertices.size() / 5), 1, 0, 0);

    cmd[getFrameSync()].endRendering();

    image.transition(cmd[getFrameSync()], vk::ImageLayout::ePresentSrcKHR, vk::AccessFlagBits2::eNone, vk::PipelineStageFlagBits2::eBottomOfPipe);

    cmd[getFrameSync()].end();

    q2pp::submitCommandBuffer(q2pp::Vulkan::graphicsQueue(), cmd[getFrameSync()], rFence, rImageAcquired, rRendered);

    image.destroy();
  }

  virtual void lateUpdate() override {}

  virtual void end() override {
    vs.destroy();
    fs.destroy();
    pipeline.destroy();
    q2pp::Vulkan::device().freeCommandBuffers(cmdPool, (uint32_t)cmd.size(), cmd.data());
    q2pp::Vulkan::device().destroyCommandPool(cmdPool);
  }
};

int main() {
  Wnd wnd;
  (void)wnd.run(800, 600);

  return 0;
}
