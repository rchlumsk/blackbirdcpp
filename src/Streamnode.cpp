#include "BlackbirdInclude.h"
#include "Model.h"
#include "Streamnode.h"
#include<string>

// Default constructor
CStreamnode::CStreamnode()
  : nodeID(PLACEHOLDER),
  nodetype(enum_nodetype::REACH),
  downnodeID(PLACEHOLDER),
  upnodeID1(PLACEHOLDER),
  upnodeID2(PLACEHOLDER),
  stationname(PLACEHOLDER_STR),
  station(PLACEHOLDER),
  reachID(PLACEHOLDER),
  ds_reach_length(PLACEHOLDER),
  us_reach_length1(PLACEHOLDER),
  us_reach_length2(PLACEHOLDER),
  contraction_coeff(PLACEHOLDER),
  expansion_coeff(PLACEHOLDER),
  min_elev(PLACEHOLDER),
  bed_slope(PLACEHOLDER),
  sn_roughness_multiplier(1.),
  is_conditional(false),
  maps_to(PLACEHOLDER),
  is_structure(false),
  depthdf(new std::vector<hydraulic_output*>),
  upstream_flows(),
  flow_sources(),
  flow_sinks(),
  output_flows(),
  output_depths(),
  output_wsls(),
  mm(new hydraulic_output) {
}

// Copy constructor
CStreamnode::CStreamnode(const CStreamnode& other)
  : nodeID(other.nodeID),
  nodetype(other.nodetype),
  downnodeID(other.downnodeID),
  upnodeID1(other.upnodeID1),
  upnodeID2(other.upnodeID2),
  stationname(other.stationname),
  station(other.station),
  reachID(other.reachID),
  ds_reach_length(other.ds_reach_length),
  us_reach_length1(other.us_reach_length1),
  us_reach_length2(other.us_reach_length2),
  contraction_coeff(other.contraction_coeff),
  expansion_coeff(other.expansion_coeff),
  min_elev(other.min_elev),
  bed_slope(other.bed_slope),
  sn_roughness_multiplier(other.sn_roughness_multiplier),
  depthdf(new std::vector<hydraulic_output*>),
  upstream_flows(other.upstream_flows),
  flow_sources(other.flow_sources),
  flow_sinks(other.flow_sinks),
  output_flows(other.output_flows),
  output_depths(other.output_depths),
  output_wsls(other.output_wsls),
  mm(new hydraulic_output(*(other.mm))) {
  if (other.depthdf) {
    for (auto ptr : *other.depthdf) {
      depthdf->push_back(new hydraulic_output(*ptr));
    }
  }
}

// Copy assignment operator
CStreamnode &CStreamnode::operator=(const CStreamnode &other) {
  if (this == &other) {
    return *this; // Handle self-assignment
  }

  nodeID = other.nodeID;
  nodetype = other.nodetype;
  downnodeID = other.downnodeID;
  upnodeID1 = other.upnodeID1;
  upnodeID2 = other.upnodeID2;
  stationname = other.stationname;
  station = other.station;
  reachID = other.reachID;
  ds_reach_length = other.ds_reach_length;
  us_reach_length1 = other.us_reach_length1;
  us_reach_length2 = other.us_reach_length2;
  contraction_coeff = other.contraction_coeff;
  expansion_coeff = other.expansion_coeff;
  min_elev = other.min_elev;
  bed_slope = other.bed_slope;
  sn_roughness_multiplier = other.sn_roughness_multiplier;
  upstream_flows = other.upstream_flows;
  flow_sources = other.flow_sources;
  flow_sinks = other.flow_sinks;
  output_flows = other.output_flows;
  output_depths = other.output_depths;
  output_wsls = other.output_wsls;
  mm = other.mm;

  // Delete existing depthdf contents
  if (depthdf) {
    for (auto ptr : *depthdf) {
      delete ptr;
    }
    delete depthdf;
  }

  // Deep copy new depthdf contents
  if (other.depthdf) {
    depthdf = new std::vector<hydraulic_output *>();
    for (auto ptr : *other.depthdf) {
      depthdf->push_back(new hydraulic_output(*ptr));
    }
  } else {
    depthdf = nullptr;
  }

  return *this;
}

