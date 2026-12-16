#include "Application.hpp"

#if YAR_DEBUG
#    include <spdlog/common.h>
#endif

#include <spdlog/spdlog.h>

int main()
{
#if YAR_DEBUG
    spdlog::set_level(spdlog::level::trace);
#endif

    try
    {
        Application{}.run();
    }
    catch(...)
    {
        spdlog::error("Application threw an error");
    }

    return 0;
}
