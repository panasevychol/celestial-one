#pragma once

// Speaker cabinet as a convolution with our own synthetic impulse response.
//
// The IR is designed, not recorded: a target magnitude curve (a CabinetCurve) plus a seeded
// "cone break-up" ripple in the mid range (a smooth EQ curve alone sounds like a radio), made
// minimum phase via the real cepstrum. Same length in milliseconds at any sample rate.
//   kGuitarCabinet: closed-back 4x12, close mic, ripple 0.6-6 kHz, ~43 ms.
//   kBassCabinet:   big closed-back 10" cab (8x10-like) without a horn, ripple 0.4-3 kHz, ~85 ms (the
//                   longer IR keeps the low resonance intact).
//
// The convolution has zero latency: the first kBlock taps are applied directly, the rest with
// uniformly partitioned FFT convolution whose inputs are always complete past blocks.

#include <complex>
#include <vector>

namespace celestial {

struct CabinetCurve
{
  const double (*points)[2]; // (Hz, dB), ascending; log-frequency interpolation between points
  int numPoints;
  // Ripple: fades in from `rippleStartHz` to `rippleFullHz`, out from `rippleFadeHz` to `rippleEndHz`.
  double rippleStartHz, rippleFullHz, rippleFadeHz, rippleEndHz;
  double irSeconds;
};

extern const CabinetCurve kGuitarCabinet;
extern const CabinetCurve kBassCabinet;

// Designs the cabinet IR for a sample rate. `rippleDb` = 0 gives the plain target curve (tests).
// Normalised to 0 dB at 1 kHz. Not real-time safe.
std::vector<float> designCabinetIr(double sampleRate, double rippleDb = 2.5, unsigned seed = 7,
                                   const CabinetCurve& curve = kGuitarCabinet);

// Target magnitude (dB) of a cabinet curve at a frequency, without ripple.
double cabinetTargetDb(double hz, const CabinetCurve& curve = kGuitarCabinet);

class Convolver
{
public:
  static constexpr int kBlock = 64;

  // Not real-time safe (allocates). The IR length is rounded up to whole blocks.
  void prepare(const std::vector<float>& ir);
  void reset();

  // Real-time safe. One sample in, one sample out, no latency.
  float process(float x);

private:
  void processBlockTail(); // at each block boundary: tail output for the next block

  int mPartitions = 0;
  std::vector<float> mHead;                       // first kBlock taps, applied directly
  std::vector<std::complex<double>> mTailSpectra; // partitions 1..P-1, (kBlock + 1) bins each
  std::vector<std::complex<double>> mInputSpectra;// ring of the last P input spectra
  int mSpectrumPos = 0;

  std::vector<float> mHistory;  // doubled ring of the last kBlock inputs (direct head)
  int mHistoryPos = 0;
  std::vector<float> mLastTwoBlocks; // 2*kBlock most recent inputs, oldest first
  std::vector<float> mTail;          // tail contribution for the current block
  int mPos = 0;                      // position inside the current block
  std::vector<std::complex<double>> mWork; // 2*kBlock FFT buffer
};

} // namespace celestial
