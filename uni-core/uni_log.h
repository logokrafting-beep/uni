#pragma once
//======================================================================
//  uni/uni-core/uni_log.h -- one logger for the whole library
//----------------------------------------------------------------------
//  The library used to have two loggers:
//      uni-bpm/unilog.h          void Log(const char tag[], const char msg[])
//                                (not inline -> every .cpp that included it
//                                 defined the symbol again)
//      png/unilog.h              inline log(LogType, string_view), log(Vec2)
//  This header merges both, makes everything inline, adds a severity
//  filter and streamed arguments, and keeps the old spellings working:
//
//      Log("[IMAGE]", " : saved")  -> still works (raw output)
//      log(LOG_INFO, "x = ", 5)    -> streamed arguments
//
//  Note: enumerators keep the LOG_* spelling for easy migration, but they
//  live in namespace uni. raylib also defines global LOG_INFO/LOG_WARNING
//  (TraceLogLevel), so inside the raylib backend the library always writes
//  `::LOG_WARNING` explicitly. Never put `using namespace uni;` into a
//  raylib translation unit.
//======================================================================

#include <cstdlib>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "uni_meta.h"

namespace uni {

//======================================================================
//  Severity
//======================================================================
enum LogType {
    LOG_INFO = 0,
    LOG_DEBUG,
    LOG_WARNING,
    LOG_ERROR,
    LOG_FAIL,     ///< prints and throws std::runtime_error
    LOG_CLEAR,    ///< clears the console
    LOG_PAUSE     ///< waits for one Enter
};

using LogLevel = LogType;

namespace detail {

struct LogState {
    LogType minimum = LOG_DEBUG;
    std::mutex mutex;
};

inline LogState& logState() {
    static LogState state;
    return state;
}

inline const char* levelName(LogType type) {
    switch (type) {
    case LOG_INFO: return "[INFO]";
    case LOG_DEBUG: return "[DEBUG]";
    case LOG_WARNING: return "[WARNING]";
    case LOG_ERROR: return "[ERROR]";
    case LOG_FAIL: return "[FAIL]";
    default: return "[LOG]";
    }
}

inline void writeRaw(std::string_view tag, std::string_view message) {
    std::lock_guard<std::mutex> lock(logState().mutex);
    std::ostream& out = (tag == "[ERROR]" || tag == "[FAIL]") ? std::cerr : std::cout;
    out << tag << " : " << message << '\n';
    out.flush();
}

} // namespace detail

//======================================================================
//  Configuration
//======================================================================
/// Messages below `minimum` are dropped. LOG_FAIL is always emitted.
inline void setLogLevel(LogType minimum) {
#if UNI_NO_LOG
    (void)minimum;
#else
    detail::logState().minimum = minimum;
#endif
}

inline LogType logLevel() { return detail::logState().minimum; }

inline bool logEnabled(LogType type) {
#if UNI_NO_LOG
    return false;
#else
    if (type == LOG_FAIL) return true;
    if (type == LOG_CLEAR || type == LOG_PAUSE) return true;
    return static_cast<int>(type) >= static_cast<int>(detail::logState().minimum);
#endif
}

//======================================================================
//  Console control
//======================================================================
inline void clearConsole() {
#if UNI_NO_LOG
    return;
#else
#if defined(_WIN32)
    std::system("cls");
#else
    std::system("clear");
#endif
    detail::writeRaw("[INFO]", "console cleared");
#endif
}

/// Waits for the user to press Enter (no shell `pause`, no keystroke echo).
inline void pauseConsole(std::string_view prompt = "press ENTER to continue") {
#if UNI_NO_LOG
    (void)prompt;
#else
    detail::writeRaw("[INFO]", std::string(prompt));
    std::cin.get();
#endif
}

//======================================================================
//  Logging
//======================================================================
inline void logImpl(LogType type, std::string_view message) {
    if (!logEnabled(type)) return;
    detail::writeRaw(detail::levelName(type), message);
    if (type == LOG_FAIL) {
        throw std::runtime_error(std::string(message));
    }
}

/// Control overload: log(LOG_CLEAR) / log(LOG_PAUSE) / log(LOG_FAIL).
inline void log(LogType type) {
    if (type == LOG_CLEAR) {
        clearConsole();
    } else if (type == LOG_PAUSE) {
        pauseConsole();
    } else if (type == LOG_FAIL) {
        logImpl(LOG_FAIL, "unspecified failure");
    } else {
        detail::writeRaw("[WARNING]", "log(type) only supports LOG_CLEAR, LOG_PAUSE and LOG_FAIL");
    }
}

/// Streamed overload: log(LOG_INFO, "window ", 800, "x", 600).
template <typename... Args>
inline void log(LogType type, Args&&... args) {
    if (!logEnabled(type)) return;
    std::ostringstream stream;
    (stream << ... << std::forward<Args>(args));
    logImpl(type, stream.str());
}

/// Legacy two-part logger: Log("[IMAGE]", " : saving");
/// Writes exactly `tag + message` (no severity prefix, no filtering).
inline void Log(const char* tag, const char* message) {
#if UNI_NO_LOG
    (void)tag;
    (void)message;
#else
    std::lock_guard<std::mutex> lock(detail::logState().mutex);
    std::cout << (tag ? tag : "") << (message ? message : "") << std::endl;
#endif
}

inline void Log(LogType type, const char* message) {
#if UNI_NO_LOG
    (void)tag;
    (void)message;
#else
    std::lock_guard<std::mutex> lock(detail::logState().mutex);
    std::cout << (uni::detail::levelName(type) ? uni::detail::levelName(type) : "") << " : " << (message ? message : "") << std::endl;
#endif
}

} // namespace uni
