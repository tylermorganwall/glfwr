#' Identify the GLFW library and native window system
#'
#' Reports which version and desktop backend the installed library provides.
#' This query works before opening a display.
#' @return A list with the GLFW version string and desktop platform
#'   (\code{"cocoa"}, \code{"win32"}, \code{"x11"}, or \code{"null"} for a null-only build).
#' @export
#' @useDynLib glfwr, .registration = TRUE, .fixes = "C_"
#' @examples
#' glfw_build_info()
glfw_build_info <- function() {
  info <- .Call(C_glfwr_build_info)
  list(version = info[[1L]], platform = info[[2L]])
}
