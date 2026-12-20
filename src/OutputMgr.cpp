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
#include "ExtensionMgr.h"
#include "Function.h"
#include "FunctionInvocation.h"
#include "Type.h"
#include "VariableSelector.h"
#include "git_version.h"
#include "platform.h"
#include "random.h"
#include "util.h"
#include <cassert>
#include <sstream>

const char *OutputMgr::hash_func_name = "csmith_compute_hash";

const char *OutputMgr::step_hash_func_name = "step_hash";

static const char runtime_include[] = "\
#include \"csmith.h\"\n\
";

static const char access_once_macro[] = "\
#ifndef ACCESS_ONCE\n\
#define ACCESS_ONCE(v) (*(volatile typeof(v) *)&(v))\n\
#endif\n\
";

static std::string filename_prefix = "rnd_output";

static std::string global_header = "rnd_globals";

#ifndef WIN32
static std::string dir_sep = "/";
#else
static std::string dir_sep = "\\";
#endif

using namespace std;

vector<string> OutputMgr::monitored_funcs_;

std::string OutputMgr::curr_func_ = "";

void OutputMgr::set_curr_func(const std::string &fname) {
  OutputMgr::curr_func_ = fname;
}

bool OutputMgr::is_monitored_func(void) {
  if (OutputMgr::monitored_funcs_.empty())
    return true;
  auto result =
      find(monitored_funcs_.begin(), monitored_funcs_.end(), curr_func_);
  return (result != monitored_funcs_.end());
}

OutputMgr *OutputMgr::CreateInstance() {
  ofstream *ofile = nullptr;
  if (!CGOptions::output_file().empty())
    ofile = new ofstream(CGOptions::output_file().c_str());
  OutputMgr *mgr = new OutputMgr(ofile);
  mgr->init();
  return mgr;
}

OutputMgr::OutputMgr(std::ofstream *ofile) : ofile_(ofile) {}

OutputMgr::~OutputMgr() {
  for (auto out = outs.begin(); out != outs.end(); ++out) {
    (*out)->close();
    delete (*out);
  }
  outs.clear();
  if (ofile_)
    ofile_->close();
  delete ofile_;
}

ofstream *OutputMgr::open_one_output_file(int num) {
  std::ostringstream ss;
  ss << CGOptions::split_files_dir() << dir_sep << filename_prefix << num
     << ".c";
  ofstream *ofile = new ofstream(ss.str().c_str());
  return ofile;
}

void OutputMgr::init() {
  int max_files = CGOptions::max_split_files();

  if (max_files == 0)
    return;

  for (int i = 0; i < max_files; ++i) {
    ofstream *out = open_one_output_file(i);
    outs.push_back(out);
  }
}

bool OutputMgr::create_output_dir(const std::string &dir) {
  return create_dir(dir.c_str());
}

void OutputMgr::OutputGlobals() {
  std::ostringstream ss;
  ss << CGOptions::split_files_dir() << dir_sep << global_header << ".h";

  ofstream ofile(ss.str().c_str());
  ofile << "#ifndef RND_GLOBALS_H" << std::endl;
  ofile << "#define RND_GLOBALS_H" << std::endl;
  ofile << "#include \"safe_math.h\"" << std::endl;

  string prefix = "extern ";
  OutputGlobalVariablesDecls(ofile, prefix);

  OutputStructUnionDeclarations(ofile);
  ofile << "#endif" << std::endl;
  ofile.close();
}

void OutputMgr::OutputAllHeaders() {
  for (unsigned i = 1; i < outs.size(); ++i) {
    ofstream *out = outs[i];
    *out << "#include <stdint.h>" << std::endl;

    if (CGOptions::paranoid())
      *out << "#include <assert.h>" << std::endl;

    *out << "#include <limits.h>" << std::endl;
    *out << "#include \"" << global_header << ".h\"" << std::endl;
    *out << std::endl;
  }

  *outs[0] << "#include \"" << global_header << ".h\"" << std::endl;

  for (auto j = outs.begin(); j != outs.end(); ++j) {
    ofstream *out = (*j);
    string prefix = "extern ";
    OutputForwardDeclarations(*out);
    *out << std::endl;
  }
}

void OutputMgr::RandomOutputVarDefs() {
  vector<Variable *> *globals = VariableSelector::GetGlobalVariables();
  size_t size = outs.size();
  for (auto i = globals->begin(); i != globals->end(); ++i) {
    int index = rnd_upto_or_zero(size);
    ostream *out = outs[index];
    (*i)->OutputDef(*out, 0);
  }
}

void OutputMgr::RandomOutputFuncDefs() {
  const vector<Function *> &funcs = get_all_functions();
  size_t size = outs.size();
  for (auto i = funcs.begin(); i != funcs.end(); ++i) {
    if ((*i)->is_builtin)
      continue;
    int index = rnd_upto_or_zero(size);
    (*i)->Output(*outs[index]);
  }
}

void OutputMgr::RandomOutputDefs() {
  RandomOutputVarDefs();
  RandomOutputFuncDefs();
}

