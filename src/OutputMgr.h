// -*- mode: C++ -*-
//
// Copyright (c) 2007, 2008, 2009, 2010, 2011, 2013 The University of Utah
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

#ifndef OUTPUT_MGR_H
#define OUTPUT_MGR_H

#include "StdLibAliases.h"
#include <fstream>
#include <ostream>
#include <string>
#include <vector>

class Variable;

class OutputMgr {
public:
  static OutputMgr *CreateInstance();

  ~OutputMgr();

  static bool create_output_dir(const std::string &dir);

  static void OutputHashFuncDef(std::ostream &out);

  static void OutputHashFuncDecl(std::ostream &out);

  static void OutputHashFuncInvocation(std::ostream &out, int indent);

  static void OutputStepHashFuncInvocation(std::ostream &out, int indent,
                                           int stmt_id);

  static void OutputStepHashFuncDecl(std::ostream &out);

  static void OutputStepHashFuncDef(std::ostream &out);

  static void set_curr_func(const std::string &fname);

  void OutputHeader(int argc, char *argv[], unsigned long seed);

  void Output();

  static const char *hash_func_name;

  static const char *step_hash_func_name;

  static vector<std::string> monitored_funcs_;

private:
  explicit OutputMgr(std::ofstream *ofile);
  OutputMgr(const OutputMgr &) = delete;
  OutputMgr &operator=(const OutputMgr &) = delete;

  std::ostream &get_main_out();

  void OutputPtrResets(ostream &out, const vector<const Variable *> &ptrs);

  void OutputTail(std::ostream &out);

  void OutputMain(std::ostream &out);

  bool is_split();

  std::ofstream *open_one_output_file(int num);

  void init();

  void OutputGlobals();

  void OutputAllHeaders();

  void RandomOutputDefs();

  void RandomOutputVarDefs();

  void RandomOutputFuncDefs();

  static bool is_monitored_func(void);

  static std::string curr_func_;

  std::vector<std::ofstream *> outs;

  std::ofstream *ofile_;
};

#endif // OUTPUT_MGR_H
