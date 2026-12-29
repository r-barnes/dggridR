# Return the coordinates constituting the boundary of cells within a specified region

Note: This may generate odd results for very large rectangles, because
putting rectangles on spheres is weird... as you should know, if you're
using this package.

If `minlon > maxlon` the rectangle is taken to cross the antimeridian.

## Usage

``` r
dgrectgrid(
  dggs,
  minlat = -1,
  minlon = -1,
  maxlat = -1,
  maxlon = -1,
  cellsize = NULL,
  ...
)
```

## Arguments

- dggs:

  A dggs object from dgconstruct()

- minlat:

  Minimum latitude of region of interest

- minlon:

  Minimum longitude of region of interest

- maxlat:

  Maximum latitude of region of interest

- maxlon:

  Maximum longitude of region of interest

- cellsize:

  Distance, in degrees, between the points sampled to find the cells. By
  default this is chosen to suit the size of the grid's cells. Larger
  values may omit cells.

- ...:

  Further arguments passed to
  [`dgcellstogrid`](https://sebkrantz.github.io/dggridR/dev/reference/dgcellstogrid.md).

## Value

Returns an sf object. If `!is.na(savegrid)`, returns a filename.

## Examples

``` r
library(dggridR)
dggs <- dgconstruct(spacing=1000,metric=FALSE,resround='down')
#> Resolution: 3, Area (mi^2): 729397.465520558, Spacing (mi): 843.496246531418, CLS (mi): 964.285490648183

#Get grid cells for the conterminous United States
grid <- dgrectgrid(dggs,
               minlat=24.7433195, minlon=-124.7844079,
               maxlat=49.3457868, maxlon=-66.9513812)
head(grid)
#> Simple feature collection with 6 features and 1 field
#> Geometry type: POLYGON
#> Dimension:     XY
#> Bounding box:  xmin: -137.6528 ymin: 15.90454 xmax: -67.80727 ymax: 55.77959
#> Geodetic CRS:  WGS 84
#>   seqnum                       geometry
#> 1     18 POLYGON ((-105.4738 51.9932...
#> 2     21 POLYGON ((-115.95 39.96695,...
#> 3     22 POLYGON ((-85.08052 49.7299...
#> 4     23 POLYGON ((-122.2927 27.605,...
#> 5     24 POLYGON ((-99.58977 39.6199...
#> 6     25 POLYGON ((-67.80727 42.4255...
```
