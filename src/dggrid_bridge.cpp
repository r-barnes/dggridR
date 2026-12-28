// The bridge between R and DGGRID.
//
// This is the only file which knows about both sides: R code calls the
// `[[Rcpp::export]]` functions below, which talk to DGGRID through `Grid`.
// DGGRID reports fatal errors by throwing DgException, which Rcpp turns into an
// R error.

#include <dglib/DgBoundedIDGG.h>
#include <dglib/DgGeoSphRF.h>
#include <dglib/DgIDGG.h>
#include <dglib/DgIDGGBase.h>
#include <dglib/DgIDGGSBase.h>
#include <dglib/DgIVec2D.h>
#include <dglib/DgLocVector.h>
#include <dglib/DgPolygon.h>
#include <dglib/DgProjTriRF.h>

#include <Rcpp.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

// Every integer up to this is exactly representable in an R numeric. Beyond it
// distinct cells would silently share an ID.
constexpr double MAX_EXACT_DOUBLE = 9007199254740992.0;  // 2^53

constexpr R_xlen_t INTERRUPT_INTERVAL = 4096;

void check_interrupt(const R_xlen_t i) {
  if (i % INTERRUPT_INTERVAL == 0) {
    Rcpp::checkUserInterrupt();
  }
}

struct GridSpec {
  long double pole_lon_deg;
  long double pole_lat_deg;
  long double azimuth_deg;
  int aperture;
  int res;
  std::string topology;
  std::string projection;
  bool is_mixed43;
  int num_ap4;

  explicit GridSpec(const Rcpp::List& dggs)
      : pole_lon_deg(Rcpp::as<double>(dggs["pole_lon_deg"])),
        pole_lat_deg(Rcpp::as<double>(dggs["pole_lat_deg"])),
        azimuth_deg(Rcpp::as<double>(dggs["azimuth_deg"])),
        aperture(Rcpp::as<int>(dggs["aperture"])),
        res(Rcpp::as<int>(dggs["res"])),
        topology(Rcpp::as<std::string>(dggs["topology"])),
        projection(Rcpp::as<std::string>(dggs["projection"])),
        // Objects saved by dggridR < 4 lack the mixed-aperture fields
        is_mixed43(dggs.containsElementNamed("aperture_type") &&
                   Rcpp::as<std::string>(dggs["aperture_type"]) == "MIXED43"),
        num_ap4(is_mixed43 ? Rcpp::as<int>(dggs["num_aperture_4_res"]) : 0) {}
};

// The neighbourhood metric each topology must be built with. DGGRID doesn't
// check this: a diamond grid given any metric but D4 silently uses an unfinished
// implementation that puts points in the wrong cells.
dgg::topo::DgGridMetric metric_for(const std::string& topology) {
  if (topology == "HEXAGON") return dgg::topo::D6;
  if (topology == "TRIANGLE") return dgg::topo::D3;
  if (topology == "DIAMOND") return dgg::topo::D4;
  Rcpp::stop("Unrecognised dggs topology '%s'", topology);
}

// A DGGRID grid system together with the reference-frame network that owns it.
class Grid {
 public:
  // `max_res` is the finest resolution that will be asked for.
  Grid(const GridSpec& spec, const int max_res)
      : res_(spec.res),
        geo_(*DgGeoSphRF::makeRF(network_, "GeodeticSph", WGS84_AUTHALIC_RADIUS_KM)),
        dggs_(*DgIDGGSBase::makeRF(
            network_, geo_, DgGeoCoord(spec.pole_lon_deg, spec.pole_lat_deg, false),
            spec.azimuth_deg, spec.aperture,
            // DGGRID builds resolutions [0, n) and hexagon grids look one finer
            std::max(max_res, spec.res) + 2, dgg::topo::stringToGridTopology(spec.topology),
            metric_for(spec.topology), "DGGS", spec.projection,
            /*isApSeq=*/false, DgApSeq::defaultApSeq, spec.is_mixed43, spec.num_ap4)) {}