//////////////////////////////////////////////////////////////////
/// \brief Compute wsl based on parameters and streamnode member variables
///
/// \param flow [in] flow to be used in computations
/// \param slope [in] slope to be used in computations
/// \param init_wsl [in] initial water surface level to be used in computations
/// \param *&bbopt [in] Global model options information
/// \return wsl value computed
//
double CStreamnode::compute_normal_depth_old(double flow, double slope, double init_wsl, COptions *bbopt) {
  auto dupe_ptr = clone();
  CStreamnode& dupe = *dupe_ptr;
  if (init_wsl == -99) {
    init_wsl = dupe.mm->min_elev + 1;
  }

  static constexpr double FLOW_TOL = 1e-6; // xxx to do make global

  if (flow < FLOW_TOL || (bbopt->skip_headwater && mm->upnodeID1==-1 )) {
    // for zero flow, return the min elev
    return dupe.mm->min_elev;
  }
  
  dupe.compute_profile(flow, init_wsl, bbopt);
  dupe.mm->sf = slope;
  dupe.mm->sf_avg = slope;

  double err_lag1 = PLACEHOLDER,
         err_lag2 = PLACEHOLDER,
         prevWSL_lag1 = dupe.mm->wsl,
         prevWSL_lag2 = PLACEHOLDER;
  for (int i = 0; i < bbopt->iteration_limit_nd; i++) {
    if (!bbopt->silent_run && i % 10 == 0) {
      std::cout << "normal depth: iteration " << i + 1 << ": ----" << std::endl;
    }

    double max_depth_change;
    if (i == 0) {
      max_depth_change = 50;
    } else {
      prevWSL_lag2 = prevWSL_lag1;
      prevWSL_lag1 = dupe.mm->wsl;
      max_depth_change = 0.5 * (0.5 * (prevWSL_lag2 + prevWSL_lag1 - 2. * dupe.mm->min_elev));

      dupe.compute_profile(flow, dupe.mm->wsl, bbopt);
      dupe.mm->sf = slope;
      dupe.mm->sf_avg = slope;
    }

    double rhs = dupe.mm->k_total * std::sqrt(slope);
    double comp_wsl = dupe.mm->min_elev + ((dupe.mm->depth * flow) / rhs);

    if (comp_wsl <= dupe.mm->min_elev) {
      comp_wsl = dupe.mm->flow == 0
                    ? dupe.mm->min_elev
                    : std::max(dupe.mm->min_elev + 0.1, comp_wsl);
    }

    err_lag2 = err_lag1;
    err_lag1 = comp_wsl - prevWSL_lag1;
    double err_diff = err_lag2 == PLACEHOLDER ? PLACEHOLDER : err_lag2 - err_lag1;
    double assum_diff = prevWSL_lag2 == PLACEHOLDER ? PLACEHOLDER : prevWSL_lag2 - prevWSL_lag1;
    if (std::abs(err_lag1) > bbopt->tolerance_nd) {

      if (i + 1 == bbopt->iteration_limit_nd) {
        WriteWarning("Iteration limit on normal depth calculation exceeded, "
                     "terminating normal depth calculation.",
                     bbopt->noisy_run);
        break;
      }

      double proposed_wsl = PLACEHOLDER;
      if (i == 0) {
        proposed_wsl = dupe.mm->wsl + 0.7 * err_lag1;
        dupe.mm->wsl = std::abs(proposed_wsl - dupe.mm->wsl) > max_depth_change
                      ? dupe.mm->wsl + (proposed_wsl - dupe.mm->wsl) * (max_depth_change / std::abs(proposed_wsl - dupe.mm->wsl))
                      : proposed_wsl;
      } else {
        if (std::abs(err_diff) < 0.003 || i >= ((double)bbopt->iteration_limit_nd) / 2 || i >= 20) {
          proposed_wsl = std::abs(comp_wsl - prevWSL_lag1) > max_depth_change
                            ? prevWSL_lag1 + std::copysign(0.5 * max_depth_change, comp_wsl - prevWSL_lag1)
                            : (comp_wsl + prevWSL_lag1) / 2;
          dupe.mm->wsl = proposed_wsl;
        } else {
          proposed_wsl = prevWSL_lag2 - (err_lag2 * assum_diff) / err_diff;
          dupe.mm->wsl = std::abs(proposed_wsl - dupe.mm->wsl) > max_depth_change
                        ? dupe.mm->wsl + (proposed_wsl - dupe.mm->wsl) * (max_depth_change / std::abs(proposed_wsl - dupe.mm->wsl))
                        : proposed_wsl;
        }
      }
      dupe.mm->depth = dupe.mm->wsl - dupe.mm->min_elev;
    } else {
      if (!bbopt->silent_run) {
        std::cout << "Normal depth estimated successfully." << std::endl;
      }
      return dupe.mm->wsl;
    }
  }
  return dupe.mm->wsl;
}

//////////////////////////////////////////////////////////////////
/// \brief Compute wsl based on parameters and streamnode member variables using Brent algorithm
///
/// \param flow [in] flow to be used in computations
/// \param slope [in] slope to be used in computations
/// \param init_wsl [in] initial water surface level to be used in computations
/// \param *&bbopt [in] Global model options information
/// \return wsl value computed
//
double CStreamnode::compute_normal_depth(double flow, double slope, double init_wsl, COptions *bbopt) {
  // init_wsl is no longer needed (the bracket comes from the depth table); kept so callers don't change
  (void)init_wsl;

  static constexpr double FLOW_TOL  = 1e-6;  // xxx to do make global
  static constexpr double MIN_SLOPE = 1e-5;  // floor for flat or adverse slopes, where Manning has no solution

  const double bed = mm->min_elev;

  if (flow < FLOW_TOL || (bbopt->skip_headwater && mm->upnodeID1 == -1)) {
    return bed;  // for zero flow, return the min elev
  }

  if (!(slope >= MIN_SLOPE)) {  // also catches NaN
    WriteWarning("Streamnode.cpp: compute_normal_depth: slope " + std::to_string(slope) +
                 " at streamnode " + std::to_string(nodeID) + " is not positive; using " +
                 std::to_string(MIN_SLOPE) + " for the normal depth calculation.",
                 bbopt->noisy_run);
    slope = MIN_SLOPE;
  }
  const double sqrtS = std::sqrt(slope);

  // Options fall back to sensible values if they were not set in the input file
  const double tol   = (bbopt->tolerance_nd > 0) ? bbopt->tolerance_nd : 1e-4;               // metres
  const int    maxit = (bbopt->iteration_limit_nd > 0) ? (int)bbopt->iteration_limit_nd + 1 : 100;

  // Residual: Manning capacity minus target flow. K(H) rises with depth, so R(H) goes from
  // about -Q at the bed to positive above normal depth: one sign change, ideal for Brent.
  auto dupe_ptr = clone();
  CStreamnode& dupe = *dupe_ptr;
  auto residual = [&](double H) {
    dupe.compute_profile(flow, H, bbopt);
    return dupe.mm->k_total * sqrtS - flow;
  };

  const auto&  df   = *depthdf;
  const double Hlo  = bed + std::max(df.front()->depth, 1e-4);
  const double Htop = bed + df.back()->depth;

  // Walk up the table rows to the first sign change. This gives a tight bracket and, if
  // conveyance dips where the overbanks first wet, picks the lowest normal depth.
  double a = Hlo, fa = residual(a);
  if (fa >= 0.0) { return a; }  // capacity already exceeds Q at the shallowest table depth
  bool bracketed = false;
  double b = Htop;
  for (const auto* row : df) {
    const double h = bed + row->depth;
    if (h <= a) { continue; }
    const double fh = residual(h);
    if (fh > 0.0) { b = h; bracketed = true; break; }
    a = h; fa = fh;
  }

  // Normal depth is above the table: extend upward if allowed, otherwise say so
  if (!bracketed) {
    if (bbopt->extrapolate_depth_table) {
      const double step = df.back()->depth;
      for (int i = 1; i <= 4 && !bracketed; ++i) {
        const double hi = Htop + i * step;
        if (residual(hi) > 0.0) { b = hi; bracketed = true; }
        else                    { a = hi; }
      }
    }
    if (bracketed) {
      WriteWarning("Streamnode.cpp: compute_normal_depth: normal depth at streamnode " +
                   std::to_string(nodeID) + " is above the preprocessed table and was extrapolated; "
                   "consider extending the table.", bbopt->noisy_run);
    } else {
      WriteWarning("Streamnode.cpp: compute_normal_depth: normal depth at streamnode " +
                   std::to_string(nodeID) + " is above the preprocessed table; returning the "
                   "table maximum. Extend the table.", bbopt->noisy_run);
      return Htop;
    }
  }

  const double H = brent_root2(a, b, residual, tol, maxit);
  if (std::isnan(H)) {  // cannot happen with a valid bracket, but never return NaN
    WriteWarning("Streamnode.cpp: compute_normal_depth: Brent solve failed at streamnode " +
                 std::to_string(nodeID) + "; returning bracket midpoint.", bbopt->noisy_run);
    return 0.5 * (a + b);
  }
  if (!bbopt->silent_run) {
    std::cout << "Normal depth estimated successfully." << std::endl;
  }
  return H;
}


