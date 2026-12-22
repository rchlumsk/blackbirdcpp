#ifndef REACH_H
#define REACH_H

#include "Streamnode.h"

class CReach : public CStreamnode {
public:
  // Constructor
  CReach();

  // Functions
  void compute_basic_flow_properties(double flow, COptions *&bbopt); // computes flow properties for reach

  std::unique_ptr<CStreamnode> clone() const override { return std::make_unique<CReach>(*this); }

  void pretty_print() const; // defined in StandardOutput.cpp
};

#endif
