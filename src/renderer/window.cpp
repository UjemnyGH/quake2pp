#include "window.hpp"
#include "vulkanCore.hpp"
#include <iostream>

void q2pp::Window::_framebufferCallback(GLFWwindow *pWnd, int width, int height) {
  (void)((Window*)glfwGetWindowUserPointer(pWnd))->resize(width, height);
}

void q2pp::Window::_createSurface() {
#ifdef VK_USE_PLATFORM_WIN32_KHR
  vk::Win32SurfaceCreateInfoKHR win32SurfaceInfo{};
  win32SurfaceInfo
    .setHwnd(glfwGetWin32Window(mpWindow))  
    .setHinstance(GetModuleHandle(NULL));

  mSurface = Vulkan::instance().createWin32SurfaceKHR(win32SurfaceInfo);

#elif defined(VK_USE_PLATFORM_XLIB_KHR)
  vk::XlibSurfaceCreateInfoKHR xlibSurfaceInfo{};
  xlibSurfaceInfo
    .setDpy(glfwGetX11Display())
    .setWindow(glfwGetX11Window(mpWindow));

  mSurface = Vulkan::instance().createXlibSurfaceKHR(xlibSurfaceInfo);

#elif defined(VK_USE_PLATFORM_WAYLAND_KHR)
  vk::WaylandSurfaceCreateInfoKHR waylandSurfaceInfo{};
  waylandSurfaceInfo
    .setDisplay(glfwGetWaylandDisplay())
    .setSurface(glfwGetWaylandWindow(mpWindow));

  mSurface = Vulkan::instance().createWaylandSurfaceKHR(waylandSurfaceInfo);
#endif
}

void q2pp::Window::_createSwapchain() {
  vk::SwapchainKHR oldSwapchain = mSwapchain == nullptr ? nullptr : mSwapchain;

  vk::Extent2D extent = Vulkan::surfaceCapabilities().currentExtent;

  if(extent.width > Vulkan::surfaceCapabilities().maxImageExtent.width || extent.height > Vulkan::surfaceCapabilities().maxImageExtent.height)
    extent = vk::Extent2D((uint32_t)mWidth, (uint32_t)mHeight);

  mSwapchainInfo
    .setOldSwapchain(oldSwapchain)
    .setSurface(mSurface)
    .setClipped(vk::True)
    .setImageArrayLayers(1)
    .setMinImageCount(Vulkan::surfaceCapabilities().minImageCount < 2 ? 2 : Vulkan::surfaceCapabilities().minImageCount)
    .setImageExtent(extent)
    .setImageFormat(Vulkan::surfaceFormat().format)
    .setImageColorSpace(Vulkan::surfaceFormat().colorSpace)
    .setImageSharingMode(vk::SharingMode::eExclusive)
    .setImageUsage(vk::ImageUsageFlagBits::eColorAttachment)
    .setQueueFamilyIndexCount(0)
    .setPQueueFamilyIndices(nullptr)
    .setPreTransform(Vulkan::surfaceCapabilities().currentTransform)
    .setPresentMode(Vulkan::presentMode())
    .setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::eOpaque);

  mSwapchain = Vulkan::device().createSwapchainKHR(mSwapchainInfo);

  if(oldSwapchain)
    Vulkan::device().destroySwapchainKHR(oldSwapchain);

  mSwapchainImages = Vulkan::device().getSwapchainImagesKHR(mSwapchain);

  mSwapchainImageViews.resize(mSwapchainImages.size());
  mSwapchainFences.resize(mSwapchainImages.size());
  mSwapchainImageAcquiredSemaphores.resize(mSwapchainImages.size());
  mSwapchainRenderedSemaphores.resize(mSwapchainImages.size());

  for(size_t i = 0; i < mSwapchainImages.size(); i++) {
    vk::ImageViewCreateInfo ivInfo{};
    ivInfo
      .setImage(mSwapchainImages[i])
      .setFormat(Vulkan::surfaceFormat().format)
      .setViewType(vk::ImageViewType::e2D)
      .setComponents(vk::ComponentMapping(vk::ComponentSwizzle::eR, vk::ComponentSwizzle::eG, vk::ComponentSwizzle::eB, vk::ComponentSwizzle::eA))
      .setSubresourceRange(vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

    mSwapchainImageViews[i] = Vulkan::device().createImageView(ivInfo);

    vk::FenceCreateInfo fInfo{};
    fInfo.setFlags(vk::FenceCreateFlagBits::eSignaled);

    vk::SemaphoreCreateInfo sInfo{};

    mSwapchainFences[i] = Vulkan::device().createFence(fInfo);
    mSwapchainImageAcquiredSemaphores[i] = Vulkan::device().createSemaphore(sInfo);
    mSwapchainRenderedSemaphores[i] = Vulkan::device().createSemaphore(sInfo);
  }
}