//////////////////////////////////////////////////////////////////
/// \brief Zeros out values in the hydraulic output structure
/// used when a near-zero depth or flow is encountered
///
/// \param mm [in] hydraulic output table to zero
//
void zero_hydraulic_output(hydraulic_output *mm)
{
    if (mm == NULL)
        return;

    mm->depth = 0.0;
    mm->k_total = 0.0;
    mm->alpha = 0.0;
    mm->area = 0.0;
    mm->hradius = 0.0;
    mm->wet_perimeter = 0.0;
    mm->manning_composite = 0.0;
    mm->length_effective = 0.0;
    mm->hyd_depth = 0.0;
    mm->top_width = 0.0;
    mm->k_total_areaconv = 0.0;
    mm->k_total_disconv = 0.0;
    mm->k_total_roughconv = 0.0;
    mm->alpha_areaconv = 0.0;
    mm->alpha_disconv = 0.0;
    mm->alpha_roughconv = 0.0;
    mm->nc_equalforce = 0.0;
    mm->nc_equalvelocity = 0.0;
    mm->nc_wavgwp = 0.0;
    mm->nc_wavgarea = 0.0;
    mm->nc_wavgconv = 0.0;
    mm->nc_invmanning = 0.0;
    mm->length_effectiveadjusted = 0.0;
}

