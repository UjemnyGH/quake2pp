#pragma once
#ifndef _Q2PP_RENDERER_SHADER_
#define _Q2PP_RENDERER_SHADER_

#include "vulkanCore.hpp"

namespace q2pp {
  class Shader {
  private:
    vk::ShaderModule mShader;
    
    vk::PipelineShaderStageCreateInfo mShaderStageInfo;
    
    std::vector<vk::DescriptorSetLayoutBinding> mBindings;
    vk::DescriptorSetLayoutCreateInfo mShaderLayoutInfo;
    vk::DescriptorSetLayout mShaderLayout;

  public:
    Shader();

    Shader& createShader(const char* filename, vk::ShaderStageFlagBits shaderStage, std::vector<vk::DescriptorSetLayoutBinding> const &rBindings);

    vk::ShaderModule getModule();

    vk::DescriptorSetLayout getSetLayout();

    vk::PipelineShaderStageCreateInfo getShaderStageInfo();

    std::vector<vk::DescriptorSetLayoutBinding>& getBindings();

    Shader& destroy();
  };
}

#endif