void OutputMgr::Output() {
  std::ostream &out = get_main_out();
  if (is_split()) {
    OutputGlobals();
    OutputAllHeaders();
    RandomOutputDefs();
  } else {
    OutputStructUnionDeclarations(out);
    OutputGlobalVariables(out);
    OutputForwardDeclarations(out);
    OutputFunctions(out);
  }
  if (CGOptions::step_hash_by_stmt()) {
    OutputMgr::OutputHashFuncDef(out);
    OutputMgr::OutputStepHashFuncDef(out);
  }

  if (!CGOptions::nomain())
    OutputMain(out);
  OutputTail(out);
}

std::ostream &OutputMgr::get_main_out() {
  if (is_split())
    return *(outs[0]);
  else if (ofile_) {
    return *ofile_;
  } else {
    return std::cout;
  }
}

bool OutputMgr::is_split() { return (CGOptions::max_split_files() > 0); }

void OutputMgr::OutputMain(std::ostream &out) {
  CGContext cg_context(GetFirstFunction() /* BOGUS -- not in first func. */,
                       Effect::get_empty_effect(), 0);

  FunctionInvocation *invoke = nullptr;
  invoke = ExtensionMgr::MakeFuncInvocation(GetFirstFunction(), cg_context);
  out << endl << endl;
  output_comment_line(out, "----------------------------------------");

  ExtensionMgr::OutputInit(out);

  // output initializers for global array variables
  OutputArrayInitializers(*VariableSelector::GetGlobalVariables(), out, 1);

  if (CGOptions::blind_check_global()) {
    ExtensionMgr::OutputFirstFunInvocation(out, invoke);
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

    ExtensionMgr::OutputFirstFunInvocation(out, invoke);

    // resetting all global dangling pointer to null per Rohit's request
    if (!CGOptions::dangling_global_ptrs()) {
      OutputPtrResets(out, GetFirstFunction()->dead_globals);
    }

    if (CGOptions::step_hash_by_stmt())
      OutputMgr::OutputHashFuncInvocation(out, 1);
    else
      HashGlobalVariables(out);
    if (CGOptions::compute_hash()) {
      out << "    platform_main_end(crc32_context ^ 0xFFFFFFFFUL, "
             "print_hash_value);"
          << endl;
    } else {
      out << "    platform_main_end(0,0);" << endl;
    }
  }
  ExtensionMgr::OutputTail(out);
  out << "}" << endl;
  delete invoke;
}

void OutputMgr::OutputHashFuncInvocation(std::ostream &out, int indent) {
  output_tab(out, indent);
  out << OutputMgr::hash_func_name << "();" << std::endl;
}

void OutputMgr::OutputStepHashFuncInvocation(std::ostream &out, int indent,
                                             int stmt_id) {
  if (is_monitored_func()) {
    output_tab(out, indent);
    out << OutputMgr::step_hash_func_name << "(" << stmt_id << ");"
        << std::endl;
  }
}

void OutputMgr::OutputStepHashFuncDef(std::ostream &out) {
  out << std::endl;
  out << "void " << OutputMgr::step_hash_func_name << "(int stmt_id)"
      << std::endl;
  out << "{" << std::endl;

  int indent = 1;
  output_tab(out, indent);
  out << "int i = 0;" << std::endl;
  OutputMgr::OutputHashFuncInvocation(out, indent);
  output_tab(out, indent);
  out << "printf(\"before stmt(%d): ";
  out << "checksum = %X\\n\", stmt_id, crc32_context ^ 0xFFFFFFFFUL);"
      << std::endl;

  output_tab(out, indent);
  out << "crc32_context = 0xFFFFFFFFUL; " << std::endl;

  output_tab(out, indent);
  out << "for (i = 0; i < 256; i++) { " << std::endl;
  output_tab(out, indent + 1);
  out << "crc32_tab[i] = 0;" << std::endl;
  output_tab(out, indent);
  out << "}" << std::endl;
  output_tab(out, indent);
  out << "crc32_gentab();" << endl;
  out << "}" << std::endl;
}

void OutputMgr::OutputHashFuncDecl(std::ostream &out) {
  out << "void " << OutputMgr::hash_func_name << "(void);";
  out << std::endl << std::endl;
}

void OutputMgr::OutputStepHashFuncDecl(std::ostream &out) {
  out << "void " << OutputMgr::step_hash_func_name << "(int stmt_id);";
  out << std::endl << std::endl;
}

void OutputMgr::OutputHashFuncDef(std::ostream &out) {
  out << "void " << OutputMgr::hash_func_name << "(void)" << std::endl;
  out << "{" << std::endl;

  size_t dimen =
      Variable::GetMaxArrayDimension(*VariableSelector::GetGlobalVariables());
  if (dimen) {
    vector<const Variable *> &ctrl_vars = Variable::get_new_ctrl_vars();
    OutputArrayCtrlVars(ctrl_vars, out, dimen, 1);
  }
  HashGlobalVariables(out);
  out << "}" << std::endl;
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

  ExtensionMgr::OutputHeader(out);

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

  if (CGOptions::step_hash_by_stmt()) {
    OutputMgr::OutputHashFuncDecl(out);
    OutputMgr::OutputStepHashFuncDecl(out);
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
