unlink(c(
  "src/Makevars",
  "src/Makevars.win",
  "src/glfwr.o",
  "src/extensions.o",
  "src/glfwr.so",
  "src/glfwr.dll"
))
vendor_sources <- list.files(
  "src/vendor/glfw/src",
  "\\.[cm]$",
  full.names = TRUE
)
unlink(sub("\\.[cm]$", ".o", vendor_sources))
unlink("inst/include/glfwr/GLFW", recursive = TRUE)
