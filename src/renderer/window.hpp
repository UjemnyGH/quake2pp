#pragma once
#ifndef _Q2PP_RENDERER_WINDOW_
#define _Q2PP_RENDERER_WINDOW_

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <vulkan/vulkan.hpp>

namespace q2pp {
  class Window {
  private:
    bool mWindowResized;
    bool mWindowAfterResize;
    size_t mWindowPerFrameSwapchainObject;
    uint32_t mImageIndex;
    int mWidth, mHeight;

    GLFWwindow *mpWindow;
    vk::SurfaceKHR mSurface;
    vk::SwapchainKHR mSwapchain;

    std::vector<vk::Image> mSwapchainImages;
    std::vector<vk::ImageView> mSwapchainImageViews;
    std::vector<vk::Fence> mSwapchainFences;
    std::vector<vk::Semaphore> mSwapchainImageAcquiredSemaphores;
    std::vector<vk::Semaphore> mSwapchainRenderedSemaphores;

    vk::SwapchainCreateInfoKHR mSwapchainInfo;

    static void _framebufferCallback(GLFWwindow *pWnd, int width, int height);

    void _createSurface();

    void _createSwapchain();

    void _recreateSwapchain();

    void _destroySwapchain();

  public:
    virtual void start() {}

    virtual void update(uint32_t imageIndex, VkFence const &rFence, VkSemaphore const &rImageAcquired, VkSemaphore const &rRendered) { 
      (void)imageIndex; (void)rFence; (void)rImageAcquired; (void)rRendered; 
    }

    virtual void lateUpdate() {}

    virtual void end() {}

    Window& run(int width, int height);

    Window& resize(int width, int height);
  
    int getWidth();

    int getHeight();

    size_t getFrameSync();

    bool isWindowResized();

    GLFWwindow* getWindow();
    
    vk::SurfaceKHR& getSurface();

    vk::SwapchainKHR& getSwapchain();

    std::vector<vk::Image>& getSwapchainImages();
    
    std::vector<vk::ImageView>& getSwapchainImageViews();
    
    std::vector<vk::Fence>& getSwapchainFences();
    
    std::vector<vk::Semaphore>& getSwapchainImageAcquiredSemaphores();
    
    std::vector<vk::Semaphore>& getSwapchainRenderedSemaphores();

    vk::Image& getCurrentSwapchainImage();
    
    vk::ImageView& getCurrentSwapchainImageView();
    
    vk::Fence& getCurrentSwapchainFence();
    
    vk::Semaphore& getCurrentSwapchainImageAcquiredSemaphore();
    
    vk::Semaphore& getCurrentSwapchainRenderedSemaphore();
  };
}

#endif
