# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working
with code in this repository.

## Package Overview

dggridR is an R package providing Discrete Global Grids (DGGs) — spatial
binning using equal-area hexagonal, triangular, and diamond cells across
Earth’s surface. It bridges R to the DGGRID C++ engine via Rcpp.

## Common Commands

``` r

# Install package from source (run in R)
devtools::install()

# Build and check
devtools::build()
devtools::check()

# Run tests
devtools::test()

# Regenerate documentation (NAMESPACE, .Rd files)
devtools::document()

# Load for interactive development (faster than install)
devtools::load_all()
```

``` bash
# Regenerate src/DGGRID and src/Makevars from the submodule
git submodule update --init && tools/update-dggrid.sh
```

## Architecture

**R API** (`R/`) — `construct.R` builds a grid spec (class `dggs`, a
list), `resolution.R` selects resolutions, `boundaries.R` and
`regions.R` materialize cells as sf geometries, `relatives.R` has
neighbors/parents/children, `points.R` bins points, and `conversions.R`
has the 30 coordinate conversions.

**Bridge** (`src/dggrid_bridge.cpp`) — The only C++ which knows about
both Rcpp and DGGRID. All input is validated here, because DGGRID mostly
doesn’t. `src/r_console.cpp` sends DGGRID’s messages to the R console.

**DGGRID Engine** (`src/DGGRID/`, `src/Makevars`) — Vendored C++
library, **entirely generated** by `tools/update-dggrid.sh` from
`submodules/DGGRID`. Never edit by hand. `tools/dggrid-sources.txt`
lists the files used and `tools/patches/` holds our only modifications,
which have also been committed to a branch of r-barnes/DGGRID to send
upstream.

## Coordinate Systems

The 30 functions in `R/conversions.R` convert between: - **GEO** —
geographic (lon_deg, lat_deg) - **SEQNUM** — globally unique integer
cell ID (most commonly used) - **Q2DI** / **Q2DD** — quad-based
integer/double coordinates - **PROJTRI** — projected triangle -
**PLANE** — planar (output only)

[`dgGEO_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
and
[`dgSEQNUM_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
are the most commonly used.

## Key Design Decisions

- `tests/testthat/test-invariants.R` checks geometric properties that
  any correct grid must have, against geometry code that doesn’t come
  from DGGRID. Prefer extending it to recording expected output.
- `metric_for()` in the bridge matters: DGGRID silently misplaces points
  if a grid is built with the wrong metric for its topology.
- Cell IDs are passed to R as doubles, so grids with more than 2^53
  cells are refused.
- DGGRID’s `setParents()` isn’t used, because it returns cells that
  merely touch at a corner.
- The engine keeps few dependencies: no shapelib, GDAL, or PROJ.

## Updating DGGRID

See `CONTRIBUTING.md`.
