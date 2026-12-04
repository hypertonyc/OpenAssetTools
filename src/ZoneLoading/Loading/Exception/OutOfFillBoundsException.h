#pragma once

#include "LoadingException.h"

#include <cstddef>

class OutOfFillBoundsException final : public LoadingException
{
    size_t m_offset;
    size_t m_size;
    size_t m_buffer_size;

public:
    OutOfFillBoundsException(size_t offset, size_t size, size_t bufferSize);

    std::string DetailedMessage() override;
    char const* what() const noexcept override;
};
