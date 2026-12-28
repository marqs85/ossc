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

#ifndef OUT_CLOCK_H_
#define OUT_CLOCK_H_

#include <stdint.h>

// PLL phase step rates (pll_trim.v), steps per 27MHz clock x65536
#define XCLK_RATE_MAX   9800    // register value
#define XCLK_RATE_SOLVE 6500    // max. accepted by solver
#define XCLK_LATE       200     // target lag of the output, clocks
#define XCLK_DH_MAX     3       // max. deviation from nominal h_total
#define XCLK_PCLK_MAX   165000000UL

typedef struct {
    uint32_t fp;        // source frame period, 27MHz clocks x64 (interlaced: both fields)
    uint32_t lines;     // output lines per source frame
    uint16_t h_pre;     // nominal output line length
    uint16_t h;         // result: output line length and PLL settings, output = 27MHz x m/(n*c)
    uint16_t n, m, c;
} xclk_t;

// step rate needed with the line length and PLL set (positive: faster)
int32_t xclk_rate(const xclk_t *k, uint32_t fp);
// line length and PLL settings for the source, 0 if none
int xclk_solve(xclk_t *k);
// register value for a rate (keeps the output XCLK_LATE clocks late)
int32_t xclk_ff(int32_t rate);

#endif
