#pragma once

#include "micropython_spi.h"

namespace tt09_levenshtein
{

class Context;

class PicoIceSpi : public MicropythonSpi
{
public:
    explicit PicoIceSpi(Context& context, std::string_view devicePath = {});
};

} // namespace tt09_levenshtein