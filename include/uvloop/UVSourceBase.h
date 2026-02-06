#pragma once

#include <uv.h>

namespace uvloop {

// Helper base that owns an uv handle allocated by calloc and frees on close.
class UVSourceBase {
public:
    UVSourceBase() = default;
    virtual ~UVSourceBase();

    UVSourceBase(const UVSourceBase &) = delete;
    UVSourceBase &operator=(const UVSourceBase &) = delete;

protected:
    void cleanup();
    uv_handle_t *m_handle = nullptr;
};

} // namespace uvloop

