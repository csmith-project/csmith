// -*- mode: C++ -*-
//
// Copyright (c) 2007, 2008, 2010, 2011, 2015, 2017 The University of Utah
// All rights reserved.
//
// This file is part of `csmith', a random generator of C programs.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
//   * Redistributions of source code must retain the above copyright notice,
//     this list of conditions and the following disclaimer.
//
//   * Redistributions in binary form must reproduce the above copyright
//     notice, this list of conditions and the following disclaimer in the
//     documentation and/or other materials provided with the distribution.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
// ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
// LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
// SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
// INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
// CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
// ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.

// random.cpp --- utilities for random choice

#include <config.h>

#include <cassert>
#include <cstdlib>

#include "Filter.h"
#include "random.h"

#ifndef HAVE_LRAND48
extern "C" {
extern void srand48(long seed);
extern long lrand48(void);
}
#endif

void seed_random(unsigned long seed) {
#ifdef HAVE_SRAND48_DETERMINISTIC
  // OpenBSD requires a special call to activate the standard,
  // deterministic behavior of `lrand48'.
  srand48_deterministic(seed);
#else
  srand48(seed);
#endif
}

static unsigned long genrand(void) { return lrand48(); }

std::string RandomHexDigits(int num) {
  std::string str;
  while (num--) {
    str += "0123456789ABCDEF"[genrand() % 16];
  }
  return str;
}

std::string RandomDigits(int num) {
  std::string str;
  while (num--) {
    str += "0123456789"[genrand() % 10];
  }
  return str;
}

unsigned int rnd_upto(const unsigned int n, const Filter *f) {
  unsigned int v = genrand() % n;
  if (f) {
    while (f->filter(v)) {
      v = genrand() % n;
    }
  }
  return v;
}

bool rnd_flipcoin(const unsigned int p, const Filter *f) {
  assert(p <= 100);
  if (f) {
    if (f->filter(0)) {
      return true;
    } else if (f->filter(1)) {
      return false;
    }
  }
  return (genrand() % 100) < p;
}

unsigned int rnd_upto_or_zero(const unsigned int n) {
  return n == 0 ? 0 : rnd_upto(n);
}

///////////////////////////////////////////////////////////////////////////////

// Local Variables:
// c-basic-offset: 4
// tab-width: 4
// End:

// End of file.
