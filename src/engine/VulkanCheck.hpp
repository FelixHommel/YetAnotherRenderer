#pragma once

#include <cstdlib>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#include <spdlog/spdlog.h>
#include <vulkan/vulkan.h>

#if !defined(YAR_DEBUG)
#    define YAR_DEBUG 0
#endif

namespace std
{

template<>
struct formatter<VkResult> : formatter<int>
{
    auto format(VkResult result, format_context& ctx) const
    {
        return formatter<int>::format(to_underlying(result), ctx);
    }
};

} // namespace std

namespace yar
{

namespace detail
{

template<typename T>
struct chkTraits;

template<>
struct chkTraits<VkResult>
{
    static bool failed(VkResult result) { return result != VK_SUCCESS; }
    static std::string message(VkResult result) { return std::format("Vulkan call returned an error ({})", result); }
    static int exitCode(VkResult result) { return static_cast<int>(result); }
};

template<>
struct chkTraits<bool>
{
    static bool failed(bool result) { return !result; }
    static std::string message([[maybe_unused]] bool result) { return "Call returned can error"; }
    static int exitCode([[maybe_unused]] bool result) { return 1; }
};

} // namespace detail

template<typename T>
inline void chk(T result, std::string_view msg = {})
{
#if YAR_DEBUG
    if(detail::chkTraits<T>::failed(result))
    {
        if(msg.empty())
            spdlog::error("{}", detail::chkTraits<T>::message(result));
        else
            spdlog::error("{}: {}", detail::chkTraits<T>::message(result), msg);

        std::exit(detail::chkTraits<T>::exitCode(result));
    }
#endif
}

} // namespace yar

