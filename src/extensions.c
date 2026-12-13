/* Use the same platform and Vulkan declarations as the bundled library. */
#include "vendor/glfw/src/internal.h"
#include <string.h>

void glfwInitVulkanLoader(PFN_vkGetInstanceProcAddr loader);
GLFWvkproc glfwGetInstanceProcAddress(VkInstance instance, const char* procname);
int glfwGetPhysicalDevicePresentationSupport(VkInstance instance, VkPhysicalDevice device, uint32_t queuefamily);
VkResult glfwCreateWindowSurface(VkInstance instance, GLFWwindow* window, const VkAllocationCallbacks* allocator, VkSurfaceKHR* surface);

GLFWglproc glfwr_extension(const char* name) {
    static const struct { const char* name; GLFWglproc proc; } entries[] = {
#define ENTRY(fn) { #fn, (GLFWglproc)fn }
        ENTRY(glfwInitVulkanLoader),
        ENTRY(glfwGetInstanceProcAddress),
        ENTRY(glfwGetPhysicalDevicePresentationSupport),
        ENTRY(glfwCreateWindowSurface),
#ifdef GLFW_EXPOSE_NATIVE_WIN32
        ENTRY(glfwGetWin32Adapter),
        ENTRY(glfwGetWin32Monitor),
        ENTRY(glfwGetWin32Window),
#endif
#ifdef GLFW_EXPOSE_NATIVE_WGL
        ENTRY(glfwGetWGLContext),
#endif
#ifdef GLFW_EXPOSE_NATIVE_COCOA
        ENTRY(glfwGetCocoaMonitor),
        ENTRY(glfwGetCocoaWindow),
        ENTRY(glfwGetCocoaView),
#endif
#ifdef GLFW_EXPOSE_NATIVE_NSGL
        ENTRY(glfwGetNSGLContext),
#endif
#ifdef GLFW_EXPOSE_NATIVE_X11
        ENTRY(glfwGetX11Display),
        ENTRY(glfwGetX11Adapter),
        ENTRY(glfwGetX11Monitor),
        ENTRY(glfwGetX11Window),
        ENTRY(glfwSetX11SelectionString),
        ENTRY(glfwGetX11SelectionString),
#endif
#ifdef GLFW_EXPOSE_NATIVE_GLX
        ENTRY(glfwGetGLXContext),
        ENTRY(glfwGetGLXWindow),
#endif
#ifdef GLFW_EXPOSE_NATIVE_EGL
        ENTRY(glfwGetEGLDisplay),
        ENTRY(glfwGetEGLContext),
        ENTRY(glfwGetEGLSurface),
#endif
#ifdef GLFW_EXPOSE_NATIVE_OSMESA
        ENTRY(glfwGetOSMesaColorBuffer),
        ENTRY(glfwGetOSMesaDepthBuffer),
        ENTRY(glfwGetOSMesaContext),
#endif
#undef ENTRY
    };
    if (name) {
        for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i) {
            if (strcmp(name, entries[i].name) == 0) return entries[i].proc;
        }
    }
    return NULL;
}
