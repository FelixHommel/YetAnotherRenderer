#include "Application.hpp"

#if YAR_DEBUG
#    include <spdlog/common.h>
#endif

#include <spdlog/spdlog.h>

#include <exception>

int main()
{
#if YAR_DEBUG
    spdlog::set_level(spdlog::level::trace);
#endif

    try
    {
        Application app{};
        app.run();
    }
    catch(const std::exception& e)
    {
        spdlog::error("Application threw an error:\n{}", e.what());
        return 1;
    }

    return 0;
}