void q2pp::Window::_recreateSwapchain() {
  _destroySwapchain();
  _createSwapchain();

  mWindowResized = false;
}

void q2pp::Window::_destroySwapchain() {
  for(size_t i = 0; i < mSwapchainImages.size(); i++) {
    Vulkan::device().destroyImageView(mSwapchainImageViews[i]);
    Vulkan::device().destroyFence(mSwapchainFences[i]);
    Vulkan::device().destroySemaphore(mSwapchainRenderedSemaphores[i]);
    Vulkan::device().destroySemaphore(mSwapchainImageAcquiredSemaphores[i]);
  }

  mSwapchainImages.clear();
  mSwapchainImageViews.clear();
  mSwapchainFences.clear();
  mSwapchainRenderedSemaphores.clear();
  mSwapchainImageAcquiredSemaphores.clear();
}

q2pp::Window& q2pp::Window::run(int width, int height) {
  mWidth = width;
  mHeight = height;

  glfwInit();

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  mpWindow = glfwCreateWindow(width, height, "Quake2PP", nullptr, nullptr);

  if(!mpWindow) {
    std::cout << "Cannot create window!" << std::endl;

    return *this;
  }

  glfwSetWindowUserPointer(mpWindow, this);
  glfwSetFramebufferSizeCallback(mpWindow, Window::_framebufferCallback);

  Vulkan::getVk().applicationInfo
    .setApiVersion(VK_API_VERSION_1_3)
    .setPApplicationName("Quake2PP")
    .setPEngineName("id Tech 2 but in C++ and with modernized Vulkan renderer running underneath it")
    .setEngineVersion(VK_MAKE_API_VERSION(0, 2, 0, 0));

  Vulkan::getVk()
#if defined(VK_USE_PLATFORM_WIN32_KHR)
    .graphicsRequiredExtensions(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)
#elif defined(VK_USE_PLATFORM_XLIB_KHR)
    .graphicsRequiredExtensions(VK_KHR_XLIB_SURFACE_EXTENSION_NAME)
#elif defined(VK_USE_PLATFORM_WAYLAND_KHR)
    .graphicsRequiredExtensions(VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME)
#endif
    ;

  Vulkan::getVk().enableDebugMessenger(false);
  Vulkan::getVk().createInstance();

  _createSurface();

  Vulkan::getVk()
    .setSurface(mSurface)
    .pickGPU()
    .createDevice();

  _createSwapchain();

  start();

  while(!glfwWindowShouldClose(mpWindow)) {
    mWindowPerFrameSwapchainObject = (mWindowPerFrameSwapchainObject + 1) % mSwapchainImages.size();    

    (void)Vulkan::device().waitForFences(1, &mSwapchainFences[mWindowPerFrameSwapchainObject], vk::True, UINT64_MAX);
    (void)Vulkan::device().resetFences(1, &mSwapchainFences[mWindowPerFrameSwapchainObject]);

    vk::AcquireNextImageInfoKHR acquireInfo{};
    acquireInfo
      .setFence(nullptr)
      .setSwapchain(mSwapchain)
      .setTimeout(UINT64_MAX)
      .setDeviceMask(1)
      .setSemaphore(mSwapchainImageAcquiredSemaphores[mWindowPerFrameSwapchainObject]);

    vk::Result result = Vulkan::device().acquireNextImage2KHR(&acquireInfo, &mImageIndex);

    if((result == vk::Result::eErrorOutOfDateKHR) || mWindowResized) {
      Vulkan::waitForIdle();
      Vulkan::refreshCapabilities();

      _recreateSwapchain();

      mWindowAfterResize = true;

      continue;
    }

    update(
        mImageIndex, 
        mSwapchainFences[mWindowPerFrameSwapchainObject], 
        mSwapchainImageAcquiredSemaphores[mWindowPerFrameSwapchainObject], 
        mSwapchainRenderedSemaphores[mWindowPerFrameSwapchainObject]);

    vk::PresentInfoKHR presentInfo;
    presentInfo
      .setPImageIndices(&mImageIndex)
      .setPSwapchains(&mSwapchain)
      .setSwapchainCount(1)
      .setPWaitSemaphores(&mSwapchainRenderedSemaphores[mWindowPerFrameSwapchainObject])
      .setWaitSemaphoreCount(1);

    result = Vulkan::graphicsQueue().presentKHR(&presentInfo);

    if((result == vk::Result::eErrorOutOfDateKHR) || (result == vk::Result::eSuboptimalKHR) || mWindowResized) {
      Vulkan::waitForIdle();
      Vulkan::refreshCapabilities();

      _recreateSwapchain();

      mWindowAfterResize = true;
    }

    glfwPollEvents();

    lateUpdate();

    mWindowAfterResize = false;
  }

  Vulkan::waitForIdle();

  end();

  _destroySwapchain();

  Vulkan::device().destroySwapchainKHR(mSwapchain);

  Vulkan::getVk().destroy();

  glfwDestroyWindow(mpWindow);
  glfwTerminate();

  return *this;
}

