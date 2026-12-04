#include "MissingAssetNameException.h"

MissingAssetNameException::MissingAssetNameException() = default;

std::string MissingAssetNameException::DetailedMessage()
{
    return "Tried to load an asset without a name.";
}

char const* MissingAssetNameException::what() const noexcept
{
    return "Invalid Zone. Asset without a name.";
}
