#ifndef GLFWR_API_H
#define GLFWR_API_H

/* Include GLFW's public types and constants without requiring a graphics SDK. */
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"
#undef GLFW_INCLUDE_NONE
#else
#include "GLFW/glfw3.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    /* Main thread. Each successful acquire needs one release after the
       caller has destroyed its windows, cursors and callbacks. */
    int (*acquire)(int platform);
    void (*release)(void);
    /* Optional native-access and Vulkan functions, by their full GLFW names.
       Cast to the upstream declaration before use. NULL means unavailable. */
    GLFWglproc (*extension)(const char* name);
#define GLFWR_ENTRY(result, name, args) result (*name) args;
#include "glfwr_entries.h"
#undef GLFWR_ENTRY
} glfwr_api_v1;

typedef const glfwr_api_v1* (*glfwr_get_api_v1_fn)(uint32_t version);

#ifdef __cplusplus
}
#endif
#endif
