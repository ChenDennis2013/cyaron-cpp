#pragma once

#include <functional>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <syncstream>
#include <utility>

namespace cyaron::log {

using Sink = std::function<void(std::string_view)>;

namespace detail {
inline std::mutex mutex;

inline Sink stream_sink(std::ostream& stream) {
    return [&stream](std::string_view message) { std::osyncstream(stream) << message << '\n'; };
}

inline auto make_sinks(bool info, bool debug) {
    std::map<std::string, Sink, std::less<>> result{
        {"print", stream_sink(std::cout)}, {"error", stream_sink(std::cerr)}};
    if (info) {
        result.emplace("info", stream_sink(std::cout));
        result.emplace("warn", stream_sink(std::cerr));
    }
    if (debug) result.emplace("debug", stream_sink(std::cout));
    return result;
}

inline auto sinks = make_sinks(true, false);

inline void reset(bool info, bool debug) {
    std::lock_guard lock(mutex);
    for (const char* name : {"print", "error", "info", "warn", "debug"}) sinks.erase(name);
    sinks.merge(make_sinks(info, debug));
}
}  // namespace detail

inline void set_quiet() { detail::reset(false, false); }
inline void set_normal() { detail::reset(true, false); }
inline void set_verbose() { detail::reset(true, true); }

inline void register_logfunc(std::string name, Sink sink) {
    std::lock_guard lock(detail::mutex);
    if (sink) detail::sinks.insert_or_assign(std::move(name), std::move(sink));
    else detail::sinks.erase(name);
}

template <class... Args>
void log(std::string_view name, const Args&... args) {
    Sink sink;
    {
        std::lock_guard lock(detail::mutex);
        const auto entry = detail::sinks.find(name);
        if (entry == detail::sinks.end()) return;
        sink = entry->second;
    }
    std::ostringstream message;
    bool first = true;
    const auto append = [&](const auto& arg) {
        if (!std::exchange(first, false)) message << ' ';
        message << arg;
    };
    (append(args), ...);
    sink(message.str());
}

template <class... Args> void debug(const Args&... args) { log("debug", args...); }
template <class... Args> void info(const Args&... args) { log("info", args...); }
template <class... Args> void print(const Args&... args) { log("print", args...); }
template <class... Args> void warn(const Args&... args) { log("warn", args...); }
template <class... Args> void error(const Args&... args) { log("error", args...); }

}  // namespace cyaron::log