  explicit Grid(const GridSpec& spec) : Grid(spec, spec.res) {}

  int res() const { return res_; }
  const DgGeoSphRF& geo() const { return geo_; }
  const DgIDGGSBase& dggs() const { return dggs_; }
  const DgIDGGBase& at(const int res) const { return dggs_.idggBase(res); }
  const DgIDGGBase& dgg() const { return at(res_); }

  // Number of cells at `res`, refusing grids whose cell IDs don't fit in R.
  double checked_num_cells(const int res) const {
    const double n = static_cast<double>(at(res).bndRF().size());
    if (!at(res).bndRF().validSize() || n > MAX_EXACT_DOUBLE) {
      Rcpp::stop(
          "Resolution %d of this grid has too many cells for their IDs to be "
          "represented exactly in R. Use a coarser resolution.",
          res);
    }
    return n;
  }

  std::unique_ptr<DgLocation> cell(const double id, const int res) const {
    return std::unique_ptr<DgLocation>(
        at(res).bndRF().locFromSeqNum(static_cast<unsigned long long int>(id)));
  }

  // The ID of the cell of resolution `res` containing `loc`
  double cell_id(DgLocation& loc, const int res) const {
    at(res).convert(&loc);
    return static_cast<double>(at(res).bndRF().seqNum(loc));
  }

 private:
  const int res_;
  DgRFNetwork network_;  // Owns everything below
  const DgGeoSphRF& geo_;
  const DgIDGGSBase& dggs_;
};

void check_cell_ids(const Rcpp::NumericVector& cells, const double num_cells) {
  for (const double c : cells) {
    // The negation also catches NaN and NA
    if (!(c >= 1 && c <= num_cells && c == std::floor(c))) {
      Rcpp::stop("Cell IDs must be whole numbers in the range [1, %.0f]; found %s.", num_cells,
                 std::isnan(c) ? "NA" : std::to_string(c));
    }
  }
}

////////////////////////////////////////////////////////////////////////////////
// Coordinate conversion

enum class Coords { GEO, PROJTRI, Q2DD, Q2DI, SEQNUM, PLANE };

Coords parse_coords(const std::string& name) {
  if (name == "GEO") return Coords::GEO;
  if (name == "PROJTRI") return Coords::PROJTRI;
  if (name == "Q2DD") return Coords::Q2DD;
  if (name == "Q2DI") return Coords::Q2DI;
  if (name == "SEQNUM") return Coords::SEQNUM;
  if (name == "PLANE") return Coords::PLANE;
  Rcpp::stop("Unrecognised coordinate system '%s'", name);
}

int num_columns(const Coords c) {
  switch (c) {
    case Coords::SEQNUM: return 1;
    case Coords::GEO:
    case Coords::PLANE: return 2;
    default: return 3;
  }
}

std::unique_ptr<DgLocation> read_location(const Grid& grid, const Coords from, const double* v) {
  const DgIDGGBase& dgg = grid.dgg();
  switch (from) {
    case Coords::GEO:
      return std::unique_ptr<DgLocation>(
          grid.geo().makeLocation(DgGeoCoord(v[0], v[1], false)));
    case Coords::PROJTRI:
      return std::unique_ptr<DgLocation>(dgg.projTriRF().makeLocation(
          DgProjTriCoord(static_cast<int>(v[0]), DgDVec2D(v[1], v[2]))));
    case Coords::Q2DD:
      return std::unique_ptr<DgLocation>(
          dgg.q2ddRF().makeLocation(DgQ2DDCoord(static_cast<int>(v[0]), DgDVec2D(v[1], v[2]))));
    case Coords::Q2DI:
      return std::unique_ptr<DgLocation>(dgg.makeLocation(DgQ2DICoord(
          static_cast<int>(v[0]), DgIVec2D(std::llround(v[1]), std::llround(v[2])))));
    case Coords::SEQNUM:
      return grid.cell(v[0], grid.res());
    default:
      Rcpp::stop("PLANE coordinates cannot be converted to other systems");
  }
}

