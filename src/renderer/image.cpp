#include "image.hpp"
#include "vulkanCommon.hpp"

q2pp::Image::Image() {
  mHasSampler = false;
  mIsExternal = false;
}

q2pp::Image& q2pp::Image::createSampler(vk::SamplerAddressMode samplerMode, vk::Filter samplerFilter) {
  mHasSampler = true;

  mSamplerInfo
    .setAddressModeU(samplerMode)
    .setAddressModeV(samplerMode)
    .setAddressModeW(samplerMode)
    .setMinFilter(samplerFilter)
    .setMagFilter(samplerFilter)
    .setBorderColor(vk::BorderColor::eIntOpaqueBlack);

  mSampler = Vulkan::device().createSampler(mSamplerInfo);

  return *this;
}

q2pp::Image& q2pp::Image::createImage(vk::Format format, vk::Extent3D imageExtent) {
  mFormat = format;
  mImageExtent = imageExtent;
  mIsExternal = false;

  bool depth = mFormat == Vulkan::depthFormat();
    
  mImageInfo
    .setImageType(vk::ImageType::e2D)
    .setArrayLayers(1)
    .setExtent(mImageExtent)
    .setFormat(mFormat)
    .setInitialLayout(vk::ImageLayout::eUndefined)
    .setMipLevels(1)
    .setQueueFamilyIndexCount(0)
    .setPQueueFamilyIndices(nullptr)
    .setSamples(vk::SampleCountFlagBits::e1)
    .setSharingMode(vk::SharingMode::eExclusive)
    .setTiling(vk::ImageTiling::eOptimal)
    .setUsage(
        (depth ? vk::ImageUsageFlagBits::eDepthStencilAttachment : vk::ImageUsageFlagBits::eColorAttachment) 
        | (mHasSampler ? vk::ImageUsageFlagBits::eSampled : vk::ImageUsageFlags(0)));

  mImageLayout = vk::ImageLayout::eUndefined;
  mImageCurrentAccess = vk::AccessFlagBits2::eNone;
  mImageCurrentStage = vk::PipelineStageFlagBits2::eNone;

  mImage = Vulkan::device().createImage(mImageInfo);

  vk::MemoryAllocateInfo memAllocInfo{};
  memAllocInfo.setMemoryTypeIndex(findImageMemoryType(memAllocInfo.allocationSize, mImage, vk::MemoryPropertyFlagBits::eDeviceLocal));
  
  mImageMemory = Vulkan::device().allocateMemory(memAllocInfo);

  Vulkan::device().bindImageMemory(mImage, mImageMemory, 0);

  mImageViewInfo
    .setImage(mImage)
    .setViewType(vk::ImageViewType::e2D)
    .setFormat(mFormat)
    .setComponents(vk::ComponentMapping(vk::ComponentSwizzle::eR, vk::ComponentSwizzle::eG, vk::ComponentSwizzle::eB, vk::ComponentSwizzle::eA))
    .setSubresourceRange(
        vk::ImageSubresourceRange(
          depth ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor, 
          0, 
          1, 
          0, 
          1
        )
      );
  
  mImageView = Vulkan::device().createImageView(mImageViewInfo);

  return *this;
}

q2pp::Image& q2pp::Image::fetchExternal(vk::Format format, vk::Extent3D imageExtent, vk::Image const &rExternalImage) {
  mFormat = format;
  mImageExtent = imageExtent;
  mIsExternal = true;

  mImage = rExternalImage;

  bool depth = mFormat == Vulkan::depthFormat();

  mImageLayout = vk::ImageLayout::eUndefined;
  mImageCurrentAccess = vk::AccessFlagBits2::eNone;
  mImageCurrentStage = vk::PipelineStageFlagBits2::eNone;

  mImageViewInfo
    .setImage(mImage)
    .setViewType(vk::ImageViewType::e2D)
    .setFormat(mFormat)
    .setComponents(vk::ComponentMapping(vk::ComponentSwizzle::eR, vk::ComponentSwizzle::eG, vk::ComponentSwizzle::eB, vk::ComponentSwizzle::eA))
    .setSubresourceRange(
      vk::ImageSubresourceRange(
        depth ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor, 
        0, 
        1, 
        0, 
        1
      )
    );
  
  mImageView = Vulkan::device().createImageView(mImageViewInfo);

  return *this;
}

q2pp::Image& q2pp::Image::transition(vk::CommandBuffer cmd, vk::ImageLayout newLayout, vk::AccessFlags2 dstAccess, vk::PipelineStageFlags2 dstStage) { 
  bool depth = mFormat == Vulkan::depthFormat();

  vk::ImageMemoryBarrier2 imageBarrier{};
  imageBarrier
    .setImage(mImage)
    .setSrcAccessMask(mImageCurrentAccess)
    .setSrcStageMask(mImageCurrentStage)
    .setOldLayout(mImageLayout)
    .setDstAccessMask(dstAccess)
    .setDstStageMask(dstStage)
    .setNewLayout(newLayout)
    .setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
    .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
    .setSubresourceRange(
      vk::ImageSubresourceRange(
        depth ? vk::ImageAspectFlagBits::eDepth : vk::ImageAspectFlagBits::eColor, 
        0, 
        1, 
        0, 
        1
      )
    );

  vk::DependencyInfo depInfo{};
  depInfo
    .setImageMemoryBarrierCount(1)
    .setPImageMemoryBarriers(&imageBarrier);

  cmd.pipelineBarrier2(depInfo);

  mImageCurrentAccess = dstAccess;
  mImageCurrentStage = dstStage;
  mImageLayout = newLayout;
  
  return *this;
}

vk::Image q2pp::Image::getImage() {
  return mImage;
}
    
vk::DeviceMemory q2pp::Image::getImageMemory() {
  return mImageMemory;
}
    
vk::ImageView q2pp::Image::getImageView() {
  return mImageView;
}

vk::Sampler q2pp::Image::getSampler() {
  return mSampler;
}
    
vk::Format q2pp::Image::getFormat() {
  return mFormat;
}

vk::AccessFlags2 q2pp::Image::getImageCurrentAccess() {
  return mImageCurrentAccess;
}
    
vk::PipelineStageFlags2 q2pp::Image::getImageCurrentStage() {
  return mImageCurrentStage;
}
    
vk::ImageLayout q2pp::Image::getImageLayout() {
  return mImageLayout;
}

bool q2pp::Image::hasSampler() {
  return mHasSampler;
}

bool q2pp::Image::isExternal() {
  return mIsExternal; 
}

q2pp::Image& q2pp::Image::destroy() {
  Vulkan::device().destroyImageView(mImageView);

  if(mHasSampler)
    Vulkan::device().destroySampler(mSampler);

  if(!mIsExternal) {
    Vulkan::device().destroyImage(mImage);
    Vulkan::device().freeMemory(mImageMemory); 
  }

  mHasSampler = false;
  mIsExternal = false;

  return *this;
}
