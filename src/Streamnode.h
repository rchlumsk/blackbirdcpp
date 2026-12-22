#ifndef STREAMNODE_H
#define STREAMNODE_H

#include <string>
#include "BlackbirdInclude.h"
#include "Options.h"

class CStreamnode {
public:
  // Member variables
  int nodeID;                               // nodeID of streamnode
  enum_nodetype nodetype;                   // type of streamnode. options: REACH, XSECTION
  int downnodeID;                           // nodeID of downstream node
  int upnodeID1;                            // nodeID of first upstream node
  int upnodeID2;                            // nodeID of second upstream node (if applicable)
  std::string stationname;                  // string containing name of station name of streamnode
  double station;                           // station number
  int reachID;                              // reachID of reach containing streamnode
  double ds_reach_length;                   // length of downstream river section towards downnodeID
  double us_reach_length1;                  // length of upstreamn river section towards upnodeID1
  double us_reach_length2;                  // length of upstream river section towards upnodeID2 (if applicable)
  double contraction_coeff;                 // contraction coefficient for use in compouting streamnode properties
  double expansion_coeff;                   // expansion coefficent for use in computing streamnode properties
  double min_elev;                          // minimum elevation of streamnode
  double bed_slope;                         // bed slope of streamnode
  double sn_roughness_multiplier;           // roughness multiplier for the individual streamnode
  bool is_conditional;                      // whether streamnode is a conditional node based on flow (default falses)
  int maps_to;                              // streamnode ID that the streamnode maps to (if conditional)
  bool is_structure;                        // bool whether streamnode is a structure (default false)
  hydraulic_structure hydstructure;         // struct for the hydraulic structure properties
  std::vector<hydraulic_output*> *depthdf;  // contains data from the depthdf extracted from input files
  std::vector<double> upstream_flows;       // combined flows from upstream nodes w/o source/sink
  std::vector<double> flow_sources;         // flow sources to be added to upstream_flows
  std::vector<double> flow_sinks;           // flow sinks to be subtracted from upstream_flows
  std::vector<double> output_flows;         // flows of streamnode w/ source/sink included for each flow profile
  std::vector<double> output_depths;        // depths of streamnode for each flow profile
  std::vector<double> output_wsls;          // water surface levels of streamnode for each flow profile

  std::vector<int> from_ids;                // streamnode IDs that pass water to this streamnode (for conditional nodes)
  std::vector<double> hand_values_cond;     // vector of HAND values (for conditional nodes)

  // For internal use
  hydraulic_output *mm;

  // Constructors and destructor
  CStreamnode();
  CStreamnode(const CStreamnode &other);
  virtual ~CStreamnode();

  // Copy of this node as its real type (CReach, CXSection), so virtual methods such as
  // compute_basic_flow_properties still run on the copy. Never copy a node with
  // std::make_unique<CStreamnode>(*node) or CStreamnode x = *node: that drops the
  // derived part, and the copy's velocity, velocity head and friction slope stay zero.
  virtual std::unique_ptr<CStreamnode> clone() const { return std::make_unique<CStreamnode>(*this); }

  // Copy assignment operator
  CStreamnode &operator=(const CStreamnode &other);

  // Functions
  double compute_normal_depth_old(double flow, double slope, double init_wsl, COptions *bbopt);       // compute wsl based on parameters and streamnode member variables (superseded)
  double compute_normal_depth(double flow, double slope, double init_wsl, COptions *bbopt);           // compute wsl based on parameters and streamnode member variables (using Brent)
  void compute_basic_depth_properties_interpolation(double wsl, COptions*& bbopt);                    // compute basic depth properties with interpolation
  void compute_profile(double flow, double wsl, COptions *bbopt);                                     // compute profile for streamnode
  void compute_profile_next(double flow, double wsl, hydraulic_output *down_mm, COptions *bbopt);     // compute profile for next streamnode
  void compute_peak_hours();                                                                        // computes the peak hours
  double get_total_energy(double H, hydraulic_output *down_mm, COptions *&bbopt);                     // compute total energy for streamnode at junction
  double get_wsl_error(double H, hydraulic_output *down_mm, COptions *&bbopt);						  // compute wsl error for given wsl input
  double get_wsl_residual(double H, hydraulic_output *down_mm, COptions *&bbopt);					  // compute wsl residual for given wsl input
    
  double get_area(double depth) const;                  
  double get_topwidth(double depth) const;  
  double get_alpha(double depth) const;  

  void add_depthdf_row(hydraulic_output*& row);                                                       // add hydraulic_output row to depthdf
  hydraulic_output* get_depthdf_row_from_depth(double depth);                                         // get row of depthdf using the depth of the row

  void add_steadyflow(double flow);                                                                   // add a steadyflow condition to streamnode
  void add_sourcesink(int index, double source, double sink);                                         // add source and sink pair to streamnode

  void calc_output_flows(std::vector<double> upflows);                                                // calculate output flows of streamnode
  void calc_output_flows_headwaternode(COptions *&bbopt);										      // calculate output flows of headwater streamnode

  void pretty_print() const; // defined in StandardOutput.cpp

  void allocate_flowprofiles(int num_fp);   // if needed, allocates space in flowprofile related variables

  void write_preproc_hyd_table(std::ostream &os) const;                                               // writes out property tables back to file (used in debugging structures)

  // Virtual Functions
  virtual void compute_basic_depth_properties(double wsl, COptions *&bbopt) {};                       // compute basic streamnode depth properties
  virtual void compute_basic_flow_properties(double flow, COptions *&bbopt) {};                       // compute basic streamnode flow properties


protected:
  // Private variables
  std::unordered_map<double, int> depthdf_map;  // unordered map relating depths to row indexes of depthdf

  // Private functions
  
};

#endif