// DGGRID's conversions mutate the location in place
void write_location(const Grid& grid, const Coords to, DgLocation& loc, double* v) {
  const DgIDGGBase& dgg = grid.dgg();
  switch (to) {
    case Coords::GEO: {
      grid.geo().convert(&loc);
      const DgGeoCoord& c = *grid.geo().getAddress(loc);
      v[0] = c.lonDegs();
      v[1] = c.latDegs();
      break;
    }
    case Coords::PROJTRI: {
      dgg.projTriRF().convert(&loc);
      const DgProjTriCoord& c = *dgg.projTriRF().getAddress(loc);
      v[0] = c.triNum();
      v[1] = c.coord().x();
      v[2] = c.coord().y();
      break;
    }
    case Coords::Q2DD: {
      dgg.q2ddRF().convert(&loc);
      const DgQ2DDCoord& c = *dgg.q2ddRF().getAddress(loc);
      v[0] = c.quadNum();
      v[1] = c.coord().x();
      v[2] = c.coord().y();
      break;
    }
    case Coords::Q2DI: {
      dgg.convert(&loc);
      const DgQ2DICoord& c = *dgg.getAddress(loc);
      v[0] = c.quadNum();
      v[1] = c.coord().i();
      v[2] = c.coord().j();
      break;
    }
    case Coords::SEQNUM:
      v[0] = grid.cell_id(loc, grid.res());
      break;
    case Coords::PLANE: {
      dgg.planeRF().convert(&loc);
      const DgDVec2D& c = *dgg.planeRF().getAddress(loc);
      v[0] = c.x();
      v[1] = c.y();
      break;
    }
  }
}

////////////////////////////////////////////////////////////////////////////////
// Cell boundaries

// The vertices of a cell, counter-clockwise as seen from outside the sphere
DgPolygon cell_boundary(const Grid& grid, const DgLocation& cell, const int densify) {
  DgPolygon boundary(grid.dgg());
  grid.dgg().setVertices(cell, boundary, densify);
  grid.geo().convert(boundary);
  // DGGRID lists the vertices of triangles, and only triangles, clockwise
  if (grid.dgg().gridTopo() == dgg::topo::Triangle) {
    std::reverse(boundary.addressVec().begin(), boundary.addressVec().end());
  }
  return boundary;
}

// Calls visit(id, boundary) for each requested cell, or every cell if NULL
template <class Visitor>
void visit_cells(const Grid& grid, const Rcpp::Nullable<Rcpp::NumericVector>& cells,
                 const int densify, Visitor visit) {
  const double num_cells = grid.checked_num_cells(grid.res());
  Rcpp::NumericVector ids;
  R_xlen_t n = static_cast<R_xlen_t>(num_cells);
  if (cells.isNotNull()) {
    ids = Rcpp::NumericVector(cells.get());
    check_cell_ids(ids, num_cells);
    n = ids.size();
  }
  for (R_xlen_t i = 0; i < n; i++) {
    check_interrupt(i);
    const double id = cells.isNotNull() ? ids[i] : static_cast<double>(i + 1);
    visit(id, cell_boundary(grid, *grid.cell(id, grid.res()), densify));
  }
}

}  // namespace

////////////////////////////////////////////////////////////////////////////////
// Functions called from R

