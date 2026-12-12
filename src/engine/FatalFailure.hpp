#pragma once

#include <cstdlib>
#include <print>
#include <string_view>

namespace yar
{

[[noreturn]] void fatal(std::string_view msg)
{
    std::println("FATAL: {}", msg);
    std::exit(1);
}

} // namespace yar