//////////////////////////////////////////////////////////////////
/// \brief Compute basic depth properties with interpolation
///
/// \param wsl [in] wsl to be used in computations
/// \param *&bbopt [in] Global model options information
//
void CStreamnode::compute_basic_depth_properties_interpolation(double wsl, COptions*& bbopt) {
  ExitGracefullyIf(
      depthdf->size() == 0,
      "Streamnode.cpp: compute_basic_depth_properties_interpolation: depthdf "
      "has not been computed, please include it in a bbg file.",
      exitcode::BAD_DATA);
  ExitGracefullyIf(
      mm->nodeID != (*depthdf)[0]->nodeID ||
          mm->min_elev != (*depthdf)[0]->min_elev ||
          mm->reach_length_US1 != (*depthdf)[0]->reach_length_US1,
      "Streamnode.cpp: compute_basic_depth_properties_interpolation: check "
      "properties in :PreprocHydTable do not match those in :Streamnodes table",
      exitcode::BAD_DATA);
  static constexpr double DEPTH_TOL = 1e-6; // xxx to do make global
  std::vector<double> vec_depthdf_wsl = hyd_out_collect(&hydraulic_output::wsl, *depthdf);
  std::valarray<double> val_depthdf_wsl(vec_depthdf_wsl.data(), vec_depthdf_wsl.size());
  //std::cout << wsl << " | " << val_depthdf_wsl.min() << " | "
  //          << val_depthdf_wsl.max() << std::endl;

  // skip computation if headwater and skipping headwater enabled
  if (bbopt->skip_headwater && mm->upnodeID1 == -1) {
    mm->zero_hydraulic_output();
    return;
  }

  if (wsl < val_depthdf_wsl.min() || wsl > val_depthdf_wsl.max()) {
    ExitGracefullyIf(
        !bbopt->extrapolate_depth_table,
        "Streamnode.cpp: compute_basic_depth_properties_interpolation: wsl "
        "provided is outside of the range in depthdf",
        exitcode::RUNTIME_ERR);
    /* WriteWarning(
        "Streamnode.cpp: compute_basic_depth_properties_interpolation: wsl "
        "provided (" +
            std::to_string(wsl) + ") is outside of the range in depthdf [" +
            std::to_string(val_depthdf_wsl.min()) + ", " +
            std::to_string(val_depthdf_wsl.max()) + "] in calculating flow " +
            std::to_string(mm->flow) +
            ",\nExtrapolating to continue computation.",
        bbopt->noisy_run);*/
    mm->depth = wsl - mm->min_elev;
    if (mm->depth <= DEPTH_TOL) {
        mm->zero_hydraulic_output();
        return;
    }
    mm->k_total = extrapolate(wsl, &hydraulic_output::k_total, *depthdf);
    mm->alpha = extrapolate(wsl, &hydraulic_output::alpha, *depthdf);
    mm->area = extrapolate(wsl, &hydraulic_output::area, *depthdf);
    mm->hradius = extrapolate(wsl, &hydraulic_output::hradius, *depthdf);
    mm->wet_perimeter = extrapolate(wsl, &hydraulic_output::wet_perimeter, *depthdf);
    mm->manning_composite = extrapolate(wsl, &hydraulic_output::manning_composite, *depthdf);
    mm->length_effective = extrapolate(wsl, &hydraulic_output::length_effective, *depthdf);
    mm->hyd_depth = extrapolate(wsl, &hydraulic_output::hyd_depth, *depthdf);
    mm->top_width = extrapolate(wsl, &hydraulic_output::top_width, *depthdf);
    mm->k_total_areaconv = extrapolate(wsl, &hydraulic_output::k_total_areaconv, *depthdf);
    mm->k_total_disconv = extrapolate(wsl, &hydraulic_output::k_total_disconv, *depthdf);
    mm->k_total_roughconv = extrapolate(wsl, &hydraulic_output::k_total_roughconv, *depthdf);
    mm->alpha_areaconv = extrapolate(wsl, &hydraulic_output::alpha_areaconv, *depthdf);
    mm->alpha_disconv = extrapolate(wsl, &hydraulic_output::alpha_disconv, *depthdf);
    mm->alpha_roughconv = extrapolate(wsl, &hydraulic_output::alpha_roughconv, *depthdf);
    mm->nc_equalforce = extrapolate(wsl, &hydraulic_output::nc_equalforce, *depthdf);
    mm->nc_equalvelocity = extrapolate(wsl, &hydraulic_output::nc_equalvelocity, *depthdf);
    mm->nc_wavgwp = extrapolate(wsl, &hydraulic_output::nc_wavgwp, *depthdf);
    mm->nc_wavgarea = extrapolate(wsl, &hydraulic_output::nc_wavgarea, *depthdf);
    mm->nc_wavgconv = extrapolate(wsl, &hydraulic_output::nc_wavgconv, *depthdf);
    mm->nc_invmanning = extrapolate(wsl, &hydraulic_output::nc_invmanning, *depthdf);

  } else {
    mm->depth = wsl - mm->min_elev;
    // --- Zero‑depth tolerance rule ---
    if (mm->depth <= DEPTH_TOL) {
        mm->zero_hydraulic_output();
        return;
    }
    mm->k_total = interpolate(wsl, &hydraulic_output::k_total, *depthdf);
    mm->alpha = interpolate(wsl, &hydraulic_output::alpha, *depthdf);
    mm->area = interpolate(wsl, &hydraulic_output::area, *depthdf);
    mm->hradius = interpolate(wsl, &hydraulic_output::hradius, *depthdf);
    mm->wet_perimeter = interpolate(wsl, &hydraulic_output::wet_perimeter, *depthdf);
    mm->manning_composite = interpolate(wsl, &hydraulic_output::manning_composite, *depthdf);
    mm->length_effective = interpolate(wsl, &hydraulic_output::length_effective, *depthdf);
    mm->hyd_depth = interpolate(wsl, &hydraulic_output::hyd_depth, *depthdf);
    mm->top_width = interpolate(wsl, &hydraulic_output::top_width, *depthdf);
    mm->k_total_areaconv = interpolate(wsl, &hydraulic_output::k_total_areaconv, *depthdf);
    mm->k_total_disconv = interpolate(wsl, &hydraulic_output::k_total_disconv, *depthdf);
    mm->k_total_roughconv = interpolate(wsl, &hydraulic_output::k_total_roughconv, *depthdf);
    mm->alpha_areaconv = interpolate(wsl, &hydraulic_output::alpha_areaconv, *depthdf);
    mm->alpha_disconv = interpolate(wsl, &hydraulic_output::alpha_disconv, *depthdf);
    mm->alpha_roughconv = interpolate(wsl, &hydraulic_output::alpha_roughconv, *depthdf);
    mm->nc_equalforce = interpolate(wsl, &hydraulic_output::nc_equalforce, *depthdf);
    mm->nc_equalvelocity = interpolate(wsl, &hydraulic_output::nc_equalvelocity, *depthdf);
    mm->nc_wavgwp = interpolate(wsl, &hydraulic_output::nc_wavgwp, *depthdf);
    mm->nc_wavgarea = interpolate(wsl, &hydraulic_output::nc_wavgarea, *depthdf);
    mm->nc_wavgconv = interpolate(wsl, &hydraulic_output::nc_wavgconv, *depthdf);
    mm->nc_invmanning = interpolate(wsl, &hydraulic_output::nc_invmanning, *depthdf);
  }

  // check for placeholder values and exit to avoids unstable results
  // interpolate()/extrapolate() return PLACEHOLDER (-222222) if a table cell is missing;
  // without this check that value is used as a real conveyance or area
  ExitGracefullyIf(mm->k_total == PLACEHOLDER || mm->area == PLACEHOLDER ||
                   mm->alpha == PLACEHOLDER || mm->hradius == PLACEHOLDER ||
                   mm->length_effective == PLACEHOLDER,
                   ("Streamnode.cpp: compute_basic_depth_properties_interpolation: missing values "
                    "(placeholders) in :PreprocHydTable for streamnode " + std::to_string(nodeID) +
                    " near wsl " + std::to_string(wsl) + ". Check the preprocessed table.").c_str(),
                   exitcode::BAD_DATA);

  if (mm->length_effective == 0) {
    ExitGracefully(
        ("Streamnode.cpp: compute_basic_depth_properties_interpolation: "
         "length_effective for " + std::to_string(nodeID) +
         " was computed to be zero. Check :PreprocHydTable to ensure Length_Effective is >0.")
            .c_str(),
        exitcode::BAD_DATA);
  }
  if (mm->length_effective < 0) {
    ExitGracefully(
        ("Streamnode.cpp: compute_basic_depth_properties_interpolation: "
         "length_effective for " + std::to_string(nodeID) +
         " was computed to be non-positive. This is indicative of instability in the model results, possibly due to poor inputs in the pre-processed depth tables.")
            .c_str(),
        exitcode::BAD_DATA);
  }

  mm->length_effectiveadjusted = mm->length_effective;

  if (bbopt->roughness_multiplier != 1) {
    if (bbopt->roughness_multiplier == PLACEHOLDER ||
        bbopt->roughness_multiplier <= 0) {
      ExitGracefully("Streamnode.cpp: compute_basic_depth_properties_interpolation: "
                     "bbopt->roughness_multiplier must be a positive value.",
                     BAD_DATA);
    }
    mm->k_total /= bbopt->roughness_multiplier;
    mm->manning_composite *= bbopt->roughness_multiplier;
  }
  
  if (sn_roughness_multiplier != 1) {
    if (sn_roughness_multiplier == PLACEHOLDER ||
        sn_roughness_multiplier <= 0) {
      ExitGracefully("Streamnode.cpp: compute_basic_depth_properties_interpolation: "
                     "sn_roughness_multiplier must be a positive value.",
                     BAD_DATA);
    }
    mm->k_total /= sn_roughness_multiplier;
    mm->manning_composite *= sn_roughness_multiplier;
  }

  double reach_length = PLACEHOLDER;
  if (mm->reach_length_US2 != -99) {
    reach_length = mm->reach_length_US2;
  } else {
    reach_length = mm->reach_length_US1;
  }

  if (reach_length <= 0) {
    ExitGracefully(
        ("Streamnode.cpp: compute_basic_depth_properties_interpolation: "
         "reach_length for streamnode with nodeID " +
         std::to_string(nodeID) +
         " is a non-positive value. Cannot obtain depth properties")
            .c_str(),
        exitcode::BAD_DATA);
  }

  if (bbopt->enforce_delta_Leff) {
    if (mm->length_effective < reach_length * (1 - bbopt->delta_reachlength)) {
      std::cout << "Enforcing Leff on node with nodeID " + std::to_string(nodeID) << std::endl;
      mm->length_effectiveadjusted = reach_length * (1 - bbopt->delta_reachlength);
      double leff_ratio = mm->length_effectiveadjusted / mm->length_effective;

      if (bbopt->reach_integration_method == enum_ri_method::EFFECTIVE_LENGTH) {
        mm->area *= leff_ratio;
        mm->wet_perimeter *= leff_ratio;
        mm->k_total *= leff_ratio;
        mm->top_width *= leff_ratio;
        mm->hyd_depth *= leff_ratio;
      }
    } else if (mm->length_effective > reach_length * (1 + bbopt->delta_reachlength)) {
      std::cout << "Enforcing Leff on node with nodeID " + std::to_string(nodeID) << std::endl;
      mm->length_effectiveadjusted = reach_length * (1 + bbopt->delta_reachlength);
      double leff_ratio = mm->length_effectiveadjusted / mm->length_effective;

      if (bbopt->reach_integration_method == enum_ri_method::EFFECTIVE_LENGTH) {
        mm->area *= leff_ratio;
        mm->wet_perimeter *= leff_ratio;
        mm->k_total *= leff_ratio;
        mm->top_width *= leff_ratio;
        mm->hyd_depth *= leff_ratio;
      }
    }
  }

  if (bbopt->reach_integration_method == enum_ri_method::EFFECTIVE_LENGTH) {
    mm->area *= mm->length_effective / reach_length;
    mm->wet_perimeter *= mm->length_effective / reach_length;
    mm->k_total *= mm->length_effective / reach_length;
    mm->top_width *= mm->length_effective / reach_length;
    mm->hyd_depth *= mm->length_effective / reach_length;
  }

  return;
}

