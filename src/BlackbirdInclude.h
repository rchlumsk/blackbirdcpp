#ifndef BLACKBIRDINCLUDE_H
#define BLACKBIRDINCLUDE_H

#define _BBNETCDF_

#ifdef netcdf
#define _BBNETCDF_      // if Makefile is used this will be automatically be uncommented if netCDF library is available
#endif
#ifdef _BBNETCDF_
#include <netcdf>
#endif

#include <algorithm>
#include <cmath>
#include <cpl_conv.h>
#include <cstring>
#include <filesystem>
#include <functional>
#include <fstream>
#include <gdal_priv.h>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <math.h>
#include <memory>
#include <ogrsf_frmts.h>
#include <png.h>
#include <set>
#include <stdlib.h>
#include <string>
#include <strstream>
#include <sstream>
#include <unordered_map>
#include <valarray>
#include <vector>

//*****************************************************************
// Global Variables (necessary, but minimized, evils)
//*****************************************************************
extern std::string g_output_directory; ///< Had to be here to avoid passing Options structure around willy-nilly
extern bool   g_suppress_warnings;///< Had to be here to avoid passing Options object around willy-nilly

// Program version
const std::string __BLACKBIRD_VERSION__ = "1.1.0";
//*****************************************************************
// Global Constants
//*****************************************************************
const double ALMOST_INF = 1e99;   ///< Largest possible double value to be used
const double PRETTY_SMALL = 1e-8; ///< useful small tolerance for zero tests
const double REAL_SMALL = 1e-12;  ///< Smallest possible double value to be used
const double PI = 3.1415926535898; ///< Double approximation of pi

const double HEADWATER               = -111111; // arbitrary value indicating that a node is a headwater node
const double PLACEHOLDER             = -222222; // arbitrary value indicating a placeholder value
const std::string PLACEHOLDER_STR    = "-222222";  // arbitrary value indicating a placeholder string value
const double GRAVITY                 = 9.81; // gravitational acceleration, N/kg
const double RHO                     = 1000; // density of water, kg/m3
const double PSI                     = GRAVITY * RHO; // specific weight of water, N/m3

//units conversion constants
const double SEC_PER_DAY = 86400;    ///< days to seconds
const double MIN_PER_DAY = 1440;     ///< days to minutes
const double SEC_PER_HR = 3600;      ///< hours to seconds
const double DAYS_PER_YEAR = 365.25; ///< years to days
const double HR_PER_DAY = 24;        ///< days to hours
const double DAYS_PER_MONTH[12] = {31,28,31,30,31,30,31,31,30,31,30,31};   ///< Array of doubles containing the number of days in each month

//decision constants
const double  TIME_CORRECTION         =0.0001;                                  ///< [d]      offset for time series min/max functions

//*****************************************************************
//Exit Strategies
//*****************************************************************

///////////////////////////////////////////////////////////////////
/// \brief Series of codes containing possible reasons for exiting
//
enum exitcode
{
  BAD_DATA,       ///< For bad input provided by user (requires immediate exit from program)
  BAD_DATA_WARN,  ///< For bad input provided by user (requires shutdown prior to simulation)
  RUNTIME_ERR,    ///< For runtime error (bad programming)
  FILE_OPEN_ERR,  ///< For bad file open (requires immediate exit)
  BLACKBIRD_OPEN_ERR, ///< for bad BlackbirdErrors.txt file open
  STUB,           ///< Stub function
  OUT_OF_MEMORY,  ///< When out of memory
  SIMULATION_DONE ///< Upon completion of the simulation
};

void FinalizeGracefully(const char* statement, exitcode code);  //defined in BlackbirdMain.cpp
void ExitGracefully(const char* statement, exitcode code);      //defined in BlackbirdMain.cpp

/////////////////////////////////////////////////////////////////
/// \brief In-line function that calls ExitGracefully function in the case of condition
///
/// \param condition [in] Boolean indicating if program should exit gracefully
/// \param statement [in] String to print to user upon exit
/// \param code [in] Code to determine why the system is exiting
//
inline void ExitGracefullyIf(bool condition, const char* statement, exitcode code)
{
  if (condition) { ExitGracefully(statement, code); }
}

//*****************************************************************
//Structures
//*****************************************************************

// structure for hydraulic output, stores and later outputs all hydraulic property results for streamnodes
struct hydraulic_output {
  int nodeID;
  int reachID;
  int downnodeID;
  int upnodeID1;
  int upnodeID2;
  std::string stationname;
  double station;
  double reach_length_DS;
  double reach_length_US1;
  double reach_length_US2;
  double flow;
  double flow_lob;
  double flow_main;
  double flow_rob;
  double min_elev;
  double wsl;
  double depth;
  double hyd_depth;
  double hyd_depth_lob;
  double hyd_depth_main;
  double hyd_depth_rob;
  double top_width;
  double top_width_lob;
  double top_width_main;
  double top_width_rob;
  double velocity;
  double velocity_lob;
  double velocity_main;
  double velocity_rob;
  double k_total;
  double k_lob;
  double k_main;
  double k_rob;
  double alpha;
  double area;
  double area_lob;
  double area_main;
  double area_rob;
  double hradius;
  double hradius_lob;
  double hradius_main;
  double hradius_rob;
  double wet_perimeter;
  double wet_perimeter_lob;
  double wet_perimeter_main;
  double wet_perimeter_rob;
  double energy_total;
  double velocity_head;
  double pressure_head;
  double froude;
  double sf;
  double sf_avg;
  double sbed;
  double length_effective;
  double head_loss;
  double manning_lob;
  double manning_main;
  double manning_rob;
  double manning_composite;
  double k_total_areaconv;
  double k_total_roughconv;
  double k_total_disconv;
  double alpha_areaconv;
  double alpha_roughconv;
  double alpha_disconv;
  double nc_equalforce;
  double nc_equalvelocity;
  double nc_wavgwp;
  double nc_wavgarea;
  double nc_wavgconv;
  double nc_invmanning;
  double depth_critical;
  int cp_iterations;
  double k_err;
  double ws_err;
  double length_energyloss;
  double length_effectiveadjusted;
  double bed_slope;
  double peak_hrs_required;