// [[Rcpp::export]]
Rcpp::List cpp_convert(Rcpp::List dggs, std::string from, std::string to, Rcpp::List columns) {
  const Grid grid{GridSpec(dggs)};
  const Coords in_coords = parse_coords(from);
  const Coords out_coords = parse_coords(to);
  const int n_in = num_columns(in_coords);
  const int n_out = num_columns(out_coords);

  if (columns.size() != n_in) {
    Rcpp::stop("%s coordinates have %d components", from, n_in);
  }
  std::vector<Rcpp::NumericVector> in;
  for (int c = 0; c < n_in; c++) {
    in.push_back(Rcpp::as<Rcpp::NumericVector>(columns[c]));
    if (in[c].size() != in[0].size()) {
      Rcpp::stop("Coordinate vectors must all have the same length");
    }
  }
  const R_xlen_t n = in[0].size();
  std::vector<Rcpp::NumericVector> out;
  for (int c = 0; c < n_out; c++) {
    out.emplace_back(n, NA_REAL);
  }

  double num_cells = 0;
  if (in_coords == Coords::SEQNUM || out_coords == Coords::SEQNUM) {
    num_cells = grid.checked_num_cells(grid.res());
  }

  for (R_xlen_t i = 0; i < n; i++) {
    check_interrupt(i);
    double v[3];
    bool is_finite = true;
    for (int c = 0; c < n_in; c++) {
      v[c] = in[c][i];
      is_finite = is_finite && std::isfinite(v[c]);
    }
    if (!is_finite) {
      continue;  // Missing in, missing out
    }
    if (in_coords == Coords::GEO && std::abs(v[1]) > 90) {
      Rcpp::stop(
          "Latitudes must be in the range [-90, 90]; found %f. "
          "Are longitude and latitude swapped?",
          v[1]);
    }
    if (in_coords == Coords::SEQNUM) {
      check_cell_ids(Rcpp::NumericVector::create(v[0]), num_cells);
    }
    const auto loc = read_location(grid, in_coords, v);
    write_location(grid, out_coords, *loc, v);
    for (int c = 0; c < n_out; c++) {
      out[c][i] = v[c];
    }
  }

  return Rcpp::List(out.begin(), out.end());
}

// Closed longitude/latitude rings, as the body of an sf geometry column.
// [[Rcpp::export]]
Rcpp::List cpp_boundaries_sfg(Rcpp::List dggs, Rcpp::Nullable<Rcpp::NumericVector> cells,
                              int densify) {
  const Grid grid{GridSpec(dggs)};
  const Rcpp::CharacterVector sfg_class = {"XY", "POLYGON", "sfg"};
  std::vector<double> ids;
  Rcpp::List polygons(cells.isNull() ? static_cast<R_xlen_t>(grid.checked_num_cells(grid.res()))
                                     : Rf_xlength(cells.get()));

  visit_cells(grid, cells, densify, [&](const double id, const DgPolygon& boundary) {
    const int n = boundary.size();
    Rcpp::NumericMatrix ring(n + 1, 2);
    for (int i = 0; i <= n; i++) {
      const DgGeoCoord& c = *grid.geo().getAddress(boundary[i % n]);
      ring(i, 0) = c.lonDegs();
      ring(i, 1) = c.latDegs();
    }
    Rcpp::List polygon = Rcpp::List::create(ring);
    polygon.attr("class") = sfg_class;
    polygons[ids.size()] = polygon;
    ids.push_back(id);
  });

  return Rcpp::List::create(Rcpp::Named("seqnum") = ids, Rcpp::Named("geometry") = polygons);
}

// The same rings in long format: one row per vertex.
// [[Rcpp::export]]
Rcpp::List cpp_boundaries_long(Rcpp::List dggs, Rcpp::Nullable<Rcpp::NumericVector> cells,
                               int densify) {
  const Grid grid{GridSpec(dggs)};
  std::vector<double> x, y, seqnum;

  visit_cells(grid, cells, densify, [&](const double id, const DgPolygon& boundary) {
    const int n = boundary.size();
    for (int i = 0; i <= n; i++) {
      const DgGeoCoord& c = *grid.geo().getAddress(boundary[i % n]);
      x.push_back(c.lonDegs());
      y.push_back(c.latDegs());
      seqnum.push_back(id);
    }
  });

  return Rcpp::List::create(Rcpp::Named("x") = x, Rcpp::Named("y") = y,
                            Rcpp::Named("seqnum") = seqnum);
}

