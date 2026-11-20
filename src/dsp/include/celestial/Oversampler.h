#pragma once

// 8x oversampling with three cascaded 2x polyphase IIR half-band stages (all-pass pairs).
// 8x rather than 4x: high-gain clipping spends most of its time near hard clipping, and 4x let
// audible aliasing through on high notes at high gain.
//
// Minimum-phase-like: no reported latency (the low-frequency group delay is ~5 samples, 0.1 ms
// at 48 kHz, which hosts and players don't notice). A linear-phase FIR was used before, but any
// reported latency makes REAPER add a whole audio buffer of delay while monitoring.
//
// Coefficients are designed at start-up from an order and a transition bandwidth (elliptic
// half-band design, as in Valenzuela & Constantinides / Laurent de Soras' HIIR).
// Streaming: works sample by sample, so results do not depend on how the input is chunked.

#include <array>

namespace celestial {

// Designs `numCoefs` all-pass coefficients for a half-band filter. `transition` is the
// transition bandwidth relative to the high sample rate (0 < transition < 0.5).
void designHalfband(double* coefs, int numCoefs, double transition);

template <int NumCoefs>
class PolyphaseHalfband
{
public:
  explicit PolyphaseHalfband(double transition) { designHalfband(mCoefs.data(), NumCoefs, transition); }
  void reset() { mState = {}; }

  // One low-rate input -> two high-rate outputs.
  void upsample(double x, double& y0, double& y1)
  {
    double even = x, odd = x;
    for (int i = 0; i < NumCoefs; i += 2)
      even = allpass(i, even);
    for (int i = 1; i < NumCoefs; i += 2)
      odd = allpass(i, odd);
    y0 = even;
    y1 = odd;
  }

  // Two high-rate inputs -> one low-rate output.
  double downsample(double x0, double x1)
  {
    double a = x1, b = x0;
    for (int i = 0; i < NumCoefs; i += 2)
      a = allpass(i, a);
    for (int i = 1; i < NumCoefs; i += 2)
      b = allpass(i, b);
    return 0.5 * (a + b);
  }

  const std::array<double, NumCoefs>& coefs() const { return mCoefs; }

private:
  // First-order all-pass at the low rate (= second order in z^2 at the high rate).
  double allpass(int i, double x)
  {
    State& s = mState[i];
    const double y = (x - s.y) * mCoefs[i] + s.x;
    s.x = x;
    s.y = y;
    return y;
  }

  struct State { double x = 0.0, y = 0.0; };
  std::array<double, NumCoefs> mCoefs{};
  std::array<State, NumCoefs> mState{};
};

class Oversampler
{
public:
  static constexpr int kFactor = 8;
  static constexpr int kLatency = 0; // reported to the host

  Oversampler();
  void reset();

  // `out` receives kFactor * n samples.
  void upsample(const float* in, double* out, int n);
  // `in` holds kFactor * n samples.
  void downsample(const double* in, float* out, int n);

private:
  // base <-> 2x: steep (flat to ~20 kHz at 48 kHz, ~-99 dB stop band).
  PolyphaseHalfband<8> mUp1{0.04}, mDown1{0.04};
  // 2x <-> 4x and 4x <-> 8x: gentle, content is already band-limited (~-70 dB each).
  PolyphaseHalfband<4> mUp2{0.1}, mDown2{0.1};
  PolyphaseHalfband<3> mUp3{0.18}, mDown3{0.18};
};

} // namespace celestial
