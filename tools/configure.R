# Select the desktop backend without contacting a display or downloading sources.
# R runs configure.win without forwarding --configure-args.
choice <- Sys.getenv("GLFWR_PLATFORM", unset = "auto")
for (arg in commandArgs(TRUE)) {
  if (!startsWith(arg, "--with-platform=")) {
    stop("Unknown configure option: ", arg)
  }
  choice <- sub("^--with-platform=", "", arg)
}
if (!choice %in% c("auto", "native", "null")) {
  stop("GLFWR_PLATFORM or --with-platform must be auto, native, or null")
}
windows <- .Platform$OS.type == "windows"
os <- Sys.info()[["sysname"]]
platform <- if (windows) {
  "win32"
} else {
  switch(os, Darwin = "cocoa", Linux = "x11", FreeBSD = "x11", "null")
}
reason <- paste("No desktop backend for", os)
native_cppflags <- ""
run_pkg <- function(args) {
  if (!nzchar(Sys.which("pkg-config"))) {
    return(character())
  }
  out <- suppressWarnings(system2(
    "pkg-config",
    args,
    stdout = TRUE,
    stderr = FALSE
  ))
  if (!is.null(attr(out, "status"))) character() else out
}
probe_headers <- function(headers, cppflags) {
  previous <- getwd()
  path <- tempfile("configure-probe-", tmpdir = "src")
  dir.create(path)
  path <- normalizePath(path)
  on.exit(
    {
      setwd(previous)
      unlink(path, recursive = TRUE)
    },
    add = TRUE
  )
  setwd(path)
  code <- unlist(lapply(headers, function(header) {
    c(
      paste0("#if !__has_include(<", header, ">)"),
      paste0('#error "GLFWR_MISSING_HEADER: ', header, '"'),
      "#endif"
    )
  }))
  writeLines(c(code, "void glfwr_prerequisite_probe(void) {}"), "probe.c")
  writeLines(paste("PKG_CPPFLAGS =", cppflags), "Makevars")
  output <- suppressWarnings(system2(
    file.path(R.home("bin"), "R"),
    c("CMD", "SHLIB", "probe.c"),
    stdout = TRUE,
    stderr = TRUE
  ))
  status <- attr(output, "status")
  if (is.null(status) || status == 0L) {
    return(character())
  }
  missing <- headers[vapply(
    headers,
    function(header) {
      any(grepl(
        paste0("GLFWR_MISSING_HEADER: ", header),
        output,
        fixed = TRUE
      ))
    },
    logical(1)
  )]
  if (!length(missing)) {
    stop(
      "Compiler prerequisite probe failed:\n",
      paste(output, collapse = "\n")
    )
  }
  missing
}
if (platform == "x11" && choice != "null") {
  headers <- c(
    "X11/Xlib.h",
    "X11/extensions/Xrandr.h",
    "X11/extensions/Xinerama.h",
    "X11/XKBlib.h",
    "X11/Xcursor/Xcursor.h",
    "X11/extensions/XInput2.h",
    "X11/extensions/shape.h"
  )
  pc <- run_pkg(c(
    "--cflags-only-I",
    "x11",
    "xrandr",
    "xinerama",
    "xcursor",
    "xi"
  ))
  native_cppflags <- paste(pc, collapse = " ")
  missing <- probe_headers(headers, native_cppflags)
  if (length(missing)) {
    platform <- "null"
    reason <- paste(
      "Missing native development headers:",
      paste(missing, collapse = ", ")
    )
  }
}
if (choice == "native" && platform == "null") {
  stop(reason)
}
if (choice == "auto" && platform == "null") {
  message(reason)
}
if (choice == "null") {
  platform <- "null"
}
common <- c(
  "context",
  "init",
  "input",
  "monitor",
  "platform",
  "vulkan",
  "window",
  "egl_context",
  "osmesa_context",
  "null_init",
  "null_monitor",
  "null_window",
  "null_joystick"
)
os_sources <- if (windows) {
  c("win32_time", "win32_thread", "win32_module")
} else {
  c(
    if (os == "Darwin") "cocoa_time" else "posix_time",
    "posix_thread",
    "posix_module"
  )
}
desktop <- switch(
  platform,
  win32 = c(
    "win32_init",
    "win32_joystick",
    "win32_monitor",
    "win32_window",
    "wgl_context"
  ),
  cocoa = c(
    "cocoa_init",
    "cocoa_joystick",
    "cocoa_monitor",
    "cocoa_window",
    "nsgl_context"
  ),
  x11 = c(
    "posix_poll",
    "x11_init",
    "x11_monitor",
    "x11_window",
    "xkb_unicode",
    "glx_context",
    if (os == "Linux") "linux_joystick"
  )
)
objects <- paste0("vendor/glfw/src/", c(common, os_sources, desktop), ".o")
defines <- if (platform == "null") "" else paste0("-D_GLFW_", toupper(platform))
if (platform == "cocoa") {
  classes <- c(
    "GLFWApplicationDelegate",
    "GLFWHelper",
    "GLFWWindowDelegate",
    "GLFWContentView",
    "GLFWWindow"
  )
  defines <- paste(
    defines,
    paste0("-D", classes, "=Glfwr", classes, collapse = " ")
  )
}
libs <- if (platform == "cocoa") {
  "-framework Cocoa -framework IOKit -framework CoreFoundation"
} else if (platform == "win32") {
  "-lgdi32"
} else if (windows || os == "Darwin") {
  ""
} else {
  paste(c(if (os == "Linux") "-ldl", "-lpthread -lm"), collapse = " ")
}

# Install the exact GLFW type declarations used by this build.
include <- "inst/include/glfwr/GLFW"
dir.create(include, recursive = TRUE, showWarnings = FALSE)
stopifnot(all(file.copy(
  list.files("src/vendor/glfw/include/GLFW", full.names = TRUE),
  include,
  overwrite = TRUE
)))
makevars <- if (windows) "Makevars.win" else "Makevars"
values <- c(
  defines = defines,
  cppflags = native_cppflags,
  libs = libs,
  objects = paste(objects, collapse = " "),
  makevars = makevars
)
make <- readLines(file.path("src", paste0(makevars, ".in")))
for (key in names(values)) {
  make <- gsub(paste0("@", key, "@"), values[[key]], make, fixed = TRUE)
}
writeLines(make, file.path("src", makevars))
message("glfwr: ", platform, " backend")
