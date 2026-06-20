#include <Arduino.h>
#include <stdarg.h>
#include "deauther.h"

Logger& Logger::instance() {
    static Logger log;
    return log;
}

void Logger::vlog(LogLevel level, const char* fmt, va_list args) {
    if (level < _level) return;

#ifdef SERIAL_DEBUG
    const char* levelStr;
    switch (level) {
        case LOG_DEBUG: levelStr = "DBG"; break;
        case LOG_INFO:  levelStr = "INF"; break;
        case LOG_WARN:  levelStr = "WRN"; break;
        case LOG_ERROR: levelStr = "ERR"; break;
        case LOG_CRIT:  levelStr = "CRT"; break;
        default:        levelStr = "???"; break;
    }

    if (_timestamps) {
        Serial.print("[");
        Serial.print(millis() / 1000);
        Serial.print("s] ");
    }

    if (_prefix) {
        Serial.print(_prefix);
    }

    Serial.print("[");
    Serial.print(levelStr);
    Serial.print("] ");

    char buf[256];
    vsnprintf(buf, sizeof(buf), fmt, args);
    Serial.println(buf);
#endif
}

void Logger::debug(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LOG_DEBUG, fmt, args);
    va_end(args);
}

void Logger::info(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LOG_INFO, fmt, args);
    va_end(args);
}

void Logger::warn(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LOG_WARN, fmt, args);
    va_end(args);
}

void Logger::error(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LOG_ERROR, fmt, args);
    va_end(args);
}

void Logger::crit(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LOG_CRIT, fmt, args);
    va_end(args);
}
