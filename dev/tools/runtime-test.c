#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <Rinternals.h>
#include <R_ext/Visibility.h>
#include <glfwr/glfwr_r.h>

#ifdef _WIN32
static void check_host_dpi(const glfwr_api_v1* api) {
    if (!api->glfwPlatformSupported(GLFW_PLATFORM_WIN32)) return;

    /* Older Windows versions do not expose the process context query. */
    HMODULE user = LoadLibraryW(L"user32.dll");
    if (!user) Rf_error("Cannot load user32");
    typedef DPI_AWARENESS_CONTEXT (WINAPI *get_context_fn)(HANDLE);
    typedef BOOL (WINAPI *equal_fn)(DPI_AWARENESS_CONTEXT, DPI_AWARENESS_CONTEXT);
    get_context_fn get = (get_context_fn)GetProcAddress(user, "GetDpiAwarenessContextForProcess");
    equal_fn equal = (equal_fn)GetProcAddress(user, "AreDpiAwarenessContextsEqual");
    if (get && equal) {
        DPI_AWARENESS_CONTEXT before = get(GetCurrentProcess());
        int acquired = api->acquire(GLFW_PLATFORM_WIN32);
        if (acquired) api->release();
        DPI_AWARENESS_CONTEXT after = get(GetCurrentProcess());
        if (!acquired || !before || !after || !equal(before, after)) {
            FreeLibrary(user);
            Rf_error("Win32 initialization failed or changed the host DPI context");
        }
    }
    FreeLibrary(user);
}
#endif

static SEXP runtime_test(void) {
    glfwr_get_api_v1_fn get = (glfwr_get_api_v1_fn)
        R_GetCCallable("glfwr", "glfwr_get_api_v1");
    const glfwr_api_v1* api = glfwr_api_get_v1();
    if (get(2) || !api->extension("glfwCreateWindowSurface") ||
        api->extension("unknown") || !api->glfwPlatformSupported(GLFW_PLATFORM_NULL))
        Rf_error("Unexpected glfwr API or extension lookup");

#ifdef _WIN32
    check_host_dpi(api);
#endif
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
