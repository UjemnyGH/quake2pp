// Taken from github.com/UjemnyGH/Spectraframe/blob/dev/SpectraFrame/Core/sfVkCore.cpp
#include "vulkanCore.hpp"
#include <iostream>
#include <map>

vk::Bool32 q2pp::Vulkan::_debugUtilsMessengerCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity, vk::DebugUtilsMessageTypeFlagsEXT messageTypes, const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData, void *pUserData) {
  (void)pUserData;
  // Just check what message severity is and put message in console
  switch (messageSeverity) {
  case vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose:
    std::cout << "[VERBOSE] {VK VL";
    break;

  case vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo:
    std::cout << "[INFO] {VK VL";
    break;

  case vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning:
    std::cout << "[WARNING] {VK VL";
    break;

  case vk::DebugUtilsMessageSeverityFlagBitsEXT::eError:
    std::cout << "[ERROR] {VK VL";
    break;

  default:
    std::cout << "[UNKNOWN] {VK VL";
    break;
  }

  if(messageTypes & vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral)
    std::cout << " GENERAL";

  if(messageTypes & vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation)
    std::cout << " VALIDATION";

  if(messageTypes & vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance)
    std::cout << " PERFORMANCE";

  std::cout << "}: " << pCallbackData->pMessage << std::endl;

  return VK_FALSE;
}

bool q2pp::Vulkan::_checkInstanceLayersSupport() {
  // Get all properties of a instance layer
  std::vector<vk::LayerProperties> properties = vk::enumerateInstanceLayerProperties();

  // Then check if we have desired layers
  for (const char* name : mInstanceEnabledLayers) {
    bool found = false;

    for (const VkLayerProperties &layer : properties) {
      // If names match return true
      if (strcmp(name, layer.layerName) == 0) {
        found = true;

        break;
      }
    }
    
    // If names dont match return false
    if (!found) 
      return false;
  }

  return true;
}

void q2pp::Vulkan::_getAvailableSurfaceData() {
  // Chekc if we want to do graphics work (ofc we want, this is graphics/game engine)
  if(!mCheckSwapchainExtensionSupport) return;

  // Get currently used surface capabilities
  if(mSelectedPhysicalDevice.getSurfaceCapabilitiesKHR(*mSurfacePtr, &mSurfaceCapabilities) != vk::Result::eSuccess) 
    std::cout << "ERR: Cannot get surface capabilities" << std::endl;

  // Get all available surface formats
  mAvailableSurfaceFormats = mSelectedPhysicalDevice.getSurfaceFormatsKHR(*mSurfacePtr);
  
  // Get all available surfrace present modes
  mAvailablePresentModes = mSelectedPhysicalDevice.getSurfacePresentModesKHR(*mSurfacePtr);
}

vk::Format q2pp::Vulkan::_findSupportedFormat(const std::vector<vk::Format>& desiredFormats, const vk::ImageTiling tiling, const vk::FormatFeatureFlags features) {
  // Iterate through all desired formats
  for(vk::Format format : desiredFormats) {
    // Find desired format properties
    vk::FormatProperties formatProps;
    mSelectedPhysicalDevice.getFormatProperties(format, &formatProps);

    // Select best format
    if(tiling == vk::ImageTiling::eLinear && (formatProps.linearTilingFeatures & features) == features) 
      return format;
    else if(tiling == vk::ImageTiling::eOptimal && (formatProps.optimalTilingFeatures & features) == features)
      return format;
  }

  // In case of no availability choose this one
  return vk::Format::eD32SfloatS8Uint;
}

