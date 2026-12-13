info <- glfwr::glfw_build_info()
stopifnot(
  identical(info$version, "3.4.0"),
  info$platform %in% c("cocoa", "win32", "x11", "null")
)
