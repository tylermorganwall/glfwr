#define R_NO_REMAP
#include <Rinternals.h>
#include <R_ext/Rdynload.h>
#include <R_ext/Visibility.h>
#include <stdio.h>
#include "glfwr/glfwr_api.h"

GLFWglproc glfwr_extension(const char* name);

/* GLFW initialization and termination are confined to the process main thread. */
static size_t users = 0;
static int acquire(int platform) {
    if (users) {
        if (platform != GLFW_ANY_PLATFORM && platform != glfwGetPlatform())
            return GLFW_FALSE;
    } else {
        glfwInitHint(GLFW_PLATFORM, platform);
        if (!glfwInit()) return GLFW_FALSE;
    }
    ++users;
    return GLFW_TRUE;
}

static void release(void) {
    if (users && --users == 0) glfwTerminate();
}

static const glfwr_api_v1 api = {
    .abi_version = 1, .struct_size = sizeof(glfwr_api_v1),
    .acquire = acquire, .release = release, .extension = glfwr_extension,
#define GLFWR_ENTRY(result, name, args) .name = name,
#include "glfwr/glfwr_entries.h"
#undef GLFWR_ENTRY
};

static const glfwr_api_v1* get_api_v1(uint32_t version) {
    return version == 1 ? &api : NULL;
}

static SEXP build_info(void) {
    int major, minor, patch;
    char version[48];
    glfwGetVersion(&major, &minor, &patch);
    snprintf(version, sizeof(version), "%d.%d.%d", major, minor, patch);
    const char* platform = "null";
    if (glfwPlatformSupported(GLFW_PLATFORM_COCOA)) platform = "cocoa";
    if (glfwPlatformSupported(GLFW_PLATFORM_WIN32)) platform = "win32";
    if (glfwPlatformSupported(GLFW_PLATFORM_X11)) platform = "x11";
    SEXP result = PROTECT(Rf_allocVector(STRSXP, 2));
    SET_STRING_ELT(result, 0, Rf_mkChar(version));
    SET_STRING_ELT(result, 1, Rf_mkChar(platform));
    UNPROTECT(1);
    return result;
}

#ifdef _WIN32
__declspec(dllexport)
#endif
void attribute_visible R_init_glfwr(DllInfo* dll) {
    static const R_CallMethodDef methods[] = {
        {"glfwr_build_info", (DL_FUNC)&build_info, 0}, {NULL, NULL, 0}
    };
    /* Preserve the embedding R application's working directory and menu. */
#ifdef __APPLE__
    glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, GLFW_FALSE);
    glfwInitHint(GLFW_COCOA_MENUBAR, GLFW_FALSE);
#endif
    R_registerRoutines(dll, NULL, methods, NULL, NULL);
    R_useDynamicSymbols(dll, FALSE);
    R_forceSymbols(dll, TRUE);
    R_RegisterCCallable("glfwr", "glfwr_get_api_v1", (DL_FUNC)&get_api_v1);
}
