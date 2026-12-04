#include "InvalidAliasTypeException.h"

#include <format>

InvalidAliasTypeException::InvalidAliasTypeException(const block_t block, const size_t offset)
    : m_block(block),
      m_offset(offset)
{
}

std::string InvalidAliasTypeException::DetailedMessage()
{
    return std::format("Zone tried to alias block {}, offset {} as a different type than was inserted there", m_block, m_offset);
}

char const* InvalidAliasTypeException::what() const noexcept
{
    return "Invalid Zone. Alias of a different type.";
}
