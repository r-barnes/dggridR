# Return boundary coordinates for cells intersecting a shapefile

Returns the coordinates constituting the boundary of the cells which
intersect the features (usually polygons) of a shapefile or sf data
frame. Coordinates are transformed to longitude/latitude first if they
have another CRS.

## Usage

``` r
dgshptogrid(dggs, shpfname, cellsize = NULL, ...)
```

## Arguments

- dggs:

  A dggs object from dgconstruct()

- shpfname:

  Either a sf data frame or the file name of the shapefile. Filename
  should end with '.shp'.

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

dggs <- dgconstruct(spacing=25, metric=FALSE, resround='nearest')
#> Resolution: 9, Area (mi^2): 1000.54522019281, Spacing (mi): 31.2406017233859, CLS (mi): 35.6922386250717
south_africa_grid <- dgshptogrid(dggs,dg_shpfname_south_africa())
head(south_africa_grid)
#> Simple feature collection with 6 features and 1 field
#> Geometry type: POLYGON
#> Dimension:     XY
#> Bounding box:  xmin: 16.08493 ymin: -29.32556 xmax: 17.74532 ymax: -27.6854
#> Geodetic CRS:  WGS 84
#>   seqnum                       geometry
#> 1  55027 POLYGON ((16.58095 -28.3876...
#> 2  55028 POLYGON ((17.04113 -27.6904...
#> 3  55108 POLYGON ((16.60916 -28.8569...
#> 4  55109 POLYGON ((17.07262 -28.1618...
#> 5  55190 POLYGON ((17.10396 -28.6325...
#> 6  55191 POLYGON ((17.56006 -27.9319...
```
