#' Identify the GLFW library and native window system
#'
#' Reports which version and desktop backend the installed library provides.
#' This query works before opening a display.
#' @details
#' The \code{platform} field reports compiled support. A desktop session still
#' needs a usable display. Set \env{GLFWR_PLATFORM} to \code{auto} (default),
#' \code{native} (require desktop support), or \code{null} (headless only)
#' before installing from source. On Unix, an explicit \option{--with-platform}
#' configure argument takes precedence. Windows uses the environment variable.
#'
#' @section Using GLFW from C and C++:
#' Declare \code{glfwr} in both \code{Imports} and \code{LinkingTo}. Include
#' \code{importFrom(glfwr, glfw_build_info)} in \file{NAMESPACE} to load the
#' provider before your package DLL. Include \file{glfwr/glfwr_r.h} and call
#' \code{glfwr_api_get_v1()} on R's main thread to obtain a pointer to the
#' versioned \code{glfwr_api_v1} table. Use this table for GLFW calls while the
#' namespace is loaded. No additional GLFW linker flags are needed.
#'
#' On the main thread, pair each successful \code{acquire(platform)} with
#' one \code{release()}. Use \code{GLFW_ANY_PLATFORM} to share the active
#' platform or select a desktop backend. For a headless window request
#' \code{GLFW_PLATFORM_NULL} and set \code{GLFW_CLIENT_API} to \code{GLFW_NO_API}.
#' A conflicting explicit platform request fails. The last release terminates
#' GLFW. Destroy owned windows and cursors and detach callbacks before release.
#' Event polling, window hints and the current context may affect other clients.
#' Reset window hints and restore any borrowed current context.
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