//////////////////////////////////////////////////////////////////
/// \brief Compute profile for streamnode
///
/// \param flow [in] flow to be used in computations
/// \param wsl [in] wsl to be used in computations
/// \param *&bbopt [in] Global model options information
//
void CStreamnode::compute_profile(double flow, double wsl, COptions *bbopt) {
  mm->flow = flow;
  mm->wsl = wsl;

  if (bbopt->tolerance_nd == PLACEHOLDER || bbopt->tolerance_nd <= 0) {
    WriteWarning("Streamnode.cpp: compute_profile: bbopt->tolerance_nd must be a positive value. Setting to default 1e-4.",
                   bbopt->noisy_run);
    bbopt->tolerance_nd = 1e-4;
  }
  
  if (mm->flow <= bbopt->tolerance_nd) {
    WriteWarning("In computing hydraulic profile, flow is found to be zero or "
                 "within tolerance of zero. Setting depth estimate to zero.",
                 bbopt->noisy_run);
    mm->wsl = mm->min_elev;
  }

  if (mm->wsl < mm->min_elev) {
    mm->wsl = mm->min_elev;
  }

  mm->depth = mm->wsl - mm->min_elev;

  compute_basic_depth_properties_interpolation(mm->wsl, bbopt);
  compute_basic_flow_properties(mm->flow, bbopt);
}

