#pragma once
#ifndef _Q2PP_RENDERER_BUFFER_
#define _Q2PP_RENDERER_BUFFER_

#include "vulkanCore.hpp"

namespace q2pp {
  class Buffer {
  private:
    vk::Buffer mBuffer;
    vk::DeviceMemory mBufferMemory;

    vk::BufferCreateInfo mBufferInfo;

  public:
    Buffer& create(vk::DeviceSize size, vk::BufferUsageFlags flags, vk::MemoryPropertyFlags properties);

    Buffer& map(void **ppData, vk::DeviceSize offset);

    Buffer& unmap();

    Buffer& createVertexBuffer(vk::CommandPool const &rCmdPool, vk::Queue const &rQueue, void *pData, vk::DeviceSize size);

    vk::Buffer& getBuffer();

    vk::DeviceMemory& getMemory();

    vk::DeviceSize& getSize();

    Buffer& destroy();
  };
}

#endif
