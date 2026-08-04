#pragma once

#include "micropython_spi.h"

namespace tt09_levenshtein
{

class Context;

class TinyTapeoutSpi : public MicropythonSpi
{
public:
    explicit TinyTapeoutSpi(Context& context, std::string_view devicePath = {});
};

} // namespace tt09_levenshtein