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

// Each search thread adds its own noise to every static evaluation it computes,
// and never subtracts it. This diversifies pruning decisions in SMP, similar to
// each thread using a slightly different network.
//
// In this variant, the noise is a hash of the thread and the position, uniform over
// the integers in [-Max, Max], so that it averages out to zero over positions.
// Thread 0 has no noise, so single-threaded search is unaffected.
class SmpNoise {
   public:
    static constexpr int EvalMax = 8;  // In internal Value units

    explicit SmpNoise(usize threadIdx) :
        evalSalt(mix(threadIdx)),
        enabled(threadIdx != 0) {}

    int eval(Key key) const { return enabled ? uniform(key + evalSalt, EvalMax) : 0; }

   private:
    // SplitMix64 finalizer
    static constexpr u64 mix(u64 x) {
        x += 0x9E3779B97F4A7C15ULL;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
        return x ^ (x >> 31);
    }

    // Maps the high half of the hash uniformly onto [-max, max]
    static constexpr int uniform(u64 x, int max) {
        return int(((mix(x) >> 32) * u64(2 * max + 1)) >> 32) - max;
    }

    u64  evalSalt;
    bool enabled;
};

}  // namespace Stockfish

#endif  // #ifndef SMP_NOISE_H_INCLUDED