  // Constructor
  hydraulic_output()
      : nodeID(0), reachID(0), downnodeID(0), upnodeID1(0), upnodeID2(0),
        stationname(""), station(0.0), reach_length_DS(0.0),
        reach_length_US1(0.0), reach_length_US2(0.0), flow(0.0), flow_lob(0.0),
        flow_main(0.0), flow_rob(0.0), min_elev(0.0), wsl(0.0), depth(0.0),
        hyd_depth(0.0), hyd_depth_lob(0.0), hyd_depth_main(0.0),
        hyd_depth_rob(0.0), top_width(0.0), top_width_lob(0.0),
        top_width_main(0.0), top_width_rob(0.0), velocity(0.0),
        velocity_lob(0.0), velocity_main(0.0), velocity_rob(0.0), k_total(0.0),
        k_lob(0.0), k_main(0.0), k_rob(0.0), alpha(0.0), area(0.0),
        area_lob(0.0), area_main(0.0), area_rob(0.0), hradius(0.0),
        hradius_lob(0.0), hradius_main(0.0), hradius_rob(0.0),
        wet_perimeter(0.0), wet_perimeter_lob(0.0), wet_perimeter_main(0.0),
        wet_perimeter_rob(0.0), energy_total(0.0), velocity_head(0.0),pressure_head(0.0),
        froude(0.0), sf(0.0), sf_avg(0.0), sbed(0.0), length_effective(0.0),
        head_loss(0.0), manning_lob(0.0), manning_main(0.0), manning_rob(0.0),
        manning_composite(0.0), k_total_areaconv(0.0), k_total_roughconv(0.0),
        k_total_disconv(0.0), alpha_areaconv(0.0), alpha_roughconv(0.0),
        alpha_disconv(0.0), nc_equalforce(0.0), nc_equalvelocity(0.0),
        nc_wavgwp(0.0), nc_wavgarea(0.0), nc_wavgconv(0.0), nc_invmanning(0.0), depth_critical(0.0),
        cp_iterations(0), k_err(0.0), ws_err(0.0), length_energyloss(0.0),
        length_effectiveadjusted(0.0), bed_slope(0.0), peak_hrs_required(0.0) {}

  // Copy Constructor
  hydraulic_output(const hydraulic_output &other) = default;

  // Zero hydraulic solution values for skipped headwaters or low flow/depths below tolerance
  void zero_hydraulic_output()
  {
    depth = 0.0;
    k_total = 0.0;
    alpha = 0.0;
    area = 0.0;
    hradius = 0.0;
    wet_perimeter = 0.0;
    manning_composite = 0.0;
    length_effective = 0.0;
    hyd_depth = 0.0;
    top_width = 0.0;
    k_total_areaconv = 0.0;
    k_total_disconv = 0.0;
    k_total_roughconv = 0.0;
    alpha_areaconv = 0.0;
    alpha_disconv = 0.0;
    alpha_roughconv = 0.0;
    nc_equalforce = 0.0;
    nc_equalvelocity = 0.0;
    nc_wavgwp = 0.0;
    nc_wavgarea = 0.0;
    nc_wavgconv = 0.0;
    nc_invmanning = 0.0;
    length_effectiveadjusted = 0.0;
  }
  
};

//*****************************************************************
//Enumerables
//*****************************************************************
// Streamnode type
enum enum_nodetype
{
  REACH,
  XSECTION
};

// Model type
enum enum_mt_method
{
  HAND_MANNING,
  STEADYFLOW
};

// Regime type
enum enum_rt_method
{
  SUBCRITICAL,
  SUPERCRITICAL,
  MIXED
};

// Solver method
enum enum_sm_method
{
  BRENT,
  SECANT,
  EXHAUSTIVE
};

// Friction slope method
enum enum_fs_method
{
  AVERAGE_CONVEYANCE,
  AVERAGE_FRICTION,
  GEOMETRIC_FRICTION,
  HARMONIC_FRICTION,
  REACH_FRICTION
};

// Manning composite method
enum enum_mc_method
{
  EQUAL_FORCE,
  WEIGHTED_AVERAGE_AREA,
  WEIGHTED_AVERAGE_WETPERIMETER,
  WEIGHTED_AVERAGE_CONVEYANCE,
  EQUAL_VELOCITY,
  BLENDED_NC
};

// X-section conveyance method
enum enum_xsc_method
{
  OVERBANK_CONVEYANCE,
  DEFAULT_CONVEYANCE,
  COORDINATE_CONVEYANCE,
  DISCRETIZED_CONVEYANCE_XS,
  AREAWEIGHTED_CONVEYANCE_ONECALC_XS,
  AREAWEIGHTED_CONVEYANCE
};

// Interp methods
enum enum_interp_method
{
    INTERP_RASTER,
    POURPOINT_SHP
};

// Reach integraton method
enum enum_ri_method
{
  EFFECTIVE_LENGTH,
  REACH_LENGTH
};

// Length effective method
enum enum_le_method
{
  AVERAGE,
  DOWNSTREAM,
  UPSTREAM
};

// Post-processing interpolation method
enum enum_ppi_method
{
  NONE,
  CATCHMENT_HAND,
  CATCHMENT_DHAND,
  INTERP_HAND,
  INTERP_DHAND,
  INTERP_DHAND_WSLCORR
};

// Boundary condition type
enum enum_bc_type
{
  NORMAL_DEPTH,
  SET_WSL,
  SET_DEPTH,
  SET_ALL_DEPTHS
};