//////////////////////////////////////////////////////////////////
/// \brief Compute profile for next streamnode
/// 
/// note: compute_profile_next includes all the calculations that need two
/// nodes, including friction slope averaging and energy loss calculations. It
/// is used in the WSL calculation for a streamnode.
/// 
/// properties that can be computed for individual nodes should be in the compute_prifle function,
/// which calls the CReach::compute_basic_flow_properties function.
/// 
/// Structure-related properties are calculated in both functions depending on the variable.
///
/// \param flow [in] flow to be used in computations
/// \param wsl [in] wsl to be used in computations
/// \param down_mm [in] mm of downstream node
/// \param *&bbopt [in] Global model options information
//
void CStreamnode::compute_profile_next(double flow, double wsl, hydraulic_output *down_mm, COptions *bbopt) {
  compute_profile(flow, wsl, bbopt);

  if (bbopt->reach_integration_method == enum_ri_method::EFFECTIVE_LENGTH) { // consider removing this to reduce confusion? xxx
    double reach_length = 0;
    if (mm->reach_length_US2 != -99) {
      reach_length = mm->reach_length_US2;
    } else {
      reach_length = mm->reach_length_US1;
    }
    mm->sf *= std::pow(mm->length_effective / reach_length, 2.0); // xxx review connection to lengtheff_adjusted
  }

  // At a junction the downstream node carries the combined flow of both branches. Friction
  // slope scales with Q^2, so rescale the downstream node's values to this branch's flow;
  // otherwise the other branch's flow inflates this branch's friction loss.
  double sf_dn = down_mm->sf;
  double q_dn  = down_mm->flow;
  if (down_mm->upnodeID2 != -1 && mm->flow != PLACEHOLDER && down_mm->flow != PLACEHOLDER &&
      down_mm->flow > 0.0) {
    const double ratio = mm->flow / down_mm->flow;
    sf_dn *= ratio * ratio;
    q_dn   = mm->flow;
  }

  if (bbopt->friction_slope_method == enum_fs_method::AVERAGE_CONVEYANCE) {
    if (mm->flow == PLACEHOLDER || down_mm->flow == PLACEHOLDER ||
        mm->k_total == PLACEHOLDER || down_mm->k_total == PLACEHOLDER) {
      mm->sf_avg = (mm->sf + sf_dn) / 2.;
    } else {
      mm->sf_avg = std::pow((mm->flow + q_dn) / (mm->k_total + down_mm->k_total), 2.0);
    }
  } else if (bbopt->friction_slope_method == enum_fs_method::AVERAGE_FRICTION) {
    mm->sf_avg = (mm->sf + sf_dn) / 2.;
  } else if (bbopt->friction_slope_method == enum_fs_method::GEOMETRIC_FRICTION) {
    mm->sf_avg = std::sqrt(mm->sf * sf_dn);
  } else if (bbopt->friction_slope_method == enum_fs_method::HARMONIC_FRICTION) {
    mm->sf_avg = (mm->sf + sf_dn) > 0. ? 2. * mm->sf * sf_dn / (mm->sf + sf_dn) : 0.;  // avoid 0/0
  } else if (bbopt->friction_slope_method == enum_fs_method::REACH_FRICTION) {
    if (bbopt->regimetype == enum_rt_method::SUBCRITICAL) {
      mm->sf_avg = sf_dn;
    } else {
      mm->sf_avg = mm->sf;
    }
  }

  double loss_coeff = 0;
  if (down_mm->velocity_head > mm->velocity_head) {
    loss_coeff = contraction_coeff;
  } else {
    loss_coeff = expansion_coeff;
  }

  if (bbopt->leff_method == enum_le_method::AVERAGE) {
    mm->length_energyloss = (mm->length_effectiveadjusted + down_mm->length_effectiveadjusted) / 2.;
  } else if (bbopt->leff_method == enum_le_method::DOWNSTREAM) {
    mm->length_energyloss = down_mm->length_effectiveadjusted;
  } else if (bbopt->leff_method == enum_le_method::UPSTREAM) {
    mm->length_energyloss = mm->length_effectiveadjusted;
  } else {
    ExitGracefully("Streamnode.cpp: compute_profile_next: unrecognized leff_method", exitcode::BAD_DATA);
  }


  // structure related losses
  double enterexitloss = 0.0;
  double pierloss = 0.0;
  double pressureflowloss = 0.0;
  
  // structure-related losses calculated, otherwise left as zero
  if (is_structure) {
    enterexitloss =
        mm->velocity * mm->velocity / 2.0 / GRAVITY * hydstructure.ee_coeff;

    double pressure_head = hydstructure.calc_pressure_head(mm->depth) / PSI;
    pressureflowloss = pressure_head * hydstructure.press_coeff;

    
    // need to compute the pressure loss based on full or partial submergence

    
    
    // calculate the relative pressure and weir flows if regime is combined



    // pier losses
    // xxx to do

    // pressure flow losses
    /* if (hydstructure.type ==
        enum_struc_type::BRIDGE) { // check structure type nad enum them
      // build out logic for checking if the water depth exceeds the top, then
      // calc the pressure flow loss term
      if (mm->depth > hydstructure.height + hydstructure.deck_thickness) {
        pressureflowloss = mm->velocity * mm->velocity / 2.0 / GRAVITY *
                           hydstructure.press_coeff; // xxx to revise
      }
    } else if (hydstructure.type == enum_struc_type::CULVERT_CIRCULAR) {
      if (mm->depth > hydstructure.bottom_height + hydstructure.diameter +
                          hydstructure.deck_thickness) {
        pressureflowloss = mm->velocity * mm->velocity / 2.0 / GRAVITY *
                           hydstructure.press_coeff; // xxx to revise
      }
    } */
  } 

  // calculate total head loss
  mm->head_loss =
      enterexitloss + 
      pierloss + 
      pressureflowloss + // added structure related losses, zero for non-structure nodes
      mm->length_energyloss * mm->sf_avg +
      loss_coeff *
          std::abs(((mm->alpha * mm->velocity*mm->velocity / 2.) / GRAVITY) -
                   ((down_mm->alpha * down_mm->velocity*down_mm->velocity / 2.) / GRAVITY));
}

//////////////////////////////////////////////////////////////////
/// \brief Compute total peak hours required
/// 
/// Computes the hours required at peak flow (steady state) to generate the volume of water in the streamnode
/// Provides an indication of the validity of the steady state assumption
///
/// \return the peak hours required for the streamnode
//
void CStreamnode::compute_peak_hours()
{
    ExitGracefullyIf(
        mm == nullptr,
        "CStreamnode::compute_peak_hours(): mm is NULL",
        RUNTIME_ERR);

    if (mm->flow <= 0.0) {
        mm->peak_hrs_required = 0.0;
      return;
    }

    mm->peak_hrs_required =
        (mm->area * mm->length_effectiveadjusted / mm->flow) / 3600.0;
}

