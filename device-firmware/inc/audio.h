#pragma once

namespace audio {
constexpr unsigned int sampleCount = 2048;
constexpr unsigned int sampleRateHz = 16000;

struct Features {
  double rms;
  double mean;
  double ma1;
  double ma2;
  double ma3;
  double f1;
  double f2;
  double f3;
};

void begin();
void captureFeatures(Features& features);
}  // namespace audio