// DHand post-processing method
enum enum_dh_method
{
  INTERPOLATE,
  FLOOR
};

// DHand post-processing method
enum enum_gridded_format
{
  RASTER,
  NETCDF,
  PNG
};

// Grid export data types
enum enum_grid_type
{
  DEPTH,
  WSL,
  VELOCITY
};

// Flow regime types
enum enum_flow_regimes
{
    OPEN_CHANNEL_FLOW,
    PRESSURE_FLOW,
    WEIR_FLOW, // only used for WEIR structures, not bridges or culverts
    COMBINED_WEIR_PRESSURE_FLOW
};

// Structure types
enum enum_struc_type
{
    BRIDGE,
    CULVERT_CIRCULAR
};

//*****************************************************************
//structs
//*****************************************************************

// structure for streamnode connections, used in recurrent flow calculations
struct streamnodeconn {
  int nodeID;
  int adjnodeID;
  double minhand1;
  double minhand2;
  double minelev1;
  double minelev2;
  int reachID;
  int transfer;

  // Constructor
  streamnodeconn() : nodeID(0), adjnodeID(0), minhand1(0), minhand2(0), minelev1(0), minelev2(0), reachID(0), transfer(0) {}

  // Copy Constructor
  streamnodeconn(const streamnodeconn &other) = default;
};

// flow regimes for use in evaluating structures
struct flow_regime {
  enum_flow_regimes regime = OPEN_CHANNEL_FLOW; // default to open channel flow
    double weir_flow = 0.0;
    double pressure_flow = 0.0;
    double open_channel_flow = 0.0;
};

// structure for paired conditional IDs
struct pairedcondids {
    int id1;
    int id2;

    pairedcondids() : id1(-1), id2(-1) {}
    pairedcondids(int a, int b) : id1(a), id2(b) {}
};

// structure for flow snapshot
struct FlowSnapshot {
    std::vector<double> output_flows;
    // std::vector<double> upstream_flows;
    // std::vector<double> flow_sources;
    // std::vector<double> flow_sinks;

    // Default constructor
    FlowSnapshot() = default;

    // Copy constructor
    FlowSnapshot(const FlowSnapshot& other)
        : output_flows(other.output_flows)
       //    upstream_flows(other.upstream_flows),
       //    flow_sources(other.flow_sources),
       //    flow_sinks(other.flow_sinks)
    {}
};

// structure for exhaustive WSL calculation
struct ExhaustiveWSLResult {
    double wsl_critical;   // min-energy WSL
    double wsl_estimated;  // chosen WSL based on Froude threshold
};

// structure for hydraulic structures tied to streamnodes
struct hydraulic_structure {
    int nodeID = -1;

    // common fields
    // std::string type;
    enum_struc_type type = enum_struc_type::BRIDGE;
    double deck_thickness = 0.5;   // thickness of the deck from soffit to overtopping
    double structure_manning_roughness = 0.02; // default concrete/CSP roughness
    double length = -1.0;       // -1 means "not provided"

    // culvert-specific
    double diameter = 1.0;         // diameter of a circular culvert
    int barrels = 1;               // number of culvert barrels
    double bottom_height = 0.0;    // height of the bottom of the structure, including any obstruction or offset (i.e., perched culverts)
    // note: bottom_height is indepdent of diameter, it is assumed that the culvert is offset by the bottom_height from the thalweg, and bottom of the culvert starts at bottom_height, and the top of the culvert is at
    // bottom_height + diameter. This allows for perched culverts to be modeled.

    // bridge-specific
    double width = 2;               // width of the bridge opening
    double height = 1.0;            // height of the bridge opening from thalweg to soffit

    // loss coefficients
    double contraction_coeff = 0.3; // default for hydraulic structures
    double expansion_coeff = 0.5;   // default for hydraulic structures
    double ee_coeff = 0.2;          // enter and exit loss coeff
    double press_coeff = 0.3;       // additional loss term for pressure flow

    // discharge coefficients
    double weir_discharge_coeff = 1.6;      // coefficient of discharge for weir flow, used in the weir equation for computing flow
    double orifice_discharge_coeff = 0.8;   // coefficient of discharge for submerged flow, used in the pressure flow equations (orifice equation)
    double sluice_discharge_coeff = 0.5;    // coefficient of discharge for partially submerged flow, used in the pressure flow equations (sluice gate equation)

    // Default constructor
    hydraulic_structure() = default;

    // Copy constructor
    hydraulic_structure(const hydraulic_structure& other)
        : nodeID(other.nodeID),
          type(other.type),
          deck_thickness(other.deck_thickness),
          bottom_height(other.bottom_height),
          structure_manning_roughness(other.structure_manning_roughness),
          length(other.length),
          diameter(other.diameter),
          barrels(other.barrels),
          width(other.width),
          height(other.height),
          contraction_coeff(other.contraction_coeff),
          expansion_coeff(other.expansion_coeff),
          ee_coeff(other.ee_coeff)
    {}

    // ---------------------------------------------------------
    // Validation routines
    // ---------------------------------------------------------

    // Quick boolean validation
    bool validate() const {
        if (nodeID < 0) return false;
        // if (type.empty()) return false;

        if (type == enum_struc_type::CULVERT_CIRCULAR) {
            if (diameter <= 0.0) return false;
            if (barrels <= 0) return false;
        }

        if (type == enum_struc_type::BRIDGE) {
            if (width <= 0.0) return false;
            if (height <= 0.0) return false;
            // if (length <= 0.0) return false;
            if (contraction_coeff < 0.0 || expansion_coeff < 0.0 || ee_coeff < 0.0 || press_coeff < 0.0) return false;
        }

        if (structure_manning_roughness <= 0.0) return false;
        if (deck_thickness < 0.0) return false;
        if (bottom_height < 0.0) return false;
        if (weir_discharge_coeff < 0.0 || orifice_discharge_coeff < 0.0 || sluice_discharge_coeff < 0.0) return false;

        return true;
    }

