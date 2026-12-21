#ifndef ATTRIBUTE_H
#define ATTRIBUTE_H

#include "StdLibAliases.h"
#include <sstream>
#include <string>
#include <vector>
class AttributeGenerator;

// Base class with pure virtual methods which will be derived as per different
// types of attribute generation
class Attribute {
public:
  // Name of attribute
  string name;
  // Attribute generation probability
  int prob;
  Attribute(const string &, int);
  // Checks attribute probability and generate is accordingly
  virtual string make_random() = 0;
};

// Generates Boolean attributes such as hot, cold, used, unused, deprecated, etc
class BooleanAttribute : public Attribute {
public:
  BooleanAttribute(const string &, int);
  string make_random();
};

// Generates Multi Choice attributes such as visibility("option"),
// no_sanitize("option"), etc
class MultiChoiceAttribute : public Attribute {
public:
  // stores various options of attributes e.g. visibility options - default,
  // hidden, internal and protected
  vector<string> choices;
  MultiChoiceAttribute(const string &, int, const vector<string> &);
  string make_random();
};

// Generates alignment attribute
class AlignedAttribute : public Attribute {
public:
  // log2 of the maximum alignment, e.g. 8 allows alignments up to 2^8
  int alignment;
  AlignedAttribute(const string &, int, int);
  string make_random();
};

// Generates type, label, and variable attributes
class AttributeGenerator {
public:
  // stores instances of Attribute
  vector<Attribute *> attributes;
  void Output(std::ostream &);
};

#endif
