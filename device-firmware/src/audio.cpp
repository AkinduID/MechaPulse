#include "audio.h"

#include <Arduino.h>
#include <arduinoFFT.h>
#include <math.h>

#include "config.h"

namespace {
constexpr uint16_t kSampleCount = audio::sampleCount;
constexpr uint32_t kSampleRateHz = audio::sampleRateHz;

double realSamples[kSampleCount];
double imaginarySamples[kSampleCount];
ArduinoFFT<double> fft(realSamples, imaginarySamples, kSampleCount,
                       kSampleRateHz);
}  // namespace

namespace audio {
void begin() {
  analogReadResolution(12);
  analogSetPinAttenuation(config::microphonePin, ADC_11db);
}

void captureFeatures(Features& features) {
  const uint32_t startMicros = micros();
  double sampleSum = 0;

  for (uint16_t i = 0; i < kSampleCount; ++i) {
    const uint32_t sampleOffsetUs =
        static_cast<uint32_t>(i) * 1000000UL / kSampleRateHz;
    const uint32_t targetMicros = startMicros + sampleOffsetUs;
    while (static_cast<int32_t>(micros() - targetMicros) < 0) {
    }

    const int sample = analogRead(config::microphonePin);
    realSamples[i] = sample;
    imaginarySamples[i] = 0;
    sampleSum += sample;
  }

  const double sampleMean = sampleSum / kSampleCount;
  double absoluteSum = 0;
  double squareSum = 0;
  for (uint16_t i = 0; i < kSampleCount; ++i) {
    realSamples[i] -= sampleMean;
    absoluteSum += fabs(realSamples[i]);
    squareSum += realSamples[i] * realSamples[i];
  }

  features.mean = absoluteSum / kSampleCount;
  features.rms = sqrt(squareSum / kSampleCount);

  fft.windowing(FFTWindow::Hann, FFTDirection::Forward);
  fft.compute(FFTDirection::Forward);
  fft.complexToMagnitude();

  double peaks[3] = {0, 0, 0};
  uint16_t peakBins[3] = {0, 0, 0};
  for (uint16_t bin = 1; bin < kSampleCount / 2; ++bin) {
    const double magnitude = realSamples[bin];
    if (magnitude > peaks[0]) {
      peaks[2] = peaks[1];
      peakBins[2] = peakBins[1];
      peaks[1] = peaks[0];
      peakBins[1] = peakBins[0];
      peaks[0] = magnitude;
      peakBins[0] = bin;
    } else if (magnitude > peaks[1]) {
      peaks[2] = peaks[1];
      peakBins[2] = peakBins[1];
      peaks[1] = magnitude;
      peakBins[1] = bin;
    } else if (magnitude > peaks[2]) {
      peaks[2] = magnitude;
      peakBins[2] = bin;
    }
  }

  const double frequencyPerBin =
      static_cast<double>(kSampleRateHz) / kSampleCount;
  features.ma1 = peaks[0];
  features.ma2 = peaks[1];
  features.ma3 = peaks[2];
  features.f1 = peakBins[0] * frequencyPerBin;
  features.f2 = peakBins[1] * frequencyPerBin;
  features.f3 = peakBins[2] * frequencyPerBin;
}
}  // namespace audio