// Cells related to each of `cells`: its "neighbor"s, or its "child"ren or
// "parent" at the adjacent resolution.
// [[Rcpp::export]]
Rcpp::List cpp_relatives(Rcpp::List dggs, Rcpp::NumericVector cells, std::string relation) {
  const GridSpec spec(dggs);
  const int res = spec.res;
  const int target_res = relation == "child" ? res + 1 : relation == "parent" ? res - 1 : res;
  const Grid grid(spec, std::max(res, target_res));
  check_cell_ids(cells, grid.checked_num_cells(res));
  grid.checked_num_cells(target_res);

  std::vector<double> from, to;
  for (R_xlen_t i = 0; i < cells.size(); i++) {
    check_interrupt(i);
    const auto loc = grid.cell(cells[i], res);

    if (relation == "parent") {
      // The coarse cell containing the centre of this one. Not DGGRID's
      // setParents(): that finds the cells containing this one's vertices, some
      // of which only touch it at a corner, in no useful order.
      from.push_back(cells[i]);
      to.push_back(grid.cell_id(*loc, target_res));
      continue;
    }

    DgLocVector relatives;
    if (relation == "neighbor") {
      relatives = DgLocVector(grid.dgg());
      grid.dgg().convert(loc.get());
      grid.dgg().setAddNeighbors(*grid.dgg().getAddress(*loc), relatives);
    } else if (relation == "child") {
      grid.dggs().setAllChildren(res, *loc, relatives);
    } else {
      Rcpp::stop("Unrecognised relation '%s'", relation);
    }

    if (relatives.size() == 0) {
      Rcpp::stop("DGGRID found no %s for cell %.0f", relation, cells[i]);
    }
    for (int k = 0; k < relatives.size(); k++) {
      DgLocation relative(relatives[k]);
      from.push_back(cells[i]);
      to.push_back(grid.cell_id(relative, target_res));
    }
  }

  return Rcpp::List::create(from, to);
}

// Per-resolution cell statistics for resolutions 0..max_res.
//
// DGGRID's own cell counts are 64-bit integers, which wrap around at fine
// resolutions (e.g. aperture 7, resolution 22), taking the areas derived from
// them along. So count in floating point, starting from DGGRID's resolution 0.
// [[Rcpp::export]]
Rcpp::DataFrame cpp_grid_stats(Rcpp::List dggs, int max_res) {
  GridSpec spec(dggs);
  spec.res = 0;
  const Grid grid(spec, max_res);
  const int n = max_res + 1;
  Rcpp::IntegerVector res(n);
  Rcpp::NumericVector cells(n), area(n), spacing(n), cls(n);

  // Refining multiplies the number of cells by the aperture, except that a
  // hexagon grid's 12 pentagons are worth 5/6 of a cell each: 2 cells in all.
  const double pentagon_deficit = spec.topology == "HEXAGON" ? 2 : 0;
  const double earth_radius = grid.geo().earthRadiusKM();
  double count = static_cast<double>(grid.at(0).gridStats().nCells());
  for (int r = 0; r < n; r++) {
    if (r > 0) {
      const int aperture = !spec.is_mixed43 ? spec.aperture : r <= spec.num_ap4 ? 4 : 3;
      count = (count - pentagon_deficit) * aperture + pentagon_deficit;
    }
    res[r] = r;
    cells[r] = count;
    area[r] = static_cast<double>(grid.geo().totalAreaKM()) / (count - pentagon_deficit);
    spacing[r] = static_cast<double>(grid.at(r).gridStats().cellDistKM());
    // Diameter of the spherical cap with the same area as a cell
    cls[r] = 4 * earth_radius * std::asin(std::sqrt(area[r] / M_PI) / (2 * earth_radius));
  }

  return Rcpp::DataFrame::create(Rcpp::Named("res") = res, Rcpp::Named("cells") = cells,
                                 Rcpp::Named("area_km") = area,
                                 Rcpp::Named("spacing_km") = spacing,
                                 Rcpp::Named("cls_km") = cls);
}

// Turn string-based symbol lookup off entirely; everything is registered.
// [[Rcpp::init]]
void force_registered_symbols(DllInfo* dll) {
  R_forceSymbols(dll, TRUE);
}
