# Return grid cells containing input points

Finds the grid cells that contain each of the supplied lon/lat points
and returns their boundaries as an sf data frame (equivalent to DGGRID's
`GENERATE_GRID_FROM_POINTS` operation). Duplicate points in the same
cell are deduplicated; only cells with at least one point are returned.
Points with missing coordinates are ignored.

## Usage

``` r
dgpoints_to_cells(
  dggs,
  lon,
  lat,
  return_count = FALSE,
  savegrid = NA,
  return_sf = TRUE,
  densify = 0L
)
```

## Arguments

- dggs:

  A dggs object from
  [`dgconstruct`](https://sebkrantz.github.io/dggridR/dev/reference/dgconstruct.md).

- lon:

  Numeric vector of longitudes (decimal degrees).

- lat:

  Numeric vector of latitudes (decimal degrees).

- return_count:

  Logical. If `TRUE`, add a `count` column with the number of input
  points in each cell. Default: `FALSE`.

- savegrid:

  If given, the shapefile to write the cells to.

- return_sf:

  If `FALSE`, return a data frame of the coordinates of the cells'
  vertices instead.

- densify:

  Number of extra vertices to add along each edge.

## Value

An sf data frame of cell boundaries. If `return_count=TRUE`, includes a
`count` integer column. If `!is.na(savegrid)`, returns a filename.

## Examples

``` r
library(dggridR)
data(dgquakes)
dggs <- dgconstruct(spacing=1000, metric=FALSE, resround='down')
#> Resolution: 3, Area (mi^2): 729397.465520558, Spacing (mi): 843.496246531418, CLS (mi): 964.285490648183
grid <- dgpoints_to_cells(dggs, dgquakes$lon, dgquakes$lat, return_count=TRUE)
head(grid)
#> Simple feature collection with 6 features and 2 fields
#> Geometry type: POLYGON
#> Dimension:     XY
#> Bounding box:  xmin: -175.3344 ymin: 46.04604 xmax: 178.3157 ymax: 86.38746
#> Geodetic CRS:  WGS 84
#>   seqnum                       geometry count
#> 1      1 POLYGON ((4.665569 52.58336...     1
#> 2      2 POLYGON ((-168.75 65.09003,...   701
#> 3      4 POLYGON ((11.25 72.07407, 3...    35
#> 4      5 POLYGON ((-141.9737 73.8495...   257
#> 5      7 POLYGON ((-1.684287 59.7585...    68
#> 6      8 POLYGON ((-141.9024 59.8661...   190
```
