#pragma once
#ifndef _Q2PP_RENDERER_VULKAN_COMMON_
#define _Q2PP_RENDERER_VULKAN_COMMON_

#include "vulkanCore.hpp"
#include <vector>

namespace q2pp {
  uint32_t findImageMemoryType(vk::DeviceSize &rAllocSize, vk::Image image, vk::MemoryPropertyFlags properties);
  
  uint32_t findBufferMemoryType(vk::DeviceSize &rAllocSize, vk::Buffer buffer, vk::MemoryPropertyFlags properties);

  vk::CommandPool createCommandPool(bool resetCommandBuffer, uint32_t queueFailyIndex = Vulkan::graphicsQueueIndex());

  vk::CommandBuffer allocateCommandBuffer(vk::CommandPool const &rCmdPool);

  void beginCommandBuffer(vk::CommandBuffer const &rCmdBuffer, bool oneTimeUse = true);

  void submitCommandBuffer(vk::Queue queue, vk::CommandBuffer cmdBuffer, vk::Fence fence = nullptr, vk::Semaphore waitSemaphore = nullptr, vk::Semaphore signalSemaphore = nullptr);

  vk::DescriptorPool createDescriptorPool(std::vector<vk::DescriptorPoolSize> const &rPoolSizes, uint32_t maxSets);

  std::vector<vk::DescriptorSet> allocateDescriptorSets(vk::DescriptorPool const &rPool, std::vector<vk::DescriptorSetLayout> const &rSetLayouts);
}

#endif
