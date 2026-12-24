#include "shader.hpp"
#include <fstream>
#include <iostream>

q2pp::Shader::Shader() {

}

q2pp::Shader& q2pp::Shader::createShader(const char* filename, vk::ShaderStageFlagBits shaderStage, std::vector<vk::DescriptorSetLayoutBinding> const &rBindings) {
  std::ifstream file(filename,  std::ios::binary | std::ios::ate);
 
  if(!file.is_open()) {
    std::cout << "Cannot open shader: " << filename << std::endl;

    return *this;
  }

  if(file.bad()) {
    std::cout << "Bad shader: " << filename << std::endl;

    return *this;
  }

  ssize_t len = file.tellg();
  file.seekg(0, std::ios::beg);

  std::vector<uint8_t> fileData((size_t)len);

  file.read((char*)fileData.data(), len);

  file.close();

  vk::ShaderModuleCreateInfo shaderInfo{};
  shaderInfo
    .setCodeSize((uint32_t)len)
    .setPCode(reinterpret_cast<uint32_t*>(fileData.data()));

  mShader = Vulkan::device().createShaderModule(shaderInfo);

  mShaderStageInfo
    .setModule(mShader)
    .setStage(shaderStage)
    .setPName("main");

  mBindings.clear();
  mBindings.insert(mBindings.cbegin(), rBindings.begin(), rBindings.end());

  mShaderLayoutInfo
    .setBindingCount((uint32_t)mBindings.size())
    .setPBindings(mBindings.data());

  mShaderLayout = Vulkan::device().createDescriptorSetLayout(mShaderLayoutInfo);

  return *this;
}

vk::ShaderModule q2pp::Shader::getModule() {
  return mShader;
}

vk::DescriptorSetLayout q2pp::Shader::getSetLayout() {
  return mShaderLayout;
}

vk::PipelineShaderStageCreateInfo q2pp::Shader::getShaderStageInfo() {
  return mShaderStageInfo;
}

std::vector<vk::DescriptorSetLayoutBinding>& q2pp::Shader::getBindings() {
  return mBindings;
}

q2pp::Shader& q2pp::Shader::destroy() {
  Vulkan::device().destroyShaderModule(mShader);
  Vulkan::device().destroyDescriptorSetLayout(mShaderLayout);

  return *this;
}
