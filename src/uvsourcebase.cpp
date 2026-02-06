#include "uvloop/uvsourcebase.h"

#include <cstdlib>

namespace uvloop {

UVSourceBase::~UVSourceBase() { cleanup(); }

void UVSourceBase::cleanup() {
    if (!handle_) {
        return;
    }

    auto *h = handle_;
    handle_ = nullptr;
    h->data = nullptr;

    if (!uv_is_closing(h)) {
        uv_close(h, [](uv_handle_t *handle) { std::free(handle); });
    }
}

} // namespace uvloop