q2pp::Window& q2pp::Window::resize(int width, int height) {
  mWidth = width;
  mHeight = height;
  glfwSetWindowSize(mpWindow, width, height);

  mWindowResized = true;

  return *this;
}

int q2pp::Window::getWidth() {
  return mWidth;
}

int q2pp::Window::getHeight() {
  return mHeight;
}

size_t q2pp::Window::getFrameSync() {
  return mWindowPerFrameSwapchainObject;
}

bool q2pp::Window::isWindowResized() {
  return mWindowAfterResize;
}

GLFWwindow* q2pp::Window::getWindow() {
  return mpWindow;
}
    
vk::SurfaceKHR& q2pp::Window::getSurface() {
  return mSurface;
}

vk::SwapchainKHR& q2pp::Window::getSwapchain() {
  return mSwapchain;
}

std::vector<vk::Image>& q2pp::Window::getSwapchainImages() {
  return mSwapchainImages;
}
    
std::vector<vk::ImageView>& q2pp::Window::getSwapchainImageViews() {
  return mSwapchainImageViews;
}
    
std::vector<vk::Fence>& q2pp::Window::getSwapchainFences() {
  return mSwapchainFences;
}
    
std::vector<vk::Semaphore>& q2pp::Window::getSwapchainImageAcquiredSemaphores() {
  return mSwapchainImageAcquiredSemaphores;
}
    
std::vector<vk::Semaphore>& q2pp::Window::getSwapchainRenderedSemaphores() {
  return mSwapchainRenderedSemaphores;
}

vk::Image& q2pp::Window::getCurrentSwapchainImage() {
  return mSwapchainImages[mImageIndex];
}
    
vk::ImageView& q2pp::Window::getCurrentSwapchainImageView() {
  return mSwapchainImageViews[mImageIndex];
}
    
vk::Fence& q2pp::Window::getCurrentSwapchainFence() {
  return mSwapchainFences[mWindowPerFrameSwapchainObject];
}
    
vk::Semaphore& q2pp::Window::getCurrentSwapchainImageAcquiredSemaphore() {
  return mSwapchainImageAcquiredSemaphores[mWindowPerFrameSwapchainObject];
}
    
vk::Semaphore& q2pp::Window::getCurrentSwapchainRenderedSemaphore() {
  return mSwapchainRenderedSemaphores[mWindowPerFrameSwapchainObject];
}
