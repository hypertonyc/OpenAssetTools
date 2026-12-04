#pragma once

#include "LoadingException.h"

class MissingAssetNameException final : public LoadingException
{
public:
    MissingAssetNameException();

    std::string DetailedMessage() override;
    char const* what() const noexcept override;
};
