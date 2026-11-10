#pragma once

// Passive 3-knob (treble / bass / mid) tone stack, modelled exactly from its circuit.
//
// Circuit (our own values, see ToneStack::Components):
//
//   in ──C1──┬ treble pot R1 (top)        out = treble wiper (unloaded)
//            │   (1-t)·R1 ── out ── t·R1
//            │                          └── node B
//   in ──R4──A──C2── node B
//            A──C3── node M
//   node B ── l·R2 (bass, variable resistor) ── node M ── m·R3 (mid) ── ground
//
// The transfer function H(s) = (b1 s + b2 s² + b3 s³) / (1 + a1 s + a2 s² + a3 s³) was derived
// symbolically from nodal analysis of this circuit, then discretised with the bilinear transform.

namespace celestial {

class ToneStack
{
public:
  struct Components
  {
    double R1 = 220e3; // treble pot
    double R2 = 1e6;   // bass pot
    double R3 = 25e3;  // mid pot
    double R4 = 36e3;  // slope resistor
    double C1 = 390e-12;
    double C2 = 22e-9;
    double C3 = 22e-9;
  };

  struct Analog
  {
    double b[4]; // numerator, powers of s
    double a[4]; // denominator, powers of s
  };

  // Pot positions in 0..1 (already tapered: these are resistance fractions).
  static Analog analogCoefficients(double treble, double bass, double mid, const Components& c);
  static Analog analogCoefficients(double treble, double bass, double mid)
  {
    return analogCoefficients(treble, bass, mid, Components{});
  }

  void prepare(double sampleRate);
  void reset();
  // Real-time safe; call when knobs move (e.g. once per processing chunk).
  void setPositions(double treble, double bass, double mid);
  double process(double x);

private:
  double mSampleRate = 48000.0;
  double mB[4] = {1, 0, 0, 0};
  double mA[4] = {1, 0, 0, 0};
  double mZ[3] = {0, 0, 0};
};

} // namespace celestial
