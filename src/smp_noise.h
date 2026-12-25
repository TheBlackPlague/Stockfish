/*
  Stockfish, a UCI chess playing engine derived from Glaurung 2.1
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  Stockfish is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Stockfish is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SMP_NOISE_H_INCLUDED
#define SMP_NOISE_H_INCLUDED

#include "misc.h"
#include "types.h"

namespace Stockfish {

// Each search thread adds its own noise to the evaluations it stores in tables
// shared with other threads, and subtracts its own noise from whatever it reads.
// A thread recovers its own entries exactly, but sees the entries of thread i
// shifted by noise(i) - noise(self), which diversifies pruning decisions in SMP.
//
// In this variant, the noise is a constant per thread, evenly spread over the
// integers in [-Max, Max]. Thread 0 has no noise, so single-threaded search is
// unaffected.
class SmpNoise {
   public:
    static constexpr int EvalMax       = 8;   // In internal Value units
    static constexpr int CorrectionMax = 16;  // In correction history units

    explicit SmpNoise(usize threadIdx) :
        evalNoise(spread(threadIdx, 0x9E3779B9U, EvalMax)),
        correctionNoise(spread(threadIdx, 0x6A09E667U, CorrectionMax)) {}

    // The noise doesn't depend on the entry, hence the unused parameters
    int eval(Key) const { return evalNoise; }
    int correction(usize) const { return correctionNoise; }

   private:
    // Low-discrepancy sequence: the fractional parts of i * step / 2^32 are evenly
    // spread for any number of threads. The steps are the fractional parts of the
    // golden ratio and sqrt(2), which keeps the two noises unrelated.
    // Offset by half of the range so that thread 0 maps to 0.
    static constexpr int spread(usize i, u32 step, int max) {
        const u32 x = u32(i) * step + (1U << 31);
        return int((u64(x) * u64(2 * max + 1)) >> 32) - max;
    }

    int evalNoise, correctionNoise;
};

}  // namespace Stockfish

#endif  // #ifndef SMP_NOISE_H_INCLUDED