    // Detailed error-reporting validation
    std::vector<std::string> validate_errors() const {
        std::vector<std::string> errors;

        if (nodeID < 0)
            errors.emplace_back("nodeID must be >= 0.");

        // if (type.empty())
        //     errors.emplace_back("type must be specified (CULVERT or BRIDGE).");

        if (structure_manning_roughness <= 0.0)
            errors.emplace_back("structure_manning_roughness must be > 0.");

        if (deck_thickness < 0.0)
            errors.emplace_back("deck_thickness must be >= 0.");

        if (bottom_height < 0.0)
            errors.emplace_back("bottom_height must be >= 0.");

        // if (length < 0.0)
        //     errors.emplace_back("length must be provided and be >= 0.");


        if (type == enum_struc_type::CULVERT_CIRCULAR) {
            if (diameter <= 0.0)
                errors.emplace_back("CULVERT requires diameter > 0.");
            if (barrels <= 0)
                errors.emplace_back("CULVERT requires barrels >= 1.");
        }

        if (type == enum_struc_type::BRIDGE) {
            if (width <= 0.0)
                errors.emplace_back("BRIDGE requires width > 0.");
            if (height <= 0.0)
                errors.emplace_back("BRIDGE requires height > 0.");
            if (contraction_coeff < 0.0)
                errors.emplace_back("BRIDGE contraction_coeff must be >= 0.");
            if (expansion_coeff < 0.0)
                errors.emplace_back("BRIDGE expansion_coeff must be >= 0.");
            if (ee_coeff < 0.0)
                errors.emplace_back("BRIDGE ee_coeff must be >= 0.");
        }

        return errors;
    }

    // Convenience: throw exception if invalid
    void assert_valid() const {
        auto errs = validate_errors();
        if (!errs.empty()) {
            std::ostringstream oss;
            oss << "Invalid hydraulic_structure for node " << nodeID << ":\n";
            for (const auto& e : errs) oss << "  - " << e << "\n";
            throw std::runtime_error(oss.str());
        }
    }

    // ---------------------------------------------------------
    // Hydraulic routines
    // ---------------------------------------------------------

    // returning of a flow regime based on depth
    enum_flow_regimes get_flow_regime(double depth) const { // Made the function const
        if (depth < 0) {
            throw std::runtime_error("Depth cannot be negative when checking flow regime.");
        } else {
            switch (type) {
            case enum_struc_type::CULVERT_CIRCULAR:
                if (depth < diameter + bottom_height) {
                    return OPEN_CHANNEL_FLOW;
                } else if (depth > diameter + bottom_height && depth < diameter + bottom_height + deck_thickness) {
                    return PRESSURE_FLOW;
                } else if (depth > diameter + bottom_height + deck_thickness) {
                    return COMBINED_WEIR_PRESSURE_FLOW;
                }
                break; // Added break to prevent fallthrough
            case enum_struc_type::BRIDGE:
                if (depth < height) {
                    return OPEN_CHANNEL_FLOW;
                } else if (depth > height && depth < height + deck_thickness) {
                    return PRESSURE_FLOW;
                } else if (depth > height + deck_thickness) {
                    return COMBINED_WEIR_PRESSURE_FLOW;
                }
                break; // Added break to prevent fallthrough
            default:
                throw std::runtime_error("Unknown structure type when checking flow regime.");
            }
        }
        throw std::runtime_error("Invalid depth or structure type when checking flow regime."); // Added fallback return
    }

    // Calculate the pressure head 
    // computes the pressure based on the depth, automatically determining the regime type from depth as well
    // note: does not return pressure head but pressure, should correct this if it gets used long term
    double calc_pressure_head(double depth) {
      flow_regime fr;
      fr.regime = get_flow_regime(depth);

      switch (fr.regime) {
      case enum_flow_regimes::PRESSURE_FLOW:

            switch (type) {
            case enum_struc_type::BRIDGE: return std::max(0.0, depth - height);
            case enum_struc_type::CULVERT_CIRCULAR: return std::max(0.0, depth - diameter - bottom_height);
            default: return 0.0;
            }
            break;
      case enum_flow_regimes::COMBINED_WEIR_PRESSURE_FLOW:
            switch (type) {
            case enum_struc_type::BRIDGE: return std::max(0.0, deck_thickness);
            case enum_struc_type::CULVERT_CIRCULAR: return std::max(0.0, deck_thickness);
            default: return 0.0;
            }
            break;
      default: return 0.0;
      }        

    return(0.0); // xxx / PSI? to get actual pressure head and not just pressure
    }
};

//*****************************************************************
//Common Functions (inline)
//*****************************************************************

///////////////////////////////////////////////////////////////////
/// \brief Converts string parameter to integer type
/// \param *s1 [in] String to be converted to integer
/// \return Integer format of passed string
//
inline int s_to_i(const char *s1) { return (int)atof(s1); }

///////////////////////////////////////////////////////////////////
/// \brief Converts string parameter to long long integer type
/// \param *s1 [in] String to be converted to long long integer
/// \return Integer format of passed string
//
inline long long int s_to_ll(const char *s1) { return atoll(s1); }

///////////////////////////////////////////////////////////////////
/// \brief Converts string parameter to double type
/// \param *s1 [in] String to be converted to double
/// \return Double format of passed string
//
inline double s_to_d(const char *s1) { return atof(s1); }

///////////////////////////////////////////////////////////////////
/// \brief returns true if character string is long integer
/// \return true if character string is long integer
//
inline bool StringIsLong(const char* s1)
{
  char* p;
  strtol(s1, &p, 10);
  return !(*p);
}

