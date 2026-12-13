#ifndef GLFWR_R_H
#define GLFWR_R_H
#include "glfwr_api.h"
#include <R_ext/Error.h>
#include <R_ext/Rdynload.h>

/* Resolve on R's main thread while the glfwr namespace is imported. */
static inline const glfwr_api_v1* glfwr_api_get_v1(void) {
    glfwr_get_api_v1_fn getter = (glfwr_get_api_v1_fn)
        R_GetCCallable("glfwr", "glfwr_get_api_v1");
    const glfwr_api_v1* api = getter(1);
    if (!api || api->abi_version != 1 || api->struct_size < sizeof(glfwr_api_v1))
        Rf_error("Incompatible glfwr runtime API");
    return api;
}
#endif
