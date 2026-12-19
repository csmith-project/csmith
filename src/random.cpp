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
// 		  Now it's just a wrapper to RandomNumber interface.

#include <config.h>

#include <cassert>
#include <cstdlib>

#include "Filter.h"
#include "RandomNumber.h"
#include "random.h"

std::string RandomHexDigits(int num) {
  RandomNumber *rnd = RandomNumber::GetInstance();
  return rnd->RandomHexDigits(num);
}

std::string RandomDigits(int num) {
  RandomNumber *rnd = RandomNumber::GetInstance();
  return rnd->RandomDigits(num);
}

unsigned int rnd_upto(const unsigned int n, const Filter *f,
                      const std::string *where) {
  RandomNumber *rnd = RandomNumber::GetInstance();
  return rnd->rnd_upto(n, f, where);
}

bool rnd_flipcoin(const unsigned int p, const Filter *f,
                  const std::string *where) {
  RandomNumber *rnd = RandomNumber::GetInstance();
  return rnd->rnd_flipcoin(p, f, where);
}

unsigned int pure_rnd_upto(const unsigned int n, const Filter *f,
                           const std::string *where) {
  if (n == 0)
    return 0; // not a random choice, but we still need to handle it though
  return rnd_upto(n, f, where);
}

bool pure_rnd_flipcoin(const unsigned int n, const Filter *f,
                       const std::string *where) {
  return rnd_flipcoin(n, f, where);
}

///////////////////////////////////////////////////////////////////////////////

// Local Variables:
// c-basic-offset: 4
// tab-width: 4
// End:

// End of file.