//////////////////////////////////////////////////////////////////
/// \brief Compute total energy for streamnode at junction
///
/// \param H [in] wsl value
/// \param *down_mm [in] mm of downstream node
/// \param *&bbopt [in] Global model options information
/// \return total energy of streamnode
//
double CStreamnode::get_total_energy(double H, hydraulic_output *down_mm, COptions *&bbopt) {
  compute_profile_next(mm->flow, H, down_mm, bbopt);
  return energy_calc(mm->min_elev, mm->depth, mm->velocity, mm->alpha, GRAVITY);
}

//////////////////////////////////////////////////////////////////
/// \brief Compute absolute difference in estimated WSL at streamnode
///
/// \param H [in] wsl value
/// \param *down_mm [in] mm of downstream node
/// \param *&bbopt [in] Global model options information
/// \return absolute difference in provided and computed WSL at streamnode (>=0)
//
double CStreamnode::get_wsl_error(double H, hydraulic_output *down_mm, COptions *&bbopt) {
  compute_profile_next(mm->flow, H, down_mm, bbopt);
  return std::abs(H - (down_mm->wsl + down_mm->velocity_head + mm->head_loss -
              mm->velocity_head));
}

//////////////////////////////////////////////////////////////////
/// \brief Compute residual in the WSL calculation with Brent root finding method
/// 
/// note: unused in current configuration, may be removed in future versions
///
/// \param H [in] wsl value
/// \param *down_mm [in] mm of downstream node
/// \param *&bbopt [in] Global model options information
/// \return difference in provided and computed WSL at streamnode (>=0)
//
double CStreamnode::get_wsl_residual(double H, hydraulic_output *down_mm, COptions *&bbopt){
    // Update hydraulic state at this node for water surface level H
    compute_profile_next(mm->flow, H, down_mm, bbopt);
    // Compute the target WSL based on downstream hydraulics
    double H_target = down_mm->wsl
                    + down_mm->velocity_head
                    + mm->head_loss
                    - mm->velocity_head;
    // SIGNED residual (not absolute value)
    return H - H_target;
}


//////////////////////////////////////////////////////////////////
/// \brief Add row to depthdf
///
/// \param row [in] row to be added
//
void CStreamnode::add_depthdf_row(hydraulic_output*& row) {
  depthdf->push_back(row);
  depthdf_map[row->depth] = depthdf->size() - 1;
}

//////////////////////////////////////////////////////////////////
/// \brief Returns row of depthdf with depth 'depth'
///
/// \param depth [in] depth of desired row
/// \return row of depthdf with depth 'depth'
//
hydraulic_output* CStreamnode::get_depthdf_row_from_depth(double depth) {
  return depthdf_map.find(depth) != depthdf_map.end() ? depthdf->at(depthdf_map[depth]) : NULL;
}

//////////////////////////////////////////////////////////////////
/// \brief Add steady flow to CStreamnode
///
/// \param flow [in] flow associated with flowprofile
//
void CStreamnode::add_steadyflow(double flow) {
  allocate_flowprofiles(output_flows.size() + 1);
  output_flows.back() = flow;
  upstream_flows.back() = HEADWATER;
}

//////////////////////////////////////////////////////////////////
/// \brief Adds source and sink at index
///
/// \param index [in] index at which to add source and sink
/// \param source [in] value of flow at source
/// \param sink [in] value of flow at sink
//
void CStreamnode::add_sourcesink(int index, double source, double sink) {
  allocate_flowprofiles(index + 1);
  flow_sources[index] = source;
  flow_sinks[index] = sink;
}

//////////////////////////////////////////////////////////////////
/// \brief Calculates the output flows of the node based on upstream flows, sources, and sinks
///
/// \param upflows [in] flow value contributed by upstream nodes
//
void CStreamnode::calc_output_flows(std::vector<double> upflows) {
  allocate_flowprofiles(upflows.size());
  for (int k = 0; k < upflows.size(); k++) {
    upstream_flows[k] = upflows[k];
    output_flows[k] = upflows[k] + flow_sources[k] - flow_sinks[k];
    if (output_flows[k] < 0) {
      // WriteWarning("Setting flows to zero, possible flow conservation issues in model.\nIf running spill flows, consider reducing value of :SpillFlowCoefficient and/or adjusting other parameters.",true);
        output_flows[k] = 0.0;
    }
  }
}

//////////////////////////////////////////////////////////////////
/// \brief Calculates the output flows of headwater node with sources and sinks included
///
/// \param upflows [in] flow value contributed by upstream nodes
//
void CStreamnode::calc_output_flows_headwaternode(COptions *&bbopt) {
  allocate_flowprofiles(output_flows.size());
  /* if (bbopt->skip_headwater) {
    for (int k = 0; k < output_flows.size(); k++) {
      output_flows[k] = 0.0;
    }
  } else {
    for (int k = 0; k < output_flows.size(); k++) {
      output_flows[k] = output_flows[k] + flow_sources[k] - flow_sinks[k];
      if (output_flows[k] <= 0) {
        WriteWarning(
            "Setting flows to zero, possible flow conservation issues in model",
            true);
        output_flows[k] = 0.0;
      }
    }
  }*/
    for (int k = 0; k < output_flows.size(); k++) {
    output_flows[k] = output_flows[k] + flow_sources[k] - flow_sinks[k];
    if (output_flows[k] <= 0) {
    WriteWarning(
        "Setting flows to zero, possible flow conservation issues in model",
        true);
    output_flows[k] = 0.0;
    }
    }
}

