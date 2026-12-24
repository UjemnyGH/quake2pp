#include "vulkanCommon.hpp"

uint32_t q2pp::findImageMemoryType(vk::DeviceSize &rAllocSize, vk::Image image, vk::MemoryPropertyFlags properties) {
  vk::PhysicalDeviceMemoryProperties memProps{};
  Vulkan::gpu().getMemoryProperties(&memProps);

  vk::MemoryRequirements memReqs{};
  Vulkan::device().getImageMemoryRequirements(image, &memReqs);

  rAllocSize = memReqs.size;

  for(uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
    if(memReqs.memoryTypeBits & (1 << i) && (memProps.memoryTypes[i].propertyFlags & properties) == properties)
      return i;
  }

  return UINT32_MAX;
}
  
uint32_t q2pp::findBufferMemoryType(vk::DeviceSize &rAllocSize, vk::Buffer buffer, vk::MemoryPropertyFlags properties) {
  vk::PhysicalDeviceMemoryProperties memProps{};
  Vulkan::gpu().getMemoryProperties(&memProps);

  vk::MemoryRequirements memReqs{};
  Vulkan::device().getBufferMemoryRequirements(buffer, &memReqs);

  rAllocSize = memReqs.size;

  for(uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
    if(memReqs.memoryTypeBits & (1 << i) && (memProps.memoryTypes[i].propertyFlags & properties) == properties)
      return i;
  }

  return UINT32_MAX;
}

vk::CommandPool q2pp::createCommandPool(bool resetCommandBuffer, uint32_t queueFailyIndex) {
  vk::CommandPool pool;

  vk::CommandPoolCreateInfo poolInfo{};
  poolInfo
    .setFlags((resetCommandBuffer ? vk::CommandPoolCreateFlagBits::eResetCommandBuffer : vk::CommandPoolCreateFlags(0)) | vk::CommandPoolCreateFlagBits::eTransient)
    .setQueueFamilyIndex(queueFailyIndex);

  pool = Vulkan::device().createCommandPool(poolInfo);

  return pool;
}

vk::CommandBuffer q2pp::allocateCommandBuffer(vk::CommandPool const &rCmdPool) {
  vk::CommandBuffer cmd;

  vk::CommandBufferAllocateInfo cmdInfo{};
  cmdInfo
    .setCommandBufferCount(1)
    .setCommandPool(rCmdPool)
    .setLevel(vk::CommandBufferLevel::ePrimary);

  (void)Vulkan::device().allocateCommandBuffers(&cmdInfo, &cmd);

  return cmd;
}

void q2pp::beginCommandBuffer(vk::CommandBuffer const &rCmdBuffer, bool oneTimeUse) {
  vk::CommandBufferBeginInfo beginInfo{};
  beginInfo
    .setFlags(oneTimeUse ? vk::CommandBufferUsageFlagBits::eOneTimeSubmit : vk::CommandBufferUsageFlags(0));

  rCmdBuffer.begin(beginInfo);
}


void q2pp::submitCommandBuffer(vk::Queue queue, vk::CommandBuffer cmdBuffer, vk::Fence fence, vk::Semaphore waitSemaphore, vk::Semaphore signalSemaphore) {
  vk::CommandBufferSubmitInfo cmdInfo{};
  cmdInfo
    .setCommandBuffer(cmdBuffer);

  vk::SemaphoreSubmitInfo waitInfo{};
  waitInfo
    .setSemaphore(waitSemaphore)
    .setStageMask(vk::PipelineStageFlagBits2::eTopOfPipe);

  vk::SemaphoreSubmitInfo sigInfo{};
  sigInfo
    .setSemaphore(signalSemaphore)
    .setStageMask(vk::PipelineStageFlagBits2::eTopOfPipe);

  vk::SubmitInfo2 submit{};
  submit
    .setCommandBufferInfoCount(1)
    .setPCommandBufferInfos(&cmdInfo)
    .setWaitSemaphoreInfoCount(waitSemaphore != nullptr ? 1 : 0)
    .setPWaitSemaphoreInfos(&waitInfo)
    .setSignalSemaphoreInfoCount(signalSemaphore != nullptr ? 1 : 0)
    .setPSignalSemaphoreInfos(&sigInfo);

  (void)queue.submit2(1, &submit, fence);
}

vk::DescriptorPool q2pp::createDescriptorPool(std::vector<vk::DescriptorPoolSize> const &rPoolSizes, uint32_t maxSets) {
  vk::DescriptorPool pool;
  
  vk::DescriptorPoolCreateInfo poolInfo{};
  poolInfo
    .setFlags(vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet)
    .setMaxSets(maxSets)
    .setPoolSizeCount((uint32_t)rPoolSizes.size())
    .setPPoolSizes(rPoolSizes.data());

  pool = Vulkan::device().createDescriptorPool(poolInfo);

  return pool;
}

std::vector<vk::DescriptorSet> q2pp::allocateDescriptorSets(vk::DescriptorPool const &rPool, std::vector<vk::DescriptorSetLayout> const &rSetLayouts) {
  vk::DescriptorSetAllocateInfo allocInfo{};
  allocInfo
    .setDescriptorSetCount((uint32_t)rSetLayouts.size())
    .setPSetLayouts(rSetLayouts.data())
    .setDescriptorPool(rPool);

  return Vulkan::device().allocateDescriptorSets(allocInfo);
}
