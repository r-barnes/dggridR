# Convert between coordinate systems

`dgX_to_Y(dggs, ...)` converts positions from coordinate system `X` to
`Y`. The functions you most likely want are `dgGEO_to_SEQNUM()`, which
finds the cells containing some points, and `dgSEQNUM_to_GEO()`, which
finds the centers of some cells.

The coordinate systems are:

- GEO:

  Longitude and latitude, in degrees.

- SEQNUM:

  Cell ID: whole numbers from 1 to
  [`dgmaxcell`](https://sebkrantz.github.io/dggridR/dev/reference/dgmaxcell.md)`(dggs)`.
  Converting to SEQNUM and back moves a point to the center of its cell.

- Q2DI:

  Cell address: a quad (one of 12 regions of the globe) and the cell's
  integer coordinates `i` and `j` on it.

- Q2DD:

  A quad and real-valued coordinates on it.

- PROJTRI:

  A triangular face of the icosahedron and real-valued coordinates on
  it.

- PLANE:

  Position on the unfolded icosahedron. Output only.

## Usage

``` r
dgGEO_to_GEO(dggs, in_lon_deg, in_lat_deg)

dgGEO_to_PROJTRI(dggs, in_lon_deg, in_lat_deg)

dgGEO_to_Q2DD(dggs, in_lon_deg, in_lat_deg)

dgGEO_to_Q2DI(dggs, in_lon_deg, in_lat_deg)

dgGEO_to_SEQNUM(dggs, in_lon_deg, in_lat_deg)

dgGEO_to_PLANE(dggs, in_lon_deg, in_lat_deg)

dgPROJTRI_to_GEO(dggs, in_tnum, in_tx, in_ty)

dgPROJTRI_to_PROJTRI(dggs, in_tnum, in_tx, in_ty)

dgPROJTRI_to_Q2DD(dggs, in_tnum, in_tx, in_ty)

dgPROJTRI_to_Q2DI(dggs, in_tnum, in_tx, in_ty)

dgPROJTRI_to_SEQNUM(dggs, in_tnum, in_tx, in_ty)

dgPROJTRI_to_PLANE(dggs, in_tnum, in_tx, in_ty)

dgQ2DD_to_GEO(dggs, in_quad, in_qx, in_qy)

dgQ2DD_to_PROJTRI(dggs, in_quad, in_qx, in_qy)

dgQ2DD_to_Q2DD(dggs, in_quad, in_qx, in_qy)

dgQ2DD_to_Q2DI(dggs, in_quad, in_qx, in_qy)

dgQ2DD_to_SEQNUM(dggs, in_quad, in_qx, in_qy)

dgQ2DD_to_PLANE(dggs, in_quad, in_qx, in_qy)

dgQ2DI_to_GEO(dggs, in_quad, in_i, in_j)

dgQ2DI_to_PROJTRI(dggs, in_quad, in_i, in_j)

dgQ2DI_to_Q2DD(dggs, in_quad, in_i, in_j)

dgQ2DI_to_Q2DI(dggs, in_quad, in_i, in_j)

dgQ2DI_to_SEQNUM(dggs, in_quad, in_i, in_j)

dgQ2DI_to_PLANE(dggs, in_quad, in_i, in_j)

dgSEQNUM_to_GEO(dggs, in_seqnum)

dgSEQNUM_to_PROJTRI(dggs, in_seqnum)

dgSEQNUM_to_Q2DD(dggs, in_seqnum)

dgSEQNUM_to_Q2DI(dggs, in_seqnum)

dgSEQNUM_to_SEQNUM(dggs, in_seqnum)

dgSEQNUM_to_PLANE(dggs, in_seqnum)
```

## Arguments

- dggs:

  A dggs object from
  [`dgconstruct()`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md).

- in_lon_deg, in_lat_deg:

  Vectors of longitudes and latitudes, in degrees. Mind the order!

- in_tnum:

  Vector of triangle numbers.

- in_tx, in_ty:

  Vectors of coordinates on the triangle.

- in_quad:

  Vector of quad numbers.

- in_qx, in_qy:

  Vectors of coordinates on the quad.

- in_i, in_j:

  Vectors of cell coordinates on the quad.

- in_seqnum:

  Vector of cell IDs.

## Value

A list of vectors, one for each component of the output coordinates:
`lon_deg` and `lat_deg`; `seqnum`; `quad`, `i`, and `j`; `quad`, `qx`,
and `qy`; `tnum`, `tx`, and `ty`; or `px` and `py`. Positions with
missing inputs have missing outputs.

## Examples

``` r
library(dggridR)
data(dgquakes)
dggs  <- dgconstruct(res = 5)
cells <- dgGEO_to_SEQNUM(dggs, dgquakes$lon, dgquakes$lat)$seqnum
head(cells)
#> [1] 2068 2197 2261  543  169 1093

centers <- dgSEQNUM_to_GEO(dggs, cells)
head(centers$lon_deg)
#> [1]  131.15583 -175.33443  167.37739  -10.12779 -107.03366  132.95994
```
