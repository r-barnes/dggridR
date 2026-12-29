# Get largest cell id for a dggs

Cells are labeled 1-N. This function returns N. This is useful if you
want to choose cells from the dggs randomly.

## Usage

``` r
dgmaxcell(dggs, res = NA)
```

## Arguments

- dggs:

  A dggs object from dgconstruct()

- res:

  If NA, use the resolution specified by the dggs. Otherwise, override
  the resolution.

## Value

The maximum cell id.

## Examples

``` r
#Choose a set of cells randomly distributed over the Earth
library(dggridR)
dggs    <- dgconstruct(spacing=1000, metric=FALSE, resround='down')
#> Resolution: 3, Area (mi^2): 729397.465520558, Spacing (mi): 843.496246531418, CLS (mi): 964.285490648183
N       <- 100                                 #Number of cells
maxcell <- dgmaxcell(dggs)                     #Get maximum cell id
cells   <- sample(1:maxcell, N, replace=FALSE) #Choose random cells
grid    <- dgcellstogrid(dggs,cells) #Get grid
head(grid)
#> Simple feature collection with 6 features and 1 field
#> Geometry type: POLYGON
#> Dimension:     XY
#> Bounding box:  xmin: -175.3344 ymin: 52.58336 xmax: 178.3157 ymax: 86.38746
#> Geodetic CRS:  WGS 84
#>   seqnum                       geometry
#> 1      2 POLYGON ((-168.75 65.09003,...
#> 2      3 POLYGON ((-168.75 86.38746,...
#> 3      4 POLYGON ((11.25 72.07407, 3...
#> 4      5 POLYGON ((-141.9737 73.8495...
#> 5      6 POLYGON ((-32.91511 79.8413...
#> 6      9 POLYGON ((-93.47677 75.4880...
```