///////////////////////////////////////////////////////////////////
/// \brief returns true if character string is double
/// \return true if character string is double
//
inline bool StringIsDouble(const char *s1) {
  char *p;
  strtod(s1, &p);
  return !(*p);
}

///////////////////////////////////////////////////////////////////
/// \brief Conveyance calculation for valarrays
/// \return conveyance
//
inline std::valarray<double> ConvCalc(std::valarray<double> n,
                                      std::valarray<double> A,
                                      std::valarray<double> Rh) {
  std::valarray<double> res = (1. / n) * A * std::pow(Rh, 2. / 3.);
  res[res < 0] = 0;
  return res;
}

///////////////////////////////////////////////////////////////////
/// \brief Conveyance calculation for doubles
/// \return conveyance
//
inline double ConvCalc(double n, double A, double Rh) {
  double res = (1. / n) * A * std::pow(Rh, 2. / 3.);
  res = res < 0 ? 0 : res;
  return res;
}

///////////////////////////////////////////////////////////////////
/// \brief Total energy calculation
/// \return conveyance
//
inline double energy_calc(double Z, double y, double v, double alpha, double g = GRAVITY) {
  return Z + y + alpha * v*v / 2. / g;
}

///////////////////////////////////////////////////////////////////
/// \brief Calculation of correction term on elevation change for post-processing elevation correction
/// \return 1                   if x is 50% or less (<= tt, default 0.5)
/// \return 0 < Ct < 1          if x < tt (default 0.5)
/// \return 0                   if x >= 100% (>= 1)
//
inline double CalcCt(double x, double tt) {
  return tt == 0  || tt == PLACEHOLDER ? 0 : (1 - std::min(std::max(x - tt, 0.)/tt, 1.));
}

///////////////////////////////////////////////////////////////////
/// \brief returns a vector of all values in the f column of a vector of hydraulic outputs.
/// Example call with std::vector<hydraulic_output *> v as the vector, and collecting column wsl:
/// res = hyd_out_collect(&hydraulic_output::wsl, v)
/// \return a vector of all values in the f column of a vector of hydraulic outputs
//
template<typename T>
inline std::vector<T> hyd_out_collect(T hydraulic_output::* f, std::vector<hydraulic_output *> const& v) {
  std::vector<T> output;
  for (auto const &elem : v) {
    output.push_back(elem->*f);
  }
  return output;
}

///////////////////////////////////////////////////////////////////
/// \brief returns extrapolated value for the f column of hydraulic_output based on the last 2 rows of depthdf and new wsl value
/// Uses relationship of K ~ depth^(5/3) for lower depths to approximate down to a depth of zero, avoiding negative values
/// \return extrapolated value for the f column of hydraulic_output based on the last 2 rows of depthdf and new wsl value
//
inline double extrapolate(double new_wsl, double hydraulic_output::* f, std::vector<hydraulic_output*> const& v) {
  ExitGracefullyIf(v.size() < 2,
                   "BlackbirdInclude.h: extrapolate: depthdf needs at least 2 rows",
                   exitcode::RUNTIME_ERR);

  // Columns that grow with flow depth. Everything else (alpha, Manning's n, effective length,
  // the alpha_* and nc_* columns) is a ratio or a weighting: hold it at the nearest row
  // instead of projecting it, so it cannot go negative or run away.
  const bool is_conveyance =
      f == &hydraulic_output::k_total || f == &hydraulic_output::k_total_areaconv ||
      f == &hydraulic_output::k_total_disconv || f == &hydraulic_output::k_total_roughconv;
  const bool grows_with_depth = is_conveyance ||
      f == &hydraulic_output::area || f == &hydraulic_output::hradius ||
      f == &hydraulic_output::wet_perimeter || f == &hydraulic_output::top_width ||
      f == &hydraulic_output::hyd_depth;

  // ---- Below the table: work from the FIRST row down to the bed (never project the top rows down)
  if (new_wsl < v.front()->wsl) {
    const double y1 = v.front()->*f;
    if (y1 == PLACEHOLDER) { return PLACEHOLDER; }
    if (!grows_with_depth) { return y1; }
    const double bed = v.front()->min_elev;
    const double d1  = v.front()->wsl - bed;
    if (d1 <= 0.0) { return y1; }
    const double r = std::max(new_wsl - bed, 0.0) / d1;  // 0 at the bed, 1 at the first row
    if (is_conveyance) { return y1 * std::pow(r, 5.0 / 3.0); }  // K ~ depth^(5/3) in a shallow, wide section
    if (f == &hydraulic_output::wet_perimeter || f == &hydraulic_output::top_width) { return y1; }  // ~ bed width
    return y1 * r;  // area, hradius and hydraulic depth go to zero at the bed
  }

  // ---- Above the table: project from the LAST two rows
  const hydraulic_output* r1 = v[v.size() - 2];
  const hydraulic_output* r2 = v[v.size() - 1];
  const double x1 = r1->wsl, x2 = r2->wsl;
  const double y1 = r1->*f, y2 = r2->*f;
  if (x2 == PLACEHOLDER || x1 == PLACEHOLDER || y2 == PLACEHOLDER || y1 == PLACEHOLDER) {
    return PLACEHOLDER;
  }
  if (!grows_with_depth) { return y2; }  // hold alpha, n and lengths at the last row

  auto project = [&](double hydraulic_output::* g) {
    return (r2->*g) + ((r2->*g) - (r1->*g)) / (x2 - x1) * (new_wsl - x2);
  };
  if (is_conveyance) {
    // Manning with n held: K = A R^(2/3) / n, so scale the last row's K by the projected A and R.
    // A straight line underestimates K, which grows roughly like depth^(5/3).
    const double A2 = r2->area, R2 = r2->hradius;
    const double A = project(&hydraulic_output::area), R = project(&hydraulic_output::hradius);
    if (A2 > 0.0 && R2 > 0.0 && A > 0.0 && R > 0.0) {
      return y2 * (A / A2) * std::pow(R / R2, 2.0 / 3.0);
    }
  }
  return std::max(project(f), 0.0);
}