//////////////////////////////////////////////////////////////////
/// \brief If necessary, allocates enough space in corresponding variables for num_fp flow profiles
///
/// \param num_fp [in] number of flow profiles needed
//
void CStreamnode::allocate_flowprofiles(int num_fp) {
  ExitGracefullyIf(num_fp == PLACEHOLDER, "Streamnode.cpp: ERROR num_fp was not assigned or is PLACEHOLDER", RUNTIME_ERR);
  while (upstream_flows.size() < num_fp) {
    upstream_flows.push_back(PLACEHOLDER);
  }
  while (flow_sources.size() < num_fp) {
    flow_sources.push_back(0);
  }
  while (flow_sinks.size() < num_fp) {
    flow_sinks.push_back(0);
  }
  while (output_flows.size() < num_fp) {
    output_flows.push_back(PLACEHOLDER);
  }
  while (output_depths.size() < num_fp) {
    output_depths.push_back(PLACEHOLDER);
  }
  while (output_wsls.size() < num_fp) {
    output_wsls.push_back(PLACEHOLDER);
  }
}

// writes out a preproc hyd table
void CStreamnode::write_preproc_hyd_table(std::ostream& os) const
{
    os << ":PreprocHydTable " << nodeID << "\n";
       os << "    :Attributes  nodeID  reachID  downnodeID  upnodeID1  upnodeID2  stationname  station  reach_length_DS  reach_length_US1  reach_length_US2  Flow  Flow_LOB  Flow_Main  Flow_ROB  Min_Elev  WSL  Depth  HydDepth  HydDepth_LOB  HydDepth_Main  HydDepth_ROB  TopWidth  TopWidth_LOB  TopWidth_Main  TopWidth_ROB  Velocity  Velocity_LOB  Velocity_Main  Velocity_ROB  K_Total  K_LOB  K_Main  K_ROB  alpha  Area  Area_LOB  Area_Main  Area_ROB  HRadius  HRadius_LOB  HRadius_Main  HRadius_ROB  WetPerimeter  WetPerimeter_LOB  WetPerimeter_Main  WetPerimeter_ROB  Energy_total  Velocity_head  Froude  Sf  Sf_Avg  Sbed  Length_Effective  Head_Loss  Manning_LOB  Manning_Main  Manning_ROB  Manning_Composite  K_Total_areaconv  K_Total_roughconv  K_Total_disconv  alpha_areaconv  alpha_roughconv  alpha_disconv  nc_equalforce  nc_equalvelocity  nc_wavgwp  nc_wavgarea  nc_wavgconv  Depth_Critical  cp_iterations  K_err  WS_err  Length_EnergyLoss  Length_EffectiveAdjusted" <<"\n";
    
    auto& df = *(depthdf);   // dereference pointer

    for (size_t i = 0; i < df.size(); i++)
    {
    const hydraulic_output* pHO = df[i];
 
    if (pHO == nullptr) {
    continue;
    }
 
    os
    << pHO->nodeID << " "
    << pHO->reachID << " "
    << pHO->downnodeID << " "
    << pHO->upnodeID1 << " "
    << pHO->upnodeID2 << " "
    << pHO->stationname << " "
    << pHO->station << " "
    << pHO->reach_length_DS << " "
    << pHO->reach_length_US1 << " "
    << pHO->reach_length_US2 << " "
    << pHO->flow << " "
    << pHO->flow_lob << " "
    << pHO->flow_main << " "
    << pHO->flow_rob << " "
    << pHO->min_elev << " "
    << pHO->wsl << " "
    << pHO->depth << " "
    << pHO->hyd_depth << " "
    << pHO->hyd_depth_lob << " "
    << pHO->hyd_depth_main << " "
    << pHO->hyd_depth_rob << " "
    << pHO->top_width << " "
    << pHO->top_width_lob << " "
    << pHO->top_width_main << " "
    << pHO->top_width_rob << " "
    << pHO->velocity << " "
    << pHO->velocity_lob << " "
    << pHO->velocity_main << " "
    << pHO->velocity_rob << " "
    << pHO->k_total << " "
    << pHO->k_lob << " "
    << pHO->k_main << " "
    << pHO->k_rob << " "
    << pHO->alpha << " "
    << pHO->area << " "
    << pHO->area_lob << " "
    << pHO->area_main << " "
    << pHO->area_rob << " "
    << pHO->hradius << " "
    << pHO->hradius_lob << " "
    << pHO->hradius_main << " "
    << pHO->hradius_rob << " "
    << pHO->wet_perimeter << " "
    << pHO->wet_perimeter_lob << " "
    << pHO->wet_perimeter_main << " "
    << pHO->wet_perimeter_rob << " "
    << pHO->energy_total << " "
    << pHO->velocity_head << " "
    << pHO->froude << " "
    << pHO->sf << " "
    << pHO->sf_avg << " "
    << pHO->sbed << " "
    << pHO->length_effective << " "
    << pHO->head_loss << " "
    << pHO->manning_lob << " "
    << pHO->manning_main << " "
    << pHO->manning_rob << " "
    << pHO->manning_composite << " "
    << pHO->k_total_areaconv << " "
    << pHO->k_total_roughconv << " "
    << pHO->k_total_disconv << " "
    << pHO->alpha_areaconv << " "
    << pHO->alpha_roughconv << " "
    << pHO->alpha_disconv << " "
    << pHO->nc_equalforce << " "
    << pHO->nc_equalvelocity << " "
    << pHO->nc_wavgwp << " "
    << pHO->nc_wavgarea << " "
    << pHO->nc_wavgconv << " "
    << pHO->depth_critical << " "
    << pHO->cp_iterations << " "
    << pHO->k_err << " "
    << pHO->ws_err << " "
    << pHO->length_energyloss << " "
    << pHO->length_effectiveadjusted
    << "\n";
    }
 
    os << ":EndPreprocHydTable\n";
}

// Destructor
CStreamnode::~CStreamnode() {
  for (std::vector<hydraulic_output *>::iterator i = depthdf->begin(); i != depthdf->end();
       i++) {
    delete (*i);
    *i = nullptr;
  }
  for (auto ptr : *depthdf) {
    delete ptr;
  }
  delete depthdf;
  depthdf = nullptr;
  delete mm;
  mm = nullptr;
}
