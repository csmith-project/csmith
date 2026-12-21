// -*- mode: C++ -*-
//
// Copyright (c) 2007, 2008, 2009, 2010, 2011, 2013, 2014, 2015, 2017 The
// University of Utah All rights reserved.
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

#include "OutputMgr.h"

#include "ArrayVariable.h"
#include "Bookkeeper.h"
#include "CGContext.h"
#include "CGOptions.h"
#include "Common.h"
#include "Constant.h"
#include "Function.h"
#include "FunctionInvocation.h"
#include "Type.h"
#include "VariableSelector.h"
#include "git_version.h"
#include "util.h"
#include <cassert>

static const char runtime_include[] = "\
#include \"csmith.h\"\n\
";

static const char access_once_macro[] = "\
#ifndef ACCESS_ONCE\n\
#define ACCESS_ONCE(v) (*(volatile typeof(v) *)&(v))\n\
#endif\n\
";

using namespace std;

OutputMgr *OutputMgr::CreateInstance() {
  ofstream *ofile = nullptr;
  if (!CGOptions::output_file().empty())
    ofile = new ofstream(CGOptions::output_file().c_str());
  return new OutputMgr(ofile);
}

OutputMgr::OutputMgr(std::ofstream *ofile) : ofile_(ofile) {}

OutputMgr::~OutputMgr() {
  if (ofile_)
    ofile_->close();
  delete ofile_;
}

void OutputMgr::Output() {
  std::ostream &out = get_main_out();
  OutputStructUnionDeclarations(out);
  OutputGlobalVariables(out);
  OutputForwardDeclarations(out);
  OutputFunctions(out);

  if (!CGOptions::nomain())
    OutputMain(out);
  OutputTail(out);
}

std::ostream &OutputMgr::get_main_out() {
  if (ofile_) {
    return *ofile_;
  } else {
    return std::cout;
  }
}

void OutputMgr::OutputMain(std::ostream &out) {
  CGContext cg_context(GetFirstFunction() /* BOGUS -- not in first func. */,
                       Effect::get_empty_effect(), 0);

  FunctionInvocation *invoke =
      FunctionInvocation::make_random(GetFirstFunction(), cg_context);
  out << endl << endl;
  output_comment_line(out, "----------------------------------------");

  if (CGOptions::accept_argc()) {
    out << "int main (int argc, char* argv[])" << endl;
  } else {
    out << "int main (void)" << endl;
  }
  out << "{" << endl;

  // output initializers for global array variables
  OutputArrayInitializers(*VariableSelector::GetGlobalVariables(), out, 1);

  if (CGOptions::blind_check_global()) {
    out << "    ";
    invoke->Output(out);
    out << ";" << endl;
    std::vector<Variable *> &vars = *VariableSelector::GetGlobalVariables();
    for (size_t i = 0; i < vars.size(); i++) {
      vars[i]->output_value_dump(out, "checksum ", 1);
    }
  } else {
    // set up a global variable that controls if we print the hash value after
    // computing it for each global
    out << "    int print_hash_value = 0;" << endl;
    if (CGOptions::accept_argc()) {
      out << "    if (argc == 2 && strcmp(argv[1], \"1\") == 0) "
             "print_hash_value = 1;"
          << endl;
    }

    out << "    platform_main_begin();" << endl;
    if (CGOptions::compute_hash()) {
      out << "    crc32_gentab();" << endl;
    }

    out << "    ";
    invoke->Output(out);
    out << ";" << endl;

    // resetting all global dangling pointer to null per Rohit's request
    if (!CGOptions::dangling_global_ptrs()) {
      OutputPtrResets(out, GetFirstFunction()->dead_globals);
    }

    HashGlobalVariables(out);
    if (CGOptions::compute_hash()) {
      out << "    platform_main_end(crc32_context ^ 0xFFFFFFFFUL, "
             "print_hash_value);"
          << endl;
    } else {
      out << "    platform_main_end(0,0);" << endl;
    }
  }
  out << "    return 0;" << endl;
  out << "}" << endl;
  delete invoke;
}

void OutputMgr::OutputTail(std::ostream &out) {
  if (!CGOptions::concise()) {
    out << endl
        << "/************************ statistics *************************"
        << endl;
    Bookkeeper::output_statistics(out);
    out << "********************* end of statistics **********************/"
        << endl;
    out << endl;
  }
}

void OutputMgr::OutputHeader(int argc, char *argv[], unsigned long seed) {
  std::ostream &out = get_main_out();
  if (CGOptions::concise()) {
    out << "// Options:  ";
    if (argc <= 1) {
      out << " (none)";
    } else {
      for (int i = 1; i < argc; ++i) {
        out << " " << argv[i];
      }
    }
    out << endl;
  } else {
    out << "/*" << endl;
    out << " * This is a RANDOMLY GENERATED PROGRAM." << endl;
    out << " *" << endl;
    out << " * Generator: " << PACKAGE_STRING << endl;
    out << " * Git version: " << git_version << endl;
    out << " * Options:  ";
    if (argc <= 1) {
      out << " (none)";
    } else {
      for (int i = 1; i < argc; ++i) {
        out << " " << argv[i];
      }
    }
    out << endl;
    out << " * Seed:      " << seed << endl;
    out << " */" << endl;
    out << endl;
  }

  if (!CGOptions::longlong()) {
    out << endl;
    out << "#define NO_LONGLONG" << std::endl;
    out << endl;
  }
  if (CGOptions::enable_float()) {
    out << "#include <float.h>\n";
    out << "#include <math.h>\n";
  }

  out << runtime_include << endl;

  if (!CGOptions::compute_hash()) {
    if (CGOptions::allow_int64())
      out << "volatile uint64_t " << Variable::sink_var_name << " = 0;" << endl;
    else
      out << "volatile uint32_t " << Variable::sink_var_name << " = 0;" << endl;
  }
  out << endl;

  out << "static long __undefined;" << endl;
  out << endl;

  if (CGOptions::access_once()) {
    out << access_once_macro << endl;
  }
}

/*
 * resetting pointers to null by outputing "p = 0;"
 */
void OutputMgr::OutputPtrResets(ostream &out,
                                const vector<const Variable *> &ptrs) {
  for (size_t i = 0; i < ptrs.size(); i++) {
    const Variable *v = ptrs[i];
    if (v->isArray) {
      const ArrayVariable *av = static_cast<const ArrayVariable *>(v);
      Constant zero(get_int_type(), "0");
      vector<const Variable *> &ctrl_vars = Variable::get_last_ctrl_vars();
      av->output_init(out, &zero, ctrl_vars, 1);
    } else {
      output_tab(out, 1);
      v->Output(out);
      out << " = 0;";
      outputln(out);
    }
  }
}

//////////////////////////////////////////////////////////////////
