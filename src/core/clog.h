#pragma once
#include <string>

namespace clog {

// Initialize — opens %APPDATA%/Cloudy/cloudy.log for append, rotates at 1MB.
void init();

// Log one line with a timestamp prefix.
void line(const char* tag, const std::string& msg);

inline void info (const std::string& m) { line("INFO ", m); }
inline void warn (const std::string& m) { line("WARN ", m); }
inline void fail (const std::string& m) { line("FAIL ", m); }

void shutdown();

} // namespace clog
