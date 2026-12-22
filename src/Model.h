#ifndef MODEL_H
#define MODEL_H

#include "BlackbirdInclude.h"
#include "Streamnode.h"
#include "BoundaryCondition.h"
#include "Options.h"
#include "GriddedData.h"
#include "Raster.h"
#include "NetCDFLayer.h"
#include "Vector.h"
#include "XSection.h"
#include "Reach.h"

class CModel {
public:
  // Member variables
  std::vector<CStreamnode*> *bbsn;                      // A vector of Streamnode objects
  std::vector<CBoundaryCondition*> *bbbc;               // A vector of BoundaryCondition objects
  COptions *bbopt;                                      // A single bb_options object
  std::vector<double> dhand_depth_seq;                  // sequence of depths for dhand
  std::unique_ptr<CGriddedData> c_from_s;               // pointer to GriddedData object for catchments from streamnodes
  CVector spp;                                          // vector object for snapped pourpoints
  std::unique_ptr<CGriddedData> dem;                    // pointer to GriddedData object for DEM
  std::unique_ptr<CGriddedData> hand;                   // pointer to GriddedData object for hand
  std::unique_ptr<CGriddedData> handid;                 // pointer to GriddedData object for hand pourpoints
  std::unique_ptr<CGriddedData> interpdepth;            // pointer to GriddedData object for depth interpolation (raster values [0..1])
  std::unique_ptr<CGriddedData> condhand;               // pointer to GriddedData object for conditional hand
  std::vector<std::unique_ptr<CGriddedData>> dhand;     // vector of pointers to GriddedData objects for dhand
  std::vector<std::unique_ptr<CGriddedData>> dhandid;   // vector of pointers to GriddedData objects for dhand pourpoints
  std::vector<std::string> fp_names;                    // names of flowprofiles read in from .bbb
  double flow_mult;                                     // global flow multiplier read in from .bbb
  std::vector<streamnodeconn*> *snconntbl;              // contains data from the snconntbl extracted from bbg files
  std::vector<FlowSnapshot> snapshot;
  std::vector<pairedcondids> condsnIDs;                 // sequence of node IDs that are conditional
  bool conditional_model;                               // boolean whether the run contains conditional nodes
  bool structure_model;                                 // boolean whether the model contains structures
  std::vector<int> subset_raster_nodes;                 // vector of streamnode IDs that are part of a subset of nodes to be processed in flood mapping.
  std::vector<int> subset_raster_cells;                 // vector of IDs in the HAND raster corresponding to valid streamnode IDs to write

  // Outputs
  std::vector<hydraulic_output *> *hyd_result;                        // hydraulic outputs generated from hyd_compute_profile
  std::vector<std::unique_ptr<CGriddedData>> out_gridded;             // output depth GriddedData objects to be written to file

  // Constructors and destructor
  CModel();
  CModel(const CModel &other);
  ~CModel();

  // Copy assignment operator
  CModel &operator=(const CModel &other);

  // Functions
  void create_raven_profiles();                                   // creates raven profiles for all streamnodes based on normal depth and preprocessed tables
  void hyd_compute_profile();                                     // computes hydraulic profile for all streamnodes
  void check_conveyance_constrictions() const;                    // warns of streamnodes much narrower than their same-reach neighbours
  void calc_output_flows();                                       // calculates flows of all streamnodes based on headwater nodes steady flows and source sinks
  void calc_output_flows_secondpass();                            // calculates flows of all streamnodes in a second or subsequent iteration, once all have been initialized previously. Used in spill calculations
  double update_spill_flows();                                    // updates spill flows via sources and sinks, and returns the max change in flow

  void add_streamnode(CStreamnode*& pSN);                         // adds streamnode to bbsn and maps
  CStreamnode* get_streamnode_by_id(int sid) const;               // returns streamnode using id map
  int get_index_by_id(int id);                                    // returns streamnode index usind id map
  int get_hyd_res_index(int flow_ind, int sid);                   // returns hyd_result index
  void add_snconntbl_row(streamnodeconn*& row);                   // add streamnodeconn row to snconntbl
  void snapshot_headwater_flows();                                // grab snapshot of flows for all headwater streamnodes and store in snapshot vector
  void restore_headwater_flows();                                 // restore all flows for all headwater streamnodes from snapshot vector  

  void write_structure_preproc_hyd_tables(std::ostream& os) const; // writes out the structure preprocessed files

  // conditional streamnode related functions
  void add_condsnid(int id, int mapsto);                          // add ID to the conditional streamnode vector
  bool is_conditional_node(int id) const;                         // checks whether a node is conditional based on ID value
  int get_conditional_condid(int id) const;                       // returns the condID paired ID from a conditional mapsto node ID