// superseded version
///////////////////////////////////////////////////////////////////
/// \brief returns extrapolated value for the f column of hydraulic_output based on the last 2 rows of depthdf and new wsl value
/// \return extrapolated value for the f column of hydraulic_output based on the last 2 rows of depthdf and new wsl value
//
/*
inline double extrapolate(double new_wsl, double hydraulic_output::* f, std::vector<hydraulic_output*> const& v) {
  double x2 = v[v.size() - 1]->wsl;
  double x1 = v[v.size() - 2]->wsl;
  double y2 = v[v.size() - 1]->*f;
  double y1 = v[v.size() - 2]->*f;
  if (x2 == PLACEHOLDER || x1 == PLACEHOLDER || y2 == PLACEHOLDER || y1 == PLACEHOLDER) {
    return PLACEHOLDER;
  }
  double slope = (y2 - y1) / (x2 - x1);
  return y2 + slope * (new_wsl - x2);
}
*/

///////////////////////////////////////////////////////////////////
/// \brief returns interpolated value for the f column of hydraulic_output based on the closest 2 rows of depthdf and new wsl value
/// \return interpolated value for the f column of hydraulic_output based on the closest 2 rows of depthdf and new wsl value
//
inline double interpolate(double new_wsl, double hydraulic_output::* f, std::vector<hydraulic_output*> const& v) {
  ExitGracefullyIf(v.size() == 0,
                   "BlackbirdInclude.h: interpolate: provided v is of size 0",
                   exitcode::RUNTIME_ERR);
  int i = 0;
  // Loop through to find upper bound of wsl in depthdf
  while (i < v.size() && v[i]->wsl <= new_wsl) {
    // If wsl is equal, just return exact value of corresponding column
    if (v[i]->wsl == new_wsl) {
      return v[i]->*f;
    }
    i++;
  }
  if (i == v.size() || i == 0) {
    ExitGracefully("BlackbirdInclude.h: interpolate: new_wsl found to be "
                   "outside of depthdf bounds",
                   exitcode::RUNTIME_ERR);
  }
  double x2 = v[i]->wsl;
  double x1 = v[i - 1]->wsl;
  double y2 = v[i]->*f;
  double y1 = v[i - 1]->*f;
  if (x2 == PLACEHOLDER || x1 == PLACEHOLDER || y2 == PLACEHOLDER || y1 == PLACEHOLDER) {
    return PLACEHOLDER;
  }
  double slope = (y2 - y1) / (x2 - x1);
  return y2 + slope * (new_wsl - x2);
}

///////////////////////////////////////////////////////////////////
/// \brief returns data type in NetCDF form given GDAL form
/// \param gdal_type [in] data type in GDAL form
/// \return returns data type in NetCDF form
//
inline nc_type ConvertGDALTypeToNetCDF(GDALDataType gdal_type) {
  switch (gdal_type) {
  case GDT_Byte: return NC_BYTE;
  case GDT_UInt16: return NC_USHORT;
  case GDT_Int16: return NC_SHORT;
  case GDT_UInt32: return NC_UINT;
  case GDT_Int32: return NC_INT;
  case GDT_Float32: return NC_FLOAT;
  case GDT_Float64: return NC_DOUBLE;
  default: return NC_NAT;
  }
}

///////////////////////////////////////////////////////////////////
/// \brief returns data type in GDAL form given NetCDF form
/// \param netcdf_type [in] data type in NetCDF form
/// \return returns data type in GDAL form
//
inline GDALDataType ConvertNetCDFTypeToGDAL(nc_type netcdf_type) {
  switch (netcdf_type) {
  case NC_BYTE: return GDT_Byte;
  case NC_CHAR: return GDT_Byte;
  case NC_SHORT: return GDT_Int16;
  case NC_USHORT: return GDT_UInt16;
  case NC_INT: return GDT_Int32;
  case NC_UINT: return GDT_UInt32;
  case NC_FLOAT: return GDT_Float32;
  case NC_DOUBLE: return GDT_Float64;
  default: return GDT_Unknown;
  }
}

