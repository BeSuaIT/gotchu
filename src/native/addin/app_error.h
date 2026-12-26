#pragma once
#include <string>
#include <stdexcept>
#include "../common/util.h"

class AppError : public std::runtime_error
{
public:
    std::wstring wideMessage;
    explicit AppError(const std::wstring& message)
        : std::runtime_error(util::wideToUtf8(message)), wideMessage(message) {}
};