  // structure handling
  void update_hydraulic_structures();                             // updates the depthdf tables for each hydraulic structure streamnode

  // I/O Functions defined in StandardOutput.cpp
  std::string FilenamePrepare(std::string filebase) const;        // attaches main_output_dir folder and run_name to filebase
  void WriteGriddedOutput();                                      // writes gridded output to files
  void WriteFullModel() const;                                    // writes full model data to testoutput
  void hyd_result_pretty_print() const;                           // writes hyd_result to testoutput
  void hyd_result_pretty_print_csv() const;                       // writes hyd_result to csv file
  void write_catchments_from_streamnodes_json() const;            // writes data for flows, depths, and wsls for each flow profile to an existing json
  void write_total_flows();                                       // writes out a sum of the total flows in the model, used in debugging of spill flows


  // GIS Functions
  void ReadGISFiles();                                                                                      // reads necessary gis files
  void ReadNetCDFFile(std::string filename);                                                                // reads specified netcdf file
  void ReadNetCDFLayer(CNetCDFLayer *netcdf_obj, int ncid, const std::string &var_name,                          // reads specified netcdf layer
                       int xsize, int ysize, std::vector<double> x_coords,
                       std::vector<double> y_coords, std::string epsg, int depth_index = -1);
  void ReadRasterFile(std::string filename, CRaster *raster_obj);                                           // reads specified raster file
  void ReadVectorFile(std::string filename, CVector &vector_obj);                                           // reads specified vector file
  void postprocess_floodresults();                                                                          // postprocesses flood results based on bbopt method

protected:
  // Private variables
  std::unordered_map<int, int> streamnode_map;            // maps streamnode id to index
  int flow;                                               // index for flow being used in hyd_compute_profile
  double peak_hrs_min;                                    // minimum hydraulic output peak hours required for all streamnodes in hyd_compute_profile
  double peak_hrs_max;                                    // maximum hydraulic output peak hours required for all streamnodes in hyd_compute_profile
  std::vector<double> spp_depths;                         // depths of each spp for a specific flow profile. used in postprocess_floodresults if bbopt->interpolation_postproc_method is an interp method
  std::vector<double> dhand_vals;                         // hand values interpolated from dhand rasters for specific flow profile. used in postprocess_floodresults if bbopt->interpolation_postproc_method is a dhand method
  std::vector<int> dhandid_vals;                          // handids corresponding to dhand_vals for specific flow profile. used in postprocess_floodresults if bbopt->interpolation_postproc_method is a dhand method and interp method

  // Private functions
  void compute_streamnode(CStreamnode *&sn, CStreamnode *&down_sn, std::vector<hydraulic_output *> *&res, CBoundaryCondition *&bc); // helper function used in hyd_compute_profile
  double solve_critical_wsl_brent(const CStreamnode* sn_up, const CStreamnode* sn_down);                             // solver for critical wsl using brent method. 
  double solve_critical_wsl_exhaustive(const CStreamnode* sn_up, const CStreamnode* sn_down);                             // solver for critical wsl using refined exhaustive search.
  double solve_critical_wsl_brent_analytical(const CStreamnode* sn_up, const CStreamnode* sn_down);                  // solver for critical wsl using brent method.          
  
  double solve_wsl_standard_step_brent(const CStreamnode* sn_up, const CStreamnode* sn_down,  double wsl_critical ); // solver for estimated wsl using brent method. used in hyd_compute_profile
  ExhaustiveWSLResult solve_wsl_exhaustive(const CStreamnode* sn_up, const CStreamnode* sn_down); // solver for estimated wsl using exhaustive search. used in hyd_compute_profile

  std::pair<int, int> dhand_bounding_depths(double depth);                                                                           // finds nearest dhands to use in postprocess_floodresults
  void generate_spp_depths(int flow_ind);                                                                                            // generates spp_depths for the flow_ind-th profile. used in postprocess_floodresults
  void generate_dhand_vals(int flow_ind, bool is_interp);                                                                            // generates dhand_vals for the flow_ind-th profile. used in postprocess_floodresults
  void generate_out_gridded(int flow_ind, bool is_interp, bool is_dhand);                                                            // generates an output gridded for the flow_ind-th profile. used in postprocess_floodresults
  void generate_out_gridded2(int flow_ind, enum_ppi_method postprocmethod);                                                       // generates an output gridded for the flow_ind-th profile. used in postprocess_floodresults. Supersedes old method
  void initialize_out_gridded(bool is_dhand);                                                                                        // initializes an output gridded data instance for the flow ind-th profile. used in generate_out_gridded
};

#endif
