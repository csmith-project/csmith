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

#include <config.h>

#include "DefaultRndNumGenerator.h"

#include <cassert>
#include <cstdlib>

#include "Filter.h"

DefaultRndNumGenerator *DefaultRndNumGenerator::impl_ = 0;

/*
 *
 */
DefaultRndNumGenerator::DefaultRndNumGenerator(const unsigned long) {
  // Nothing to do
}

/*
 *
 */
DefaultRndNumGenerator::~DefaultRndNumGenerator() {
  // Nothing to do
}

/*
 * Create singleton instance.
 */
DefaultRndNumGenerator *
DefaultRndNumGenerator::make_rndnum_generator(const unsigned long seed) {
  if (impl_)
    return impl_;

  impl_ = new DefaultRndNumGenerator(seed);
  assert(impl_);
  // impl_->seedrand(seed);

  return impl_;
}

/*
 * Return a random number in the range 0..(n-1).
 */
unsigned int DefaultRndNumGenerator::rnd_upto(const unsigned int n,
                                              const Filter *f,
                                              const std::string *) {
  unsigned int v = genrand() % n;
  // ofstream out("rnd.log", ios_base::app);
  // out << g++ << ": " << v << "(" << n << ")" << endl;

  if (f) {
    while (f->filter(v)) {
      v = genrand() % n;
      /*out << g++ << ": " << v << "(" << n << ")" << endl;*/
    }
  }
  // out.close();
  return v;
}

/*
 * Return `true' p% of the time.
 */
bool DefaultRndNumGenerator::rnd_flipcoin(const unsigned int p, const Filter *f,
                                          const std::string *) {
  assert(p <= 100);
  if (f) {
    if (f->filter(0)) {
      return true;
    } else if (f->filter(1)) {
      return false;
    }
  }

  bool rv = (genrand() % 100) < p;
  return rv;
}

unsigned long DefaultRndNumGenerator::genrand(void) {
  return AbsRndNumGenerator::genrand();
}

std::string DefaultRndNumGenerator::RandomHexDigits(int num) {
  std::string str;
  const char *hex1 = AbsRndNumGenerator::get_hex1();
  while (num--) {
    int x = genrand() % 16;
    str += hex1[x];
  }
  return str;
}

std::string DefaultRndNumGenerator::RandomDigits(int num) {
  std::string str;
  const char *dec1 = AbsRndNumGenerator::get_dec1();
  while (num--) {
    int x = genrand() % 10;
    str += dec1[x];
  }
  return str;
}