///////////////////////////////////////////////////////////////////
/// \brief helper functions for printing enumerables
/// \param type [in] instance of enumerable to convert to string
/// \return string corresponding to enumerable option
//
inline std::string toString(enum_nodetype type) {
  switch (type) {
  case REACH: return "REACH";
  case XSECTION: return "XSECTION";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_mt_method method) {
  switch (method) {
  case HAND_MANNING: return "HAND_MANNING";
  case STEADYFLOW: return "STEADYFLOW";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_rt_method method) {
  switch (method) {
  case SUBCRITICAL: return "SUBCRITICAL";
  case SUPERCRITICAL: return "SUPERCRITICAL";
  case MIXED: return "MIXED";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_sm_method method) {
  switch (method) {
  case BRENT: return "BRENT";
  case SECANT: return "SECANT";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_fs_method method) {
  switch (method) {
  case AVERAGE_CONVEYANCE: return "AVERAGE_CONVEYANCE";
  case AVERAGE_FRICTION: return "AVERAGE_FRICTION";
  case GEOMETRIC_FRICTION: return "GEOMETRIC_FRICTION";
  case HARMONIC_FRICTION: return "HARMONIC_FRICTION";
  case REACH_FRICTION: return "REACH_FRICTION";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_mc_method method) {
  switch (method) {
  case EQUAL_FORCE: return "EQUAL_FORCE";
  case WEIGHTED_AVERAGE_AREA: return "WEIGHTED_AVERAGE_AREA";
  case WEIGHTED_AVERAGE_WETPERIMETER: return "WEIGHTED_AVERAGE_WETPERIMETER";
  case WEIGHTED_AVERAGE_CONVEYANCE: return "WEIGHTED_AVERAGE_CONVEYANCE";
  case EQUAL_VELOCITY: return "EQUAL_VELOCITY";
  case BLENDED_NC: return "BLENDED_NC";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_xsc_method method) {
  switch (method) {
  case OVERBANK_CONVEYANCE: return "OVERBANK_CONVEYANCE";
  case DEFAULT_CONVEYANCE: return "DEFAULT_CONVEYANCE";
  case COORDINATE_CONVEYANCE: return "COORDINATE_CONVEYANCE";
  case DISCRETIZED_CONVEYANCE_XS: return "DISCRETIZED_CONVEYANCE_XS";
  case AREAWEIGHTED_CONVEYANCE_ONECALC_XS: return "AREAWEIGHTED_CONVEYANCE_ONECALC_XS";
  case AREAWEIGHTED_CONVEYANCE: return "AREAWEIGHTED_CONVEYANCE";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_ri_method method) {
  switch (method) {
  case EFFECTIVE_LENGTH: return "EFFECTIVE_LENGTH";
  case REACH_LENGTH: return "REACH_LENGTH";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_le_method method) {
  switch (method) {
  case AVERAGE: return "AVERAGE";
  case DOWNSTREAM: return "DOWNSTREAM";
  case UPSTREAM: return "UPSTREAM";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_ppi_method method) {
  switch (method) {
  case NONE: return "NONE";
  case CATCHMENT_HAND: return "CATCHMENT_HAND";
  case CATCHMENT_DHAND: return "CATCHMENT_DHAND";
  case INTERP_HAND: return "INTERP_HAND";
  case INTERP_DHAND: return "INTERP_DHAND";
  case INTERP_DHAND_WSLCORR: return "INTERP_DHAND_WSLCORR";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_bc_type type) {
  switch (type) {
  case NORMAL_DEPTH: return "NORMAL_DEPTH";
  case SET_WSL: return "SET_WSL";
  case SET_DEPTH: return "SET_DEPTH";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_dh_method method) {
  switch (method) {
  case INTERPOLATE: return "INTERPOLATE";
  case FLOOR: return "FLOOR";
  default: return "UNKNOWN";
  }
}

inline std::string toString(enum_gridded_format method) {
  switch (method) {
  case RASTER: return "RASTER";
  case NETCDF: return "NETCDF";
  case PNG: return "PNG";
  default: return "UNKNOWN";
  }
}

///////////////////////////////////////////////////////////////////
/// \brief converts any input to string
/// \param t [in] thing to be converted to a string
/// \return string equivalent of input t
//
template <class T> inline std::string to_string(const T &t) {
  std::stringstream ss;
  ss << t;
  return ss.str();
}

//Parsing Functions-------------------------------------------
//defined in CommonFunctions.cpp
std::string   StringToUppercase(const std::string& s);
bool          IsComment(const char* s, const int Len);
void          WriteWarning(const std::string warn, bool noisy);
void          WriteAdvisory(const std::string warn, bool noisy);
double        fast_s_to_d(const char* s);
void          SilentErrorHandler(CPLErr eErrClass, int err_no, const char *msg);

// I/O Functions-----------------------------------------------
// defined in StandardOutput.cpp
std::string GetDirectoryName(const std::string &fname);
std::string CorrectForRelativePath(const std::string filename, const std::string relfile);

//*****************************************************************
// Algorithms (inline)
//*****************************************************************
inline double brent_minimize(double ax, double bx, double mx, const std::function<double(double)> &f,
                      double tol = 1e-8, int max_iter = 1000) {
  const double CGOLD = 0.3819660; // 1 - (1 / golden ratio)
  const double ZEPS = std::numeric_limits<double>::epsilon() * 1e-3;

  double a = ax;                    // current lower bound of the search interval
  double b = bx;                    // current upper bound of the search interval
  double m = mx;                    // initial guess for the minimum (must be between ax and bx)
  double x = a + CGOLD * (b - a);   // current best point (lowest f value) (start with golden section)
  double w = x;                     // previous best points (used for parabolic fit)
  double v = x;                     // previous best points (used for parabolic fit)

  double fx = f(x);                 // function evaluated at x
  double fw = fx;                   // function evaluated at w
  double fv = fx;                   // function evaluated at v

  double d = 0.0;                   // step sizes from previous iterations
  double e = 0.0;                   // step sizes from previous iterations

  if (m < ax || m > bx) {
    ExitGracefully("Brent's method: m (initial value) must be between ax and bx", exitcode::RUNTIME_ERR);
  }

  for (int iter = 0; iter < max_iter; iter++) {
    if (iter > 0) {
      m = 0.5 * (a + b);
    }
    double tol1 = ZEPS * std::abs(x) + tol;
    double tol2 = 2.0 * tol1;

    // check for convergence
    if (std::abs(x - m) <= tol2 - 0.5 * (b - a)) {
      return x;
    }

    double p = 0.0, q = 0.0, r = 0.0;

    if (std::abs(e) > tol1) {
      // parabolic fit
      r = (x - w) * (fx - fv);
      q = (x - v) * (fx - fw);
      p = (x - v) * q - (x - w) * r;
      q = 2.0 * (q - r);
      if (q > 0.0) {
        p = -p;
      }
      q = std::abs(q);

      double etemp = e;
      e = d;

      // is parabolic step OK?
      if (std::abs(p) < std::abs(0.5 * q * etemp) && p > q * (a - x) &&
          p < q * (b - x)) {
        d = p / q;
      } else {
        // golden-section
        e = (x >= m) ? a - x : b - x;
        d = CGOLD * e;
      }
    } else {
      // golden-section
      e = (x >= m) ? a - x : b - x;
      d = CGOLD * e;
    }

    double u = x + ((std::abs(d) >= tol1) ? d : (d > 0 ? tol1 : -tol1));
    double fu = f(u);

    // Update points
    if (fu <= fx) {
      if (u >= x) {
        a = x;
      } else {
        b = x;
      }
      v = w;
      fv = fw;
      w = x;
      fw = fx;
      x = u;
      fx = fu;
    } else {
      if (u < x) {
        a = u;
      } else {
        b = u;
      }
      if (fu <= fw || w == x) {
        v = w;
        fv = fw;
        w = u;
        fw = fu;
      } else if (fu <= fv || v == x || v == w) {
        v = u;
        fv = fu;
      }
    }
  }

  return x; // best guess after max_iter iterations
}

inline double brent_root2(double a, double b, const std::function<double(double)> &f,
             double tolerance = 1e-8, int maxIter = 1000)
{
    double t = std::numeric_limits<double>::epsilon();

    double m = 0.0;
    double p = 0.0;
    double q = 0.0;
    double r = 0.0;
    double s = 0.0;
    
    double a1 = a;
    double b1 = b;
    double fa = f(a1);
    double fb = f(b1);
    if (fa == 0.0) { return a1; }
    if (fb == 0.0) { return b1; }
    if ((fa > 0.0) == (fb > 0.0)) { return std::numeric_limits<double>::quiet_NaN(); } // not bracketed
    const double xtol = tolerance;

    double c = a1;
    double fc = fa;
    double e = b1 - a1;
    double d = e;

    for (int iter = 0; iter < maxIter; ++iter)
    {
        if (fabs(fc) < fabs(fb))
        {
            a1 = b1;
            b1 = c;
            c = a1;
            fa = fb;
            fb = fc;
            fc = fa;
        }

        tolerance = 2.0 * t * fabs(b1) + 0.5 * xtol;
        m = 0.5 * (c - b1);

        if ((fabs(m) <= tolerance) || (fb == 0.0))
        {
            break;
        }

        if ((fabs(e) < tolerance) || (fabs(fa) <= fabs(fb)))
        {
            e = m;
            d = e;
        }
        else
        {
            s = fb / fa;

            if (a1 == c)
            {
                p = 2.0 * m * s;
                q = 1.0 - s;
            }
            else
            {
                q = fa / fc;
                r = fb / fc;
                p = s * (2.0 * m * q * (q - r) - (b1 - a1) * (r - 1.0));
                q = (q - 1.0) * (r - 1.0) * (s - 1.0);
            }

            if (p > 0.0)
            {
                q = -q;
            }
            else
            {
                p = -p;
            }

            s = e;
            e = d;

            if ((2.0 * p < 3.0 * m * q - fabs(tolerance * q)) && (p < fabs(0.5 * s * q)))
            {
                d = p / q;
            }
            else
            {
                e = m;
                d = e;
            }
        }

        a1 = b1;
        fa = fb;

        if (tolerance < fabs(d))
        {
            b1 += d;
        }
        else if (0.0 < m)
        {
            b1 += tolerance;
        }
        else
        {
            b1 = b1 - tolerance;
        }

        fb = f(b1);

        if ((0.0 < fb && 0.0 < fc) || (fb <= 0.0 && fc <= 0.0))
        {
            c = a1;
            fc = fa;
            e = b1 - a1;
            d = e;
        }
    }

    return b1;
}

// old version of the brent_root finding algorithm, kept for reference, but not
// used in the codebase anymore. Use brent_root2 instead.
/*
inline double brent_root(double a, double b,
                         const std::function<double(double)> &f,
                         double tol = 1e-8, int maxIter = 100)
{
    double fa = f(a);
    double fb = f(b);

    if (fa * fb >= 0.0)
        throw std::runtime_error("Root is not bracketed");

    double c = a, fc = fa;
    double d = b - a, e = d;

    for (int iter = 0; iter < maxIter; ++iter)
    {
        if (std::fabs(fc) < std::fabs(fb)) {
            std::swap(a, b); std::swap(b, c);
            std::swap(fa, fb); std::swap(fb, fc);
        }

        double tol1 = 2 * std::numeric_limits<double>::epsilon() * std::fabs(b) + 0.5 * tol;
        double m = 0.5 * (c - b);

        if (std::fabs(m) <= tol1 || fb == 0.0)
            return b;

        double p, q;
        if (std::fabs(e) < tol1 || std::fabs(fa) <= std::fabs(fb)) {
            d = e = m;
        } else {
            double s = fb / fa;
            if (a == c) {
                p = 2 * m * s;
                q = 1 - s;
            } else {
                double q1 = fa / fc;
                double r = fb / fc;
                p = s * (2 * m * q1 * (q1 - r) - (b - a) * (r - 1));
                q = (q1 - 1) * (r - 1) * (s - 1);
            }
            if (p > 0) q = -q; else p = -p;

            if (2 * p < 3 * m * q - std::fabs(tol1 * q) &&
                p < std::fabs(0.5 * e * q))
            {
                e = d;
                d = p / q;
            } else {
                d = e = m;
            }
        }

        a = b;
        fa = fb;
        b += (std::fabs(d) > tol1 ? d : (m > 0 ? tol1 : -tol1));
        fb = f(b);

        if ((fb > 0 && fc > 0) || (fb < 0 && fc < 0)) {
            c = a;
            fc = fa;
            d = e = b - a;
        }
    }

    throw std::runtime_error("Brent root finder: max iterations exceeded");
}
*/


#ifdef _WIN32
#include <direct.h>
#define GetCurrentDir _getcwd
#else
#include <unistd.h>
#define GetCurrentDir getcwd
#endif

#endif