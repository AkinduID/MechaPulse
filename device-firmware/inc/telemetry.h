#pragma once

#include "audio.h"

namespace telemetry {
bool publishSample(const audio::Features& features);
}  // namespace telemetry
