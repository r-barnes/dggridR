# Package index

## Grid Construction

Construct and configure a Discrete Global Grid System (dggs)
specification.

- [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md)
  : Construct a discrete global grid system (dggs) object
- [`dgsetres()`](https://sebkrantz.github.io/dggridR/dev/reference/dgsetres.md)
  : Set the resolution of a dggs object
- [`dgverify()`](https://sebkrantz.github.io/dggridR/dev/reference/dgverify.md)
  : Verify that a dggs object has appropriate values

## Grid Information

Inspect a dggs object: print a summary, retrieve per-resolution
statistics, count cells, and automatically select a resolution from a
target area, spacing, or characteristic length scale.

- [`dginfo()`](https://sebkrantz.github.io/dggridR/dev/reference/dginfo.md)
  : Print info about a dggs object to the screen
- [`dggetres()`](https://sebkrantz.github.io/dggridR/dev/reference/dggetres.md)
  : Get table of grid resolution information
- [`dgmaxcell()`](https://sebkrantz.github.io/dggridR/dev/reference/dgmaxcell.md)
  : Get largest cell id for a dggs
- [`dg_closest_res()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_closest_res.md)
  : Determine an appropriate grid resolution based on input data.
- [`dg_closest_res_to_area()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_closest_res_to_area.md)
  : Determine resolution based on desired area
- [`dg_closest_res_to_cls()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_closest_res_to_cls.md)
  : Determine an appropriate grid resolution based on a desired
  characteristic length scale of the cells.
- [`dg_closest_res_to_spacing()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_closest_res_to_spacing.md)
  : Determine grid resolution from desired spacing.

## Grid Materialization

Generate grid cell boundaries as sf geometries for plotting and spatial
analysis.

- [`dgearthgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgearthgrid.md)
  : Return the coordinates constituting the boundary of cells for the
  entire Earth
- [`dgcellstogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgcellstogrid.md)
  : Return boundary coordinates for specified cells
- [`dgrectgrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgrectgrid.md)
  : Return the coordinates constituting the boundary of cells within a
  specified region
- [`dgshptogrid()`](https://sebkrantz.github.io/dggridR/dev/reference/dgshptogrid.md)
  : Return boundary coordinates for cells intersecting a shapefile

## Point Aggregation

Aggregate lon/lat point data into grid cells.
[`dgpoints_to_cells()`](https://sebkrantz.github.io/dggridR/dev/reference/dgpoints_to_cells.md)
returns an sf grid (optionally with per-cell counts);
[`dgbin_points()`](https://sebkrantz.github.io/dggridR/dev/reference/dgbin_points.md)
returns a lightweight data frame of per-cell statistics.

- [`dgpoints_to_cells()`](https://sebkrantz.github.io/dggridR/dev/reference/dgpoints_to_cells.md)
  : Return grid cells containing input points
- [`dgbin_points()`](https://sebkrantz.github.io/dggridR/dev/reference/dgbin_points.md)
  : Aggregate point data into grid cells

## Cell Relationships

Query spatial relationships between cells.
[`dgneighbors()`](https://sebkrantz.github.io/dggridR/dev/reference/dgneighbors.md)
finds adjacent cells;
[`dgchildren()`](https://sebkrantz.github.io/dggridR/dev/reference/dgchildren.md)
and
[`dgparent()`](https://sebkrantz.github.io/dggridR/dev/reference/dgparent.md)
navigate the grid hierarchy across resolution levels.

- [`dgneighbors()`](https://sebkrantz.github.io/dggridR/dev/reference/dgneighbors.md)
  : Return neighboring cell IDs for each input cell
- [`dgchildren()`](https://sebkrantz.github.io/dggridR/dev/reference/dgchildren.md)
  : Return immediate child cell IDs for each input cell
- [`dgparent()`](https://sebkrantz.github.io/dggridR/dev/reference/dgparent.md)
  : Return parent cell ID for each input cell

## Coordinate Conversion

Convert between the five cell address systems supported by DGGRID:
**GEO** (geographic lon/lat), **SEQNUM** (globally unique integer cell
ID), **Q2DI** (quad-based integer coordinates), **Q2DD** (quad-based
double coordinates), and **PROJTRI** (projected triangle coordinates).
Functions follow the naming convention `dgINPUT_to_OUTPUT`.
[`dgGEO_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
and
[`dgSEQNUM_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
are the most commonly used.

- [`dgGEO_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgGEO_to_PROJTRI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgGEO_to_Q2DD()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgGEO_to_Q2DI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgGEO_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgGEO_to_PLANE()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgPROJTRI_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgPROJTRI_to_PROJTRI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgPROJTRI_to_Q2DD()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgPROJTRI_to_Q2DI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgPROJTRI_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgPROJTRI_to_PLANE()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DD_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DD_to_PROJTRI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DD_to_Q2DD()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DD_to_Q2DI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DD_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DD_to_PLANE()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DI_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DI_to_PROJTRI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DI_to_Q2DD()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DI_to_Q2DI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DI_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgQ2DI_to_PLANE()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgSEQNUM_to_GEO()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgSEQNUM_to_PROJTRI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgSEQNUM_to_Q2DD()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgSEQNUM_to_Q2DI()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgSEQNUM_to_SEQNUM()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  [`dgSEQNUM_to_PLANE()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_conversions.md)
  : Convert between coordinate systems

## Data

Example dataset and helper utilities bundled with the package.

- [`dgquakes`](https://sebkrantz.github.io/dggridR/dev/reference/dgquakes.md)
  : All earthquakes with magnitude \>=3.0 earthquakes for 2015
- [`dg_shpfname_south_africa()`](https://sebkrantz.github.io/dggridR/dev/reference/dg_shpfname_south_africa.md)
  : National border of South Africa
