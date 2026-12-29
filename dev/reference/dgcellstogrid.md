# Return boundary coordinates for specified cells

Returns the coordinates constituting the boundary of a specified set of
cells. Duplicates are eliminated to reduce processing and storage
requirements.

## Usage

``` r
dgcellstogrid(dggs, cells, savegrid = NA, return_sf = TRUE, densify = 0L)
```

## Arguments

- dggs:

  A dggs object from dgconstruct()

- cells:

  The cells to get the boundaries of

- savegrid:

  If savegrid is set to a file path, then a shapefile containing the
  grid is written to that path and the filename is returned. No other
  manipulations are done. Default: NA (do not save grid, return it)

- return_sf:

  logical. If `FALSE`, a long-format data frame giving the coordinates
  of the vertices of each cell is returned. This is considerably faster
  and more memory efficient than creating an sf data frame.

- densify:

  Integer. Number of extra vertices to add along each cell edge (0 =
  none). Larger values produce smoother boundaries for coarse-resolution
  cells. Default: 0.

## Value

Returns an sf object. If `!is.na(savegrid)`, returns a filename.

## Examples

``` r
library(dggridR)
data(dgquakes)

#Construct a grid with cells about ~1000 miles wide
dggs          <- dgconstruct(spacing=1000,metric=FALSE)
#> Resolution: 3, Area (mi^2): 729397.465520558, Spacing (mi): 843.496246531418, CLS (mi): 964.285490648183
dgquakes$cell <- dgGEO_to_SEQNUM(dggs,dgquakes$lon,dgquakes$lat)$seqnum

#Get grid cells for the earthquakes identified
grid          <- dgcellstogrid(dggs, dgquakes$cell)
head(grid)
#> Simple feature collection with 6 features and 1 field
#> Geometry type: POLYGON
#> Dimension:     XY
#> Bounding box:  xmin: -175.3344 ymin: 46.04604 xmax: 178.3157 ymax: 86.38746
#> Geodetic CRS:  WGS 84
#>   seqnum                       geometry
#> 1      1 POLYGON ((4.665569 52.58336...
#> 2      2 POLYGON ((-168.75 65.09003,...
#> 3      4 POLYGON ((11.25 72.07407, 3...
#> 4      5 POLYGON ((-141.9737 73.8495...
#> 5      7 POLYGON ((-1.684287 59.7585...
#> 6      8 POLYGON ((-141.9024 59.8661...
```
