#include "buffer.hpp"
#include "vulkanCommon.hpp"

q2pp::Buffer& q2pp::Buffer::create(vk::DeviceSize size, vk::BufferUsageFlags flags, vk::MemoryPropertyFlags properties) {
  mBufferInfo
    .setSize(size)
    .setUsage(flags)
    .setSharingMode(vk::SharingMode::eExclusive)
    .setQueueFamilyIndexCount(0)
    .setPQueueFamilyIndices(nullptr);

  mBuffer = Vulkan::device().createBuffer(mBufferInfo);

  vk::MemoryAllocateInfo allocInfo{};
  allocInfo
    .setMemoryTypeIndex(findBufferMemoryType(allocInfo.allocationSize, mBuffer, properties));

  mBufferMemory = Vulkan::device().allocateMemory(allocInfo);

  Vulkan::device().bindBufferMemory(mBuffer, mBufferMemory, 0);

  return *this;
}

q2pp::Buffer& q2pp::Buffer::map(void **ppData, vk::DeviceSize offset) {
  (void)Vulkan::device().mapMemory(mBufferMemory, offset, mBufferInfo.size, vk::MemoryMapFlags(0), ppData);

  return *this;
}

q2pp::Buffer& q2pp::Buffer::unmap() {
  Vulkan::device().unmapMemory(mBufferMemory);

  return *this;
}

q2pp::Buffer& q2pp::Buffer::createVertexBuffer(vk::CommandPool const &rCmdPool, vk::Queue const &rQueue, void *pData, vk::DeviceSize size) {
  create(size, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal);

  void *tmp;

  Buffer stage;
  stage
    .create(size, 
      vk::BufferUsageFlagBits::eTransferSrc, 
      vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent)
    .map(&tmp, 0);
  std::memcpy(tmp, pData, size);
  stage.unmap();

  vk::CommandBuffer cmd = allocateCommandBuffer(rCmdPool);

  beginCommandBuffer(cmd);

  vk::BufferCopy copy{};
  copy
    .setDstOffset(0)
    .setSrcOffset(0)
    .setSize(size);

  cmd.copyBuffer(stage.getBuffer(), getBuffer(), 1, &copy);

  cmd.end();

  submitCommandBuffer(rQueue, cmd);
 
  Vulkan::waitForIdle();

  Vulkan::device().freeCommandBuffers(rCmdPool, 1, &cmd);

  stage.destroy();

  return *this;
}

vk::Buffer& q2pp::Buffer::getBuffer() {
  return mBuffer;
}

vk::DeviceMemory& q2pp::Buffer::getMemory() {
  return mBufferMemory;
}

vk::DeviceSize& q2pp::Buffer::getSize() {
  return mBufferInfo.size;
}

q2pp::Buffer& q2pp::Buffer::destroy() {
  if(mBuffer)
    Vulkan::device().destroyBuffer(std::exchange(mBuffer, nullptr));

  if(mBufferMemory)
      Vulkan::device().freeMemory(std::exchange(mBufferMemory, nullptr));

  return *this;
}
