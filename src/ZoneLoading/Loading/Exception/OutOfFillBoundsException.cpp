#include "OutOfFillBoundsException.h"

#include <format>

OutOfFillBoundsException::OutOfFillBoundsException(const size_t offset, const size_t size, const size_t bufferSize)
    : m_offset(offset),
      m_size(size),
      m_buffer_size(bufferSize)
{
}

std::string OutOfFillBoundsException::DetailedMessage()
{
    return std::format("Tried to read {} bytes at offset {} of a fill buffer of {} bytes.", m_size, m_offset, m_buffer_size);
}

char const* OutOfFillBoundsException::what() const noexcept
{
    return "Invalid Zone. Read out of fill buffer bounds.";
}
