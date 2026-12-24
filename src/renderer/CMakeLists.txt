file(GLOB_RECURSE RENDERER_SOURCE *.cpp)

add_library(RendererMod STATIC ${RENDERER_SOURCE})

target_link_libraries(RendererMod PRIVATE Vulkan::Vulkan glfw ${DBG_POINTER})
