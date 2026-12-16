#pragma once

#include <ctime>

namespace th {

// Thread-safe conversion of the current time to local calendar time.
std::tm localTimeNow();

}  // namespace th
