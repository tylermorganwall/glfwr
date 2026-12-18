# glfwr

glfwr provides one copy of GLFW 3.4 for R packages in the same process. Its
desktop backends are Cocoa, Win32 and X11. Every build includes GLFW's null
platform, which supports window and input state without a desktop display.
Use `glfw_build_info()` to inspect an installation.

## Using GLFW from C or C++

Declare `Imports: glfwr` and `LinkingTo: glfwr` in DESCRIPTION. Add
`importFrom(glfwr, glfw_build_info)` to NAMESPACE so R loads the provider
before your DLL. Resolve the table on R's main thread, for example in
your package initialization routine.

```c
#include <glfwr/glfwr_r.h>

static const glfwr_api_v1* glfw;

void bind_glfw(void) {
    glfw = glfwr_api_get_v1();
}

int show_window(void) {
    if (!glfw->acquire(GLFW_ANY_PLATFORM)) return 0;
    glfw->glfwDefaultWindowHints();
    GLFWwindow* window = glfw->glfwCreateWindow(640, 480, "Preview", NULL, NULL);
    glfw->glfwDefaultWindowHints();
    int created = window != NULL;
    if (created) {
        glfw->glfwPollEvents();
        glfw->glfwDestroyWindow(window);
    }
    glfw->release();
    return created;
}
```

The header looks up `glfwr_get_api_v1` using `R_GetCCallable()` and checks the
table version and size. Calls through the table need no GLFW linker flags.
The provider registers the getter with `R_RegisterCCallable()`. The table
and all returned function pointers are valid while glfwr stays loaded.

Pair each successful `acquire(platform)` with one `release()` on the main
thread. The first consumer initializes GLFW and the last release terminates
it. An explicit platform request fails when a different platform is already
active. `GLFW_ANY_PLATFORM` shares the active platform or selects a desktop
backend on first use. Request `GLFW_PLATFORM_NULL` explicitly for headless
windows, and use the `GLFW_NO_API` window hint for windows without a context.

Each consumer owns its windows, cursors and callbacks. Destroy or unregister
them before releasing the library or unloading consumer code. GLFW's threading
rules apply. Event polling dispatches callbacks for every consumer. Init and
window hints, monitor and joystick callbacks, the error callback, clipboard,
allocator and timer state are shared. Set window hints immediately before
creating the window and restore the defaults afterward. Save and restore the
previous current context when borrowing a thread for rendering.

The table has typed entries for the portable functions declared by GLFW 3.4.
For native handles and the four functions whose signatures require Vulkan
types, use `extension("glfwFunctionName")` and cast the result to the
corresponding GLFW function pointer type. An unavailable name returns NULL.
For example, a Cocoa C++ client can define `GLFW_EXPOSE_NATIVE_COCOA`,
include `<glfwr/GLFW/glfw3native.h>` after `<glfwr/glfwr_r.h>`, and use
`reinterpret_cast<decltype(&glfwGetCocoaWindow)>(glfw->extension("glfwGetCocoaWindow"))`.

## Building and checking

```sh
R CMD INSTALL .
Rscript --vanilla dev/tools/runtime-test.R
```

The default build selects the host desktop backend when its headers are
available. Linux and FreeBSD desktop builds require X11 development headers.
Set `GLFWR_PLATFORM` to `auto` (default), `native` (require the desktop
backend), or `null` (headless only) before installing from source. For example,
to build and verify a headless installation on Windows or Unix, run these
commands from the package directory in a fresh R session.

```r
Sys.setenv(GLFWR_PLATFORM = "null")
install.packages(".", repos = NULL, type = "source")
Sys.unsetenv("GLFWR_PLATFORM")
stopifnot(glfwr::glfw_build_info()$platform == "null")
```

On Unix, `--configure-args=--with-platform=native` (or `null` or `auto`)
overrides the environment variable. Windows uses the environment variable.

## Why glfwr builds a private copy of GLFW

Consumers share one GLFW instance through the registered C interface.
A matching upstream version alone does not guarantee the required changes
for embedding GLFW in R. The bundled build preserves the host application's
Cocoa delegate, menu and working directory, isolates its Objective-C class
names, and leaves the Windows process DPI policy to the host. It also supports
explicit null-only builds. Installation compiles the pinned sources offline.

The source archive, selected files and local patches are pinned in
`dev/vendor/manifest.json`. To update a local copy of the pinned archive,
place it in an archive directory as `glfw.tar.gz`, then run the commands below.
The maintainer scripts use the R packages digest and jsonlite.

```sh
Rscript dev/tools/vendor.R /path/to/archives
Rscript dev/tools/patch-vendor.R
Rscript dev/tools/verify-vendor.R
Rscript dev/tools/regenerate-mappings.R
```
