//
// Copyright (C) 2026  manfredi90
//
// This file is part of Open Source Scan Converter project.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//

// Output clock generated from the 27MHz crystal: nearest FPGA PLL ratio, with
// the remaining difference to the source handled by phase steps (pll_trim.v).
// All output lines have equal length and all frames equal number of lines.

#include "out_clock.h"

int32_t xclk_rate(const xclk_t *k, uint32_t fp) {
    // frame period error without trim, relative to the effect of one step
    // (1/8 VCO period) per 27MHz clock
    int64_t t = (int64_t)k->h*k->lines*64*k->n*k->c;
    int64_t num = (t - (int64_t)fp*k->m) * 524288;
    int64_t den = (int64_t)fp*k->n;
    return (int32_t)((num + ((num < 0) ? -den : den)/2) / den);
}

int32_t xclk_ff(int32_t rate) {
    // pll_trim.v adds 4 per clock of lag -> output settles XCLK_LATE clocks late
    return rate - 4*XCLK_LATE;
}

int xclk_solve(xclk_t *k) {
    int i;

    // nominal line length first, then nearest ones
    for (i = 0; i <= 2*XCLK_DH_MAX; i++) {
        int32_t best = XCLK_RATE_SOLVE + 1;
        uint16_t bn = 0, bm = 0, bc = 0;
        uint64_t t;

        k->h = k->h_pre + ((i & 1) ? (i+1)/2 : -i/2);
        t = (uint64_t)k->h*k->lines*64;     // output clocks per source frame x64
        // output clock <= XCLK_PCLK_MAX
        if (t*27 > (uint64_t)k->fp*(XCLK_PCLK_MAX/1000000))
            continue;
        // prefer high PFD frequency (27MHz / n)
        for (k->n = 1; k->n <= 5; k->n++) {
            // VCO 650-1250MHz
            uint32_t c_min = (uint32_t)((650ULL*k->fp + 27*t - 1) / (27*t));
            uint32_t c_max = (uint32_t)((1250ULL*k->fp) / (27*t));
            for (k->c = c_min; k->c <= c_max; k->c++) {
                int32_t r;
                k->m = (uint16_t)((t*k->n*k->c + k->fp/2) / k->fp);
                r = xclk_rate(k, k->fp);
                if (r < 0)
                    r = -r;
                if (r < best) {
                    best = r;
                    bn = k->n;
                    bm = k->m;
                    bc = k->c;
                }
            }
            if (best <= XCLK_RATE_SOLVE)
                break;
        }
        if (bn) {
            k->n = bn;
            k->m = bm;
            k->c = bc;
            return 1;
        }
    }
    return 0;
}
