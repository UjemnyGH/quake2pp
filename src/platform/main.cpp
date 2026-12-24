#include <iostream>
#include "../renderer/vulkanCore.hpp"
#include "../renderer/window.hpp"
#include "../renderer/vulkanCommon.hpp"
#include "../renderer/image.hpp"
#include "../renderer/pipeline.hpp"
#include "../renderer/shader.hpp"

class Wnd : public q2pp::Window {
public:
  q2pp::GraphicsPipeline pipeline;
  q2pp::Shader vs, fs;

  vk::CommandPool cmdPool;
  vk::CommandBuffer cmd[2];

  virtual void start() override {
    cmdPool = q2pp::createCommandPool(true, q2pp::Vulkan::graphicsQueueIndex());
    cmd[0] = q2pp::allocateCommandBuffer(cmdPool);
    cmd[1] = q2pp::allocateCommandBuffer(cmdPool);

    vs.createShader("../shaders/basic_vert.spv", vk::ShaderStageFlagBits::eVertex, {});
    fs.createShader("../shaders/basic_frag.spv", vk::ShaderStageFlagBits::eFragment, {});

    pipeline
      .setColorAttachmentFormat({q2pp::Vulkan::surfaceFormat().format})
      .addShaderStage(vs.getShaderStageInfo())
      .addShaderStage(fs.getShaderStageInfo())
      .createLayout({vs.getSetLayout(), fs.getSetLayout()}, {})
      .build(true);
  }

  virtual void update(uint32_t imageIndex, VkFence const &rFence, VkSemaphore const &rImageAcquired, VkSemaphore const &rRendered) override { 
    (void)imageIndex; (void)rFence; (void)rImageAcquired; (void)rRendered;

    //q2pp::Vulkan::device().resetCommandPool(cmdPool);

    q2pp::beginCommandBuffer(cmd[imageIndex % 2], false);

    q2pp::Image image;
    image
      .fetchExternal(q2pp::Vulkan::surfaceFormat().format, vk::Extent3D((uint32_t)getWidth(), (uint32_t)getHeight(), 1), getCurrentSwapchainImage())
      .transition(cmd[imageIndex % 2], vk::ImageLayout::eColorAttachmentOptimal, vk::AccessFlagBits2::eColorAttachmentWrite, vk::PipelineStageFlagBits2::eColorAttachmentOutput);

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

    cmd[imageIndex % 2].beginRendering(beginRendInfo);

    cmd[imageIndex % 2].bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.getPipeline());

    vk::Viewport vp{0.0f, 0.0f, (float)getWidth(), (float)getHeight(), 0.0f, 1.0f};
    vk::Rect2D scissor{{0, 0}, vk::Extent2D((uint32_t)getWidth(), (uint32_t)getHeight())};

    cmd[imageIndex % 2].setViewport(0, 1, &vp);
    cmd[imageIndex % 2].setScissor(0, 1, &scissor);

    cmd[imageIndex % 2].draw(3, 1, 0, 0);

    cmd[imageIndex % 2].endRendering();

    image.transition(cmd[imageIndex % 2], vk::ImageLayout::ePresentSrcKHR, vk::AccessFlagBits2::eNone, vk::PipelineStageFlagBits2::eBottomOfPipe);

    cmd[imageIndex % 2].end();

    q2pp::submitCommandBuffer(q2pp::Vulkan::graphicsQueue(), cmd[imageIndex % 2], rFence, rImageAcquired, rRendered);

    image.destroy();
  }

  virtual void lateUpdate() override {}

  virtual void end() override {
    vs.destroy();
    fs.destroy();
    pipeline.destroy();
    q2pp::Vulkan::device().freeCommandBuffers(cmdPool, 2, cmd);
    q2pp::Vulkan::device().destroyCommandPool(cmdPool);
  }
};

int main() {
  Wnd wnd;
  (void)wnd.run(800, 600);

  return 0;
}
