#pragma once

// 4x oversampling with two cascaded 2x half-band FIR stages (linear phase, fixed latency).
// Streaming: works sample by sample, so results do not depend on how the input is chunked.

#include <array>
#include <vector>

namespace celestial {

// Linear-phase half-band FIR running at the higher rate of a 2x stage.
template <int NumTaps>
class HalfbandFir
{
  static_assert(NumTaps % 2 == 1, "NumTaps must be odd (symmetric, integer delay)");

public:
  static constexpr int kTaps = NumTaps;
  static constexpr int kDelay = (NumTaps - 1) / 2; // in high-rate samples

  // Kaiser-windowed half-band design; `beta` trades transition width for stop-band attenuation.
  void design(double beta);
  void reset();

  // Upsampling: one low-rate input -> two high-rate outputs (zero-stuffing + filter, gain 2).
  void upsample(double x, double& y0, double& y1);
  // Downsampling: two high-rate inputs -> one low-rate output.
  double downsample(double x0, double x1);

private:
  double push(double x); // high-rate FIR step

  std::array<double, NumTaps> mTaps{};
  std::array<double, 2 * NumTaps> mHistory{}; // doubled so the dot product is contiguous
  int mPos = 0;
};

class Oversampler4x
{
public:
  static constexpr int kFactor = 4;
  // Total round-trip latency (up + down) in base-rate samples.
  static constexpr int kLatency = (2 * HalfbandFir<63>::kDelay) / 2 + (2 * HalfbandFir<17>::kDelay) / 4;
  // Both stages' round trips must be whole base-rate samples, or the reported latency is off.
  static_assert((2 * HalfbandFir<63>::kDelay) % 2 == 0 && (2 * HalfbandFir<17>::kDelay) % 4 == 0,
                "oversampler latency must be an integer number of base-rate samples");

  Oversampler4x();
  void reset();

  // `out` receives 4 * n samples.
  void upsample(const float* in, double* out, int n);
  // `in` holds 4 * n samples.
  void downsample(const double* in, float* out, int n);

private:
  HalfbandFir<63> mUp1, mDown1; // base <-> 2x: steep, carries the audio band
  HalfbandFir<17> mUp2, mDown2; // 2x <-> 4x: gentle, content is already band-limited
};

} // namespace celestial
