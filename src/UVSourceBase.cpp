#include "uvloop/UVSourceBase.h"

#include <cstdlib>

namespace uvloop {

UVSourceBase::~UVSourceBase() { cleanup(); }

void UVSourceBase::cleanup() {
    if (!m_handle) {
        return;
    }

    auto *h = m_handle;
    m_handle = nullptr;
    h->data = nullptr;

    if (!uv_is_closing(h)) {
        uv_close(h, [](uv_handle_t *handle) { std::free(handle); });
    }
}

} // namespace uvloop

