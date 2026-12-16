#pragma once

#include <ctime>

namespace ts {

// Thread-safe conversion of the current time to local calendar time.
std::tm localTimeNow();

}  // namespace ts
