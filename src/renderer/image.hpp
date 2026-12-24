#pragma once
#ifndef _Q2PP_RENDERER_IMAGE_
#define _Q2PP_RENDERER_IMAGE_

#include "vulkanCore.hpp"

namespace q2pp {
  class Image {
  private:
    vk::Image mImage;
    vk::DeviceMemory mImageMemory;
    vk::ImageView mImageView;
    vk::Sampler mSampler;
    
    vk::Format mFormat;
    vk::Extent3D mImageExtent;

    vk::ImageCreateInfo mImageInfo;
    vk::ImageViewCreateInfo mImageViewInfo;
    vk::SamplerCreateInfo mSamplerInfo;

    vk::AccessFlags2 mImageCurrentAccess;
    vk::PipelineStageFlags2 mImageCurrentStage;
    vk::ImageLayout mImageLayout;

    bool mHasSampler;
    bool mIsExternal;

  public:
    Image();

    Image& createSampler(vk::SamplerAddressMode samplerMode, vk::Filter samplerFilter);

    Image& createImage(vk::Format format, vk::Extent3D imageExtent);

    Image& fetchExternal(vk::Format format, vk::Extent3D imageExtent, vk::Image const &rExternalImage);

    Image& transition(vk::CommandBuffer cmd, vk::ImageLayout newLayout, vk::AccessFlags2 dstAccess, vk::PipelineStageFlags2 dstStage);

    vk::Image getImage();
    
    vk::DeviceMemory getImageMemory();
    
    vk::ImageView getImageView();
    
    vk::Sampler getSampler();
    
    vk::Format getFormat();

    vk::AccessFlags2 getImageCurrentAccess();
    
    vk::PipelineStageFlags2 getImageCurrentStage();
    
    vk::ImageLayout getImageLayout();

    bool hasSampler();

    bool isExternal();

    Image& destroy();
  };
}

#endif
