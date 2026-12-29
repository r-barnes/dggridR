# Changelog

## dggridR (development version)

### Results that change

- **Diamond grids now give the right answers.** All previous versions
  built them with the wrong neighbourhood metric, which made DGGRID use
  an unfinished implementation. In version 3.1.1 about 7% of points at
  resolution 1, falling to 1% at resolution 5, were given an ID that
  doesn’t exist or that of a cell far away. Please redo analyses which
  used `topology = "DIAMOND"`. Hexagon and triangle grids weren’t
  affected.
- **Points on the corners of triangles are now put in a triangle which
  touches them.** In version 3.1.1 about 0.3% of the corners were put in
  one nearby instead. Points elsewhere weren’t affected.
- **[`dgGEO_to_PLANE()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  now gives the right answers.** About 85% of its results were wrong,
  some of them NaN or infinite, because of an out of bounds read in
  DGGRID. Other conversions to PLANE weren’t affected.
- `area`, `spacing`, and `cls` given with `metric = FALSE` now choose
  the right resolution. Square miles were converted to square kilometers
  using the factor for miles, so asking for 1000 mi² cells gave 333 mi²
  ones.
- `spacing` now chooses the right resolution for triangle and mixed
  aperture grids. DGGRID’s spacings were too large, by 1.7 times for
  triangles and up to 1.9 times for mixed apertures.
- [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  returns the cells which intersect the features, as documented, rather
  than those intersecting their bounding box. It also transforms
  features to longitude/latitude if they have another CRS.
- [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  no longer misses cells near the long edges of features, which bulge
  towards the poles, or for features which cross the antimeridian or
  contain a pole. The time it takes depends upon the size of the
  features, not of the boxes around them.
- [`dgrectgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgrectgrid.md)
  and
  [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  choose a suitable `cellsize` by default, so no longer miss cells of
  fine grids ([\#61](https://github.com/r-barnes/dggridR/issues/61),
  [\#77](https://github.com/r-barnes/dggridR/issues/77)). They warn if
  you give one that’s too coarse.
- [`dgrectgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgrectgrid.md)
  finds cells which only reach across a thin rectangle with one corner.
- [`dgrectgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgrectgrid.md)
  takes `minlon > maxlon` to mean that the rectangle crosses the
  antimeridian.
- [`dgparent()`](https://sebkrantz.github.io/dggridR/dev/reference/dgparent.md)
  returns the cell containing the center of each cell. It could return
  one which only touched it at a corner.
- [`dgmaxcell()`](https://sebkrantz.github.io/dggridR/dev/reference/dgmaxcell.md)
  and
  [`dggetres()`](https://sebkrantz.github.io/dggridR/dev/reference/dggetres.md)
  are right for mixed aperture grids and no longer overflow at fine
  resolutions.
- The vertices of triangles are now listed counter-clockwise, like those
  of all other cells.

### Errors instead of garbage

- Missing or infinite coordinates give an `NA` cell. They used to give
  1.5e19.
- It’s now an error to give latitudes outside of \[-90, 90\], coordinate
  vectors with different lengths, or cell IDs which aren’t in the grid;
  or to use grids with so many cells that R can’t represent their IDs
  exactly.
- It’s now an error to give triangle or quad numbers that don’t exist,
  points outside of their triangle or quad, or `Q2DI` coordinates that
  aren’t a cell’s. Some of these crashed R, and others gave the wrong
  place.
- Asking to round to a resolution which doesn’t exist is an error.
- Diamond and triangle grids must have `aperture = 4`, which is now
  their default.

### Other changes

- `num_aperture_4_res` may be larger than `res`, so
  [`dgsetres()`](https://sebkrantz.github.io/dggridR/dev/reference/dgsetres.md)
  can make a mixed aperture grid as coarse as you like.
- The arguments of
  [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  that were new in 4.1 now follow the others, so code which gives those
  by position works as it did in version 3.
- [`dgpoints_to_cells()`](https://sebkrantz.github.io/dggridR/dev/reference/dgpoints_to_cells.md)
  can save its counts to a shapefile.
- DGGRID has been updated from 9.0b to 9.41. It’s now an unmodified copy
  of a release from <https://github.com/sahrk/DGGRID>, apart from a few
  small fixes in `tools/patches`.
- This fixes the crash on loading the package that kept 4.1 off CRAN.
  The cause was in DGGRID: a global in `DgHierNdx.cpp` was initialised
  by copying globals from other files, which might not have been
  initialised yet. It crashes with GCC 16 without any involvement by R,
  Rcpp, or C++ I/O, so the workarounds for those have been removed.
- [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  returns an object with class `dggs`, which has a
  [`print()`](https://rdrr.io/r/base/print.html) method. It can still be
  used as a list.
- The C++ interface to DGGRID has been rewritten, and the wk dependency
  removed.
- New tests check that grids of every kind tile the sphere, that points
  are inside of their cells, that ISEA cells have equal areas, and that
  our ISEA projection matches PROJ’s.

## dggridR 4.1.1-4.1.7

- Continuing fix for the Debian/Linux
  [`dyn.load()`](https://rdrr.io/r/base/dynload.html) segfault
  (`address (nil), cause 'memory not mapped'`) seen only on the CRAN
  pretest box (R-devel built with `gcc-16`, libstdc++-16,
  `-D_FORTIFY_SOURCE=3`). The R Extensions manual (§5.6) is explicit
  that using C++ I/O in shared libraries loaded by R is best avoided:
  “Examples have been seen where merely loading a DLL that contained
  calls to C++ I/O upset R’s own C I/O.” Earlier releases eliminated
  `#include <Rcpp.h>` from `DgBase.h` (used by ~100 translation units),
  disabled `RCPP_USE_GLOBAL_ROSTREAM`, and routed `dgcout` / `dgcerr`
  through `Rprintf` / `REprintf` instead of `Rcpp::Rcout` /
  `Rcpp::Rcerr`. That still left file-scope
  `static Rcpp::Rostream<...> Rcout/Rcerr` objects in every TU that
  included `<Rcpp.h>` (Rcpp declares them inside
  `Rcpp/iostream/Rstreambuf.h`). Their `std::ostream(streambuf*)`
  constructors run inside the dynamic loader before R has finished
  initialising the .so, and on this specific toolchain they trip a NULL
  dereference during libstdc++ locale init. 4.1.7 removes them from the
  .so entirely:

  - New `src/dggridR_overrides/Rcpp/iostream/Rstreambuf.h` shadows the
    upstream Rcpp header via `PKG_CPPFLAGS = -IdggridR_overrides` in
    `src/Makevars`. The override keeps the `Rcpp::Rstreambuf` /
    `Rcpp::Rostream` template declarations that `Rcpp/routines.h` needs
    to compile its inline `Rcpp_cout_get()` / `Rcpp_cerr_get()` callable
    lookups, but drops the two file-scope `static Rostream<...>`
    instances. `nm` on the resulting `dggridR.so` shows zero
    `Rostream`-related vtable, RTTI, or static instance symbols (down
    from a full set in 4.1.6).
  - Every header that included `<iostream>` purely to obtain
    `std::ostream` / `std::endl` for `operator<<` declarations now
    includes `<ostream>` instead. This removes libstdc++’s
    `std::__ioinit` static initialiser from those translation units,
    dropping yet another category of load-time iostream construction.
  - Retained mitigations from 4.1.6: `DgBase.cpp` is `<Rcpp.h>`-free
    (custom `Rprintf`-backed `std::streambuf` for `dgcout` / `dgcerr`);
    `RcppExports.cpp` is `<Rcpp.h>`-free; `copy_to_src/dglib.cpp` is
    `<Rcpp.h>`-free. Only `Rwrapper.cpp` and `Rwrapper.h` still include
    `<Rcpp.h>` (because they legitimately need `Rcpp::List`,
    `Rcpp::NumericVector`, and `RCPP_MODULE`), and with the Rstreambuf
    override above they no longer drag any `Rcpp::Rostream` static
    instances into the .so.

- Persisted the new patches in `update_from_upstream.sh` so they survive
  future syncs from the DGGRID submodule.

  After these changes `nm dggridR.so` shows the minimum
  static-initialiser footprint compatible with Rcpp modules: a handful
  of `__GLOBAL__sub_I_*` functions from the DGGRID engine’s existing
  `const std::string` / `const DgDVec2D` / `const DgIcosaTri[]` etc.
  file-scope initialisers (which have been in the upstream code for
  years and pose no load-time risk), and **zero** `Rcpp::Rostream` /
  `Rcpp::Rstreambuf` symbols anywhere in the .so.

- Fixed install warnings from signed/unsigned comparisons in
  `DgDiscRFSGrids.h` and `DgZ3StringRF.cpp`.

- Guarded MSVC-only `#pragma comment(lib, ...)` in `safileio.c` to avoid
  GCC unknown pragma warnings.

- Fixed integer truncation warnings by replacing C
  [`abs()`](https://rdrr.io/r/base/MathFun.html) with `std::abs()` for
  `long long` arguments in DGGRID headers.

- Added durable patch steps in `update_from_upstream.sh` so these fixes
  survive source regeneration.

## dggridR 4.1.0

- [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  gains `aperture = 7` for ISEA7H / FULLER7H hexagonal grids.
- [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  gains `aperture_type = "MIXED43"` with `num_aperture_4_res` for
  ISEA43H / FULLER43H mixed-aperture grids.
- [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  gains `orient = "RANDOM"` for a uniformly random icosahedral
  orientation (reproducible via
  [`set.seed()`](https://rdrr.io/r/base/Random.html)).
- New `dgneighbors(dggs, cells)` returns the adjacent cell IDs for each
  input cell (hexagonal grids only).
- New `dgchildren(dggs, cells)` returns the child cell IDs at the next
  finer resolution.
- New `dgparent(dggs, cells)` returns the parent cell ID at the next
  coarser resolution.
- New `dgpoints_to_cells(dggs, lon, lat)` maps lon/lat points to grid
  cells and returns an sf grid with optional per-cell counts.
- New `dgbin_points(dggs, lon, lat, values)` aggregates point data into
  grid cells, returning per-cell count, mean, and/or total as a data
  frame.
- [`dgearthgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgearthgrid.md)
  and
  [`dgcellstogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgcellstogrid.md)
  gain a `densify` parameter to insert extra vertices along cell edges
  for smoother boundaries.
- [`dgearthgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgearthgrid.md)
  and
  [`dgcellstogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgcellstogrid.md)
  now materialize sf polygon grids through a native C implementation
  using R’s C API, preserving DGGRID ring order and avoiding the
  previous s2/collapse polygon construction path. Illustrative
  conversion timings for full-earth grids improved from 3.854s to 0.150s
  at res 9 (~26x). This is achieved also via the *wk* package.
- pkgdown site added at <https://sebkrantz.github.io/dggridR/>.

## dggridR 4.0.0

- Updated bundled DGGRID C++ engine to v9.0b (upstream
  [SebKrantz/DGGRID](https://github.com/SebKrantz/DGGRID)).
- Re-architected `DgIDGGSBase::makeRF()` call for new v9.0b parameter
  order (`isApSeq`, `DgApSeq`, `hierNdxSysType`).
- `update_from_upstream.sh` rewritten for macOS compatibility
  (Perl-based text transforms) and updated to track SebKrantz/DGGRID.
- Fixed numeric precision issue on Apple Silicon introduced by DGGRID
  v9.0b.
- New DeepWiki AI documentation at
  <https://deepwiki.com/r-barnes/dggridR>.

## dggridR 3.1.1

CRAN release: 2026-01-20

- Bumped R dependency to 4.1.0 to fix CRAN issues.

## dggridR 3.1.0

CRAN release: 2024-07-26

- Fixed a numeric precision issue on Apple Silicon
  ([\#63](https://github.com/r-barnes/dggridR/issues/63)).
- Removed dplyr, rlang, and sp as dependencies; added collapse and s2
  (zero additional transitive dependencies), yielding significant
  performance gains especially in grid materialization.
- [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  now accepts an sf object in memory in addition to a shapefile path.
- [`dgcellstogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgcellstogrid.md),
  [`dgearthgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgearthgrid.md),
  [`dgrectgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgrectgrid.md),
  and
  [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  gain `return_sf = TRUE`; setting `return_sf = FALSE` returns a
  memory-efficient long data frame of cell-vertex coordinates.

## dggridR 3.0.0

CRAN release: 2023-01-18

- Fixes memory leaks in DGGRID.
- Switches from rgdal to the sf package.
- `dgtransform()` removed (previously deprecated); use
  [`dgGEO_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  instead.

## dggridR 2.0.3

CRAN release: 2018-04-06

- Fixed bugs in
  [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  and
  [`dgrectgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgrectgrid.md)
  where `cellsize` was not respected.
- More informative warning messages.

## dggridR 2.0.0

- Complete restructuring of the internal C++ engine for improved speed
  and robustness across operating systems.
- Restructured engine directory layout to reduce compilation complexity.
- [`dg_shpfname_south_africa()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_shpfname_south_africa.md)
  converted from an object to a function.

## dggridR 1.0.0

- [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  gains `azimuth`, `pole_lat`, and `pole_lon` parameters.
- Added pentagon location map to the vignette.

## dggridR 0.1.0 and earlier

- Initial development releases: grid generation, shapefile support
  ([`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)),
  debugging utilities, FLOSS licensing via Clipper, and various
  compiler-compatibility and CRAN-compliance fixes.
