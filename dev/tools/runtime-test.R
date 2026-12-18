platform <- glfwr::glfw_build_info()$platform
args <- commandArgs(trailingOnly = TRUE)
if (length(args)) {
  expected <- match.arg(args, c("native", "null"))
  if ((expected == "null") != (platform == "null")) {
    stop("Expected ", expected, " build, found ", platform)
  }
}
message("Testing installed glfwr backend: ", platform)
include <- system.file("include", package = "glfwr", mustWork = TRUE)
work <- tempfile("glfwr client ")
dir.create(work)
stopifnot(file.copy("dev/tools/runtime-test.c", file.path(work, "client.c")))
writeLines(
  paste0("PKG_CPPFLAGS = -I", shQuote(include)),
  file.path(work, "Makevars")
)
setwd(work)
r <- file.path(R.home("bin"), "R")
stopifnot(system2(r, c("CMD", "SHLIB", "client.c")) == 0L)
dll <- dyn.load(paste0("client", .Platform$dynlib.ext))
test <- getNativeSymbolInfo("runtime_test", dll)
stopifnot(isTRUE(.Call(test)), isTRUE(.Call(test)))
dyn.unload(dll[["path"]])
cat(
  "PASS: runtime lookup, ABI versions, null windows, shared initialization and final release\n"
)