bool q2pp::Vulkan::_checkPhysicalDeviceSwapchainSupport(vk::PhysicalDevice& physicalDevice, const std::vector<vk::ExtensionProperties>& deviceProperties) {
  assert(mSurfacePtr && "There is no surface pointer provided");

  bool supportSwapchain = false;

  for(const vk::ExtensionProperties &prop : deviceProperties) {
    if(strcmp(&prop.extensionName[0], VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
      supportSwapchain = true;

      break;
    }
  }

  if(supportSwapchain)
    return false;

  std::vector<vk::SurfaceFormatKHR> formats = physicalDevice.getSurfaceFormatsKHR(*mSurfacePtr);

  std::vector<vk::PresentModeKHR> modes = physicalDevice.getSurfacePresentModesKHR(*mSurfacePtr);

  return !formats.empty() && !modes.empty();
}


uint32_t q2pp::Vulkan::_scorePhysicalDevice(vk::PhysicalDevice& physicalDevice) {
  uint32_t currentScore = 0;

  std::vector<vk::ExtensionProperties> extensions = physicalDevice.enumerateDeviceExtensionProperties(nullptr);

  if(mCheckSwapchainExtensionSupport && !_checkPhysicalDeviceSwapchainSupport(physicalDevice, extensions)) 
    return 0;

  vk::PhysicalDeviceFeatures currentFeatures;
  vk::PhysicalDeviceProperties currentProperties;

  physicalDevice.getFeatures(&currentFeatures);
  physicalDevice.getProperties(&currentProperties);

  if(currentProperties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu)
    currentScore += 10000;

  currentScore += currentProperties.limits.maxImageArrayLayers;

  uint32_t availableQueueCount = 0;

  physicalDevice.getQueueFamilyProperties(&availableQueueCount, nullptr);
  std::vector<vk::QueueFamilyProperties> queueProperties(availableQueueCount);
  physicalDevice.getQueueFamilyProperties(&availableQueueCount, &queueProperties[0]);

  uint32_t index = 0;

  for(vk::QueueFamilyProperties queues : queueProperties) {
    if(queues.queueFlags & vk::QueueFlagBits::eGraphics)
      currentScore += 1000;

    if(queues.queueFlags & vk::QueueFlagBits::eCompute)
      currentScore += 1000;

    if(queues.queueFlags & vk::QueueFlagBits::eTransfer)
      currentScore += 1000;

    vk::Bool32 surfaceSupported = vk::False;

    if(mCheckSwapchainExtensionSupport && mSurfacePtr)
      surfaceSupported = physicalDevice.getSurfaceSupportKHR(index, *mSurfacePtr);

    if(surfaceSupported)
      currentScore += 1000;

    index++;
  }

  return currentScore;
}

q2pp::Vulkan& q2pp::Vulkan::getVk() {
  static Vulkan vulkanInstance;

  return vulkanInstance;
}

q2pp::Vulkan& q2pp::Vulkan::refreshCapabilities() {
  getVk().refreshSurfaceCapabilities();

  return getVk();
}

q2pp::Vulkan& q2pp::Vulkan::waitForIdle() {
  getVk().waitForDeviceIdle();

  return getVk();
}

vk::Instance& q2pp::Vulkan::instance() {
  return getVk().getInstance();
}

vk::SurfaceKHR& q2pp::Vulkan::surface() {
  return getVk().getSurface();
}

vk::SurfaceCapabilitiesKHR& q2pp::Vulkan::surfaceCapabilities() {
 return getVk().getSurfaceCapabilities(); 
}

vk::SurfaceFormatKHR& q2pp::Vulkan::surfaceFormat() {
  return getVk().getSurfaceFormat();
}

vk::Format q2pp::Vulkan::depthFormat() {
  return getVk().getDepthFormat();
}

vk::PresentModeKHR& q2pp::Vulkan::presentMode() {
  return getVk().getPresentMode();
}

vk::PhysicalDevice& q2pp::Vulkan::gpu() {
  return getVk().getGPU();
}

std::vector<vk::PhysicalDevice>& q2pp::Vulkan::availableGPUs() {
  return getVk().getAvailableGPUs();
}

uint32_t q2pp::Vulkan::graphicsQueueIndex() {
  return getVk().getGraphicsQueueIndex();
}

uint32_t q2pp::Vulkan::transferQueueIndex() {
  return getVk().getTransferQueueIndex();
}

uint32_t q2pp::Vulkan::computeQueueIndex() {
  return getVk().getComputeQueueIndex();
}

vk::Queue& q2pp::Vulkan::graphicsQueue() {
  return getVk().getGraphicsQueue();
}

vk::Queue& q2pp::Vulkan::transferQueue() {
  return getVk().getTransferQueue();
}

vk::Queue& q2pp::Vulkan::computeQueue() {
  return getVk().getComputeQueue();
}

vk::Device& q2pp::Vulkan::device() {
  return getVk().getDevice();
}

q2pp::Vulkan::Vulkan() {
  /* 
  if(sVulkanInstancePtr == nullptr) {
    sVulkanInstancePtr = std::make_unique<Vulkan>();
  } 
  */ 

  applicationInfo = {
    "SpectraFrameEngine",
    VK_MAKE_API_VERSION(0, 1, 0, 0),
    "SpectraFrame",
    VK_MAKE_API_VERSION(0, 1, 0, 0),
    VK_API_VERSION_1_3
  };

  instanceInfo.setPApplicationInfo(&applicationInfo);

  debugUtilsMessengerInfo.setMessageSeverity(vk::DebugUtilsMessageSeverityFlagBitsEXT::eError | vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose | vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning);
  debugUtilsMessengerInfo.setMessageType(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
  debugUtilsMessengerInfo.setPfnUserCallback(Vulkan::_debugUtilsMessengerCallback);

  deviceEnabledFeatures.samplerAnisotropy = VK_TRUE;

  deviceInfo.pEnabledFeatures = &deviceEnabledFeatures;

  mCheckSwapchainExtensionSupport = false;
  mDefaultDebugMessenger = false;

  mGraphicsQueueIndex = UINT32_MAX;
  mTransferQueueIndex = UINT32_MAX;
  mComputeQueueIndex = UINT32_MAX;

  mSelectedSurfaceFormat = vk::SurfaceFormatKHR();
  mSelectedPresentMode = {};
}

q2pp::Vulkan::~Vulkan() {
  //destroy();
}

vk::Instance& q2pp::Vulkan::getInstance() {
  return mInstance;
}

vk::SurfaceKHR& q2pp::Vulkan::getSurface() {
  return *mSurfacePtr;
}

vk::SurfaceCapabilitiesKHR& q2pp::Vulkan::getSurfaceCapabilities() {
  return mSurfaceCapabilities;
}

vk::SurfaceFormatKHR& q2pp::Vulkan::getSurfaceFormat() {
  return mSelectedSurfaceFormat;
}

vk::Format q2pp::Vulkan::getDepthFormat() {
  return _findSupportedFormat({vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint}, vk::ImageTiling::eOptimal, vk::FormatFeatureFlagBits::eDepthStencilAttachment);
}

vk::PresentModeKHR& q2pp::Vulkan::getPresentMode() {
  return mSelectedPresentMode;
}

vk::PhysicalDevice& q2pp::Vulkan::getGPU() {
  return mSelectedPhysicalDevice;
}

std::vector<vk::PhysicalDevice>& q2pp::Vulkan::getAvailableGPUs() {
  return mAvailablePhysicalDevices;
}

uint32_t q2pp::Vulkan::getGraphicsQueueIndex() {
  return mGraphicsQueueIndex;
}

uint32_t q2pp::Vulkan::getTransferQueueIndex() {
  return mTransferQueueIndex;
}

uint32_t q2pp::Vulkan::getComputeQueueIndex() {
  return mComputeQueueIndex;
}

vk::Queue& q2pp::Vulkan::getGraphicsQueue() {
  return mGraphicsQueue;
}

vk::Queue& q2pp::Vulkan::getTransferQueue() {
  return mTransferQueue;
}

vk::Queue& q2pp::Vulkan::getComputeQueue() {
  return mComputeQueue;
}

vk::Device& q2pp::Vulkan::getDevice() {
  return mDevice;
}

q2pp::Vulkan& q2pp::Vulkan::setSurface(vk::SurfaceKHR& rSurface) {
  mSurfacePtr = &rSurface;

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::setInstanceLayers(const std::vector<const char*>& rLayers) {
  mInstanceEnabledLayers = rLayers;

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::setInstanceExtensions(const std::vector<const char*>& rExtensions) {
  mInstanceEnabledExtensions = rExtensions;

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::setDeviceExtensions(const std::vector<const char*>& rExtensions) {
  mDeviceEnabledExtensions = rExtensions;
  
  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::enableDebugMessenger(bool withInfo) {
  mDefaultDebugMessenger = true;

  if(withInfo)
    debugUtilsMessengerInfo.messageSeverity |= vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo;
  else
    debugUtilsMessengerInfo.messageSeverity &= ~vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo;

  mInstanceEnabledLayers.push_back("VK_LAYER_KHRONOS_validation");

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::graphicsRequiredExtensions(const char* systemDependantVulkanExtension) {
  mCheckSwapchainExtensionSupport = true;

  mInstanceEnabledExtensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);

  mInstanceEnabledExtensions.push_back(systemDependantVulkanExtension);

  mDeviceEnabledExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::selectSurfaceFormat(const vk::SurfaceFormatKHR desiredFormat) {
  mSelectedSurfaceFormat = mAvailableSurfaceFormats[0];

  for(const vk::SurfaceFormatKHR format : mAvailableSurfaceFormats) {
    if(format.colorSpace == desiredFormat.colorSpace && format.format == desiredFormat.format) {
      mSelectedSurfaceFormat = format;

      break;
    }
  }

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::selectPresentMode(const vk::PresentModeKHR desiredPresentMode) {
  mSelectedPresentMode = mAvailablePresentModes[0];

  for(const vk::PresentModeKHR mode : mAvailablePresentModes) {
    if(mode == desiredPresentMode) {
      mSelectedPresentMode = mode;

      break;
    }
  }

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::refreshSurfaceCapabilities() {
  _getAvailableSurfaceData();

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::createInstance() {
  if(mDefaultDebugMessenger && !_checkInstanceLayersSupport())
    std::cout << "[WARNING]: Some vulkan instance layers arent supported!" << std::endl;

  if(mDefaultDebugMessenger && _checkInstanceLayersSupport())
    instanceInfo.pNext = &debugUtilsMessengerInfo;
  
  if(mDefaultDebugMessenger)
    mInstanceEnabledExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

  instanceInfo
    .setEnabledExtensionCount(mInstanceEnabledExtensions.empty() ? 0 : static_cast<uint32_t>(mInstanceEnabledExtensions.size()))
    .setEnabledLayerCount(mInstanceEnabledLayers.empty() ? 0 : static_cast<uint32_t>(mInstanceEnabledLayers.size()));

  instanceInfo.ppEnabledExtensionNames = mInstanceEnabledExtensions.empty() ? nullptr : &mInstanceEnabledExtensions[0];
  instanceInfo.ppEnabledLayerNames = mInstanceEnabledLayers.empty() ? nullptr : &mInstanceEnabledLayers[0];

  (void)vk::createInstance(&instanceInfo, nullptr, &mInstance);

  if(mDefaultDebugMessenger) {
    PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT)mInstance.getProcAddr("vkCreateDebugUtilsMessengerEXT");

    VkDebugUtilsMessengerEXT debugMessenger;
    func(mInstance, (VkDebugUtilsMessengerCreateInfoEXT*)&debugUtilsMessengerInfo, nullptr, &debugMessenger);
    mDebugUtilsMessenger = vk::DebugUtilsMessengerEXT(debugMessenger);
  }

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::pickGPU() {
  mAvailablePhysicalDevices = mInstance.enumeratePhysicalDevices();

  std::map<uint32_t, vk::PhysicalDevice> scoredDevices;

  for(vk::PhysicalDevice physicalDevice : mAvailablePhysicalDevices) {
    uint32_t score = _scorePhysicalDevice(physicalDevice);

    scoredDevices.insert(std::make_pair(score, physicalDevice));
  }

  mSelectedPhysicalDevice = scoredDevices.rbegin()->second;

  assert(mSelectedPhysicalDevice && "Do you see this message? If yes then your vulkan drivers are outdated or your gpu is broken");

  _getAvailableSurfaceData();

  uint32_t selectedAvailableQueueFamiliesCount = 0;

  mSelectedPhysicalDevice.getQueueFamilyProperties(&selectedAvailableQueueFamiliesCount, nullptr);
  std::vector<vk::QueueFamilyProperties> selectedAvailableQueueFamilies(selectedAvailableQueueFamiliesCount);
  mSelectedPhysicalDevice.getQueueFamilyProperties(&selectedAvailableQueueFamiliesCount, &selectedAvailableQueueFamilies[0]);

  uint32_t selectedQueueIndex = 0;

  for(const vk::QueueFamilyProperties queueFamilyProperty : selectedAvailableQueueFamilies) {
    if(queueFamilyProperty.queueFlags & vk::QueueFlagBits::eGraphics && mTransferQueueIndex != selectedQueueIndex && mComputeQueueIndex != selectedQueueIndex) {
      vk::Bool32 surfaceSupported = vk::True;

      if(mSurfacePtr && mCheckSwapchainExtensionSupport) {
        surfaceSupported = vk::False;

        if(mSelectedPhysicalDevice.getSurfaceSupportKHR(selectedQueueIndex, *mSurfacePtr, &surfaceSupported) != vk::Result::eSuccess)
          std::cout << "ERR: getSurfaceSupportKHR" << std::endl;
      }

      if(surfaceSupported)
        mGraphicsQueueIndex = selectedQueueIndex;
    }

    if(queueFamilyProperty.queueFlags & vk::QueueFlagBits::eCompute /*&& mTransferQueueIndex != selectedQueueIndex && mGraphicsQueueIndex != selectedQueueIndex*/)
      mComputeQueueIndex = selectedQueueIndex;

    if(queueFamilyProperty.queueFlags & vk::QueueFlagBits::eTransfer/* && mComputeQueueIndex != selectedQueueIndex && mGraphicsQueueIndex != selectedQueueIndex*/)
      mTransferQueueIndex = selectedQueueIndex;

    if(mGraphicsQueueIndex != UINT32_MAX && mComputeQueueIndex != UINT32_MAX && mTransferQueueIndex != UINT32_MAX)
      break;

    selectedQueueIndex++;
  }

  if(mCheckSwapchainExtensionSupport) {
    selectPresentMode(vk::PresentModeKHR::eFifo);
    selectSurfaceFormat({vk::Format::eB8G8R8A8Srgb, vk::ColorSpaceKHR::eSrgbNonlinear});
  }

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::createDevice() {
  assert(mSelectedPhysicalDevice && "Physical device (GPU) is not selected!");

  // Array could be moved here 
  mDeviceQueueInfos[0]
    .setPQueuePriorities(&mDeviceQueuePriority)
    .setQueueCount(1)
    .setQueueFamilyIndex(mGraphicsQueueIndex);
  
  if(mGraphicsQueueIndex != mComputeQueueIndex) {
    mDeviceQueueInfos[1]
      .setPQueuePriorities(&mDeviceQueuePriority)
      .setQueueCount(1)
      .setQueueFamilyIndex(mComputeQueueIndex);
  }

  if(mGraphicsQueueIndex != mTransferQueueIndex) {
    mDeviceQueueInfos[2]
      .setPQueuePriorities(&mDeviceQueuePriority)
      .setQueueCount(1)
      .setQueueFamilyIndex(mTransferQueueIndex);
  }

  vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicStatefeatures{};
  extendedDynamicStatefeatures
    .setExtendedDynamicState(vk::True);

  vk::PhysicalDeviceVulkan13Features vk13Features{};
  vk13Features
    .setPNext(&extendedDynamicStatefeatures)
    .setSynchronization2(vk::True)
    .setDynamicRendering(vk::True);

  vk::PhysicalDeviceFeatures2 features2{};
  features2
    .setPNext(&vk13Features);

  deviceInfo
    .setPNext(&features2)
    .setPEnabledFeatures(nullptr)
    .setQueueCreateInfoCount(1U + (mComputeQueueIndex != mGraphicsQueueIndex ? 1U : 0U) + (mTransferQueueIndex != mGraphicsQueueIndex ? 1U : 0U))
    .setPQueueCreateInfos(&mDeviceQueueInfos[0])
    .setEnabledExtensionCount(mDeviceEnabledExtensions.empty() ? 0 : static_cast<uint32_t>(mDeviceEnabledExtensions.size()));

  deviceInfo.ppEnabledExtensionNames = mDeviceEnabledExtensions.empty() ? nullptr : &mDeviceEnabledExtensions[0];

  if(mSelectedPhysicalDevice.createDevice(&deviceInfo, nullptr, &mDevice) != vk::Result::eSuccess)
    std::cout << "ERR: Cannot create device" << std::endl;

  mDevice.getQueue(mGraphicsQueueIndex, 0, &mGraphicsQueue);

  if(mGraphicsQueueIndex != mComputeQueueIndex)
    mDevice.getQueue(mComputeQueueIndex, 1, &mComputeQueue);
  else
    mComputeQueue = mGraphicsQueue;

  if(mGraphicsQueueIndex != mTransferQueueIndex)
    mDevice.getQueue(mTransferQueueIndex, 2, &mTransferQueue);
  else
    mTransferQueue = mGraphicsQueue;

  return *this;
}

q2pp::Vulkan& q2pp::Vulkan::waitForDeviceIdle() {
  if(mDevice) 
    mDevice.waitIdle();

  return *this;
}

void q2pp::Vulkan::destroy() {
  waitForDeviceIdle();

  if(mDevice) {
    mDevice.destroy(nullptr);
    mDevice = nullptr;
  }

  if(mSurfacePtr) {
    mInstance.destroySurfaceKHR(*mSurfacePtr, nullptr);
    mSurfacePtr = nullptr;
  }

  if(mDebugUtilsMessenger) {
    PFN_vkDestroyDebugUtilsMessengerEXT func = (PFN_vkDestroyDebugUtilsMessengerEXT)mInstance.getProcAddr("vkDestroyDebugUtilsMessengerEXT");

    func(mInstance, mDebugUtilsMessenger, nullptr);

    mDebugUtilsMessenger = nullptr;
  }

  if(mInstance) {
    mInstance.destroy(nullptr);
  
    mInstance = nullptr;
  }
}
