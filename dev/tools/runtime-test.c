#include <Rinternals.h>
#include <R_ext/Visibility.h>
#include <glfwr/glfwr_r.h>

static SEXP runtime_test(void) {
    glfwr_get_api_v1_fn get = (glfwr_get_api_v1_fn)
        R_GetCCallable("glfwr", "glfwr_get_api_v1");
    const glfwr_api_v1* api = glfwr_api_get_v1();
    if (get(2) || !api->extension("glfwCreateWindowSurface") ||
        api->extension("unknown") || !api->glfwPlatformSupported(GLFW_PLATFORM_NULL))
        Rf_error("Unexpected glfwr API or extension lookup");

    if (!api->acquire(GLFW_PLATFORM_NULL)) Rf_error("Null initialization failed");
    api->glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = api->glfwCreateWindow(80, 40, "null", NULL, NULL);
    if (!window) {
        api->release();
        Rf_error("Null window creation failed");
    }
    int ok = api->acquire(GLFW_ANY_PLATFORM);
    if (ok) {
        if (api->acquire(GLFW_PLATFORM_COCOA)) {
            api->release();
            ok = 0;
        }
        api->release();
        int width = 0, height = 0;
        api->glfwGetWindowSize(window, &width, &height);
        ok = ok && width == 80 && height == 40;
    }
    api->glfwDestroyWindow(window);
    api->release();
    if (!ok || api->glfwGetPlatform() != 0 || api->glfwGetError(NULL) != GLFW_NOT_INITIALIZED)
        Rf_error("Unbalanced shared initialization");
    return Rf_ScalarLogical(1);
}

void attribute_visible R_init_client(DllInfo* dll) {
    static const R_CallMethodDef methods[] = {{"runtime_test", (DL_FUNC)&runtime_test, 0}, {NULL, NULL, 0}};
    R_registerRoutines(dll, NULL, methods, NULL, NULL);
    R_useDynamicSymbols(dll, FALSE);
    R_forceSymbols(dll, TRUE);
}
