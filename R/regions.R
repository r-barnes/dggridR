KM_PER_DEGREE <- 111.195  # Of a great circle

# How many points we may look up at once; bounds memory use
SAMPLE_CHUNK <- 1e6

# The width of the grid's cells in degrees: the square root of their area
dg_cell_width <- function(dggs) {
  sqrt(dggetres(dggs)$area_km[dggs[['res']] + 1]) / KM_PER_DEGREE
}

# IDs of the cells containing the points of a lattice over a longitude/latitude box
dg_sample_box <- function(dggs, xmin, ymin, xmax, ymax, cellsize) {
  lats <- seq(ymin, ymax, length.out = ceiling((ymax - ymin) / cellsize) + 1)
  # Meridians converge, so fewer points are needed towards the poles
  n_lons <- ceiling((xmax - xmin) * cos(lats * pi / 180) / cellsize) + 1

  chunks <- split(seq_along(lats), cumsum(n_lons) %/% SAMPLE_CHUNK)
  cells <- lapply(chunks, function(rows) {
    lon <- unlist(lapply(n_lons[rows], function(n) seq(xmin, xmax, length.out = n)))
    unique(dgGEO_to_SEQNUM(dggs, lon, rep(lats[rows], n_lons[rows]))$seqnum)
  })
  unique(unlist(cells, use.names = FALSE))
}

# IDs of the cells which intersect a longitude/latitude box.
#
# A cell is certain to contain a lattice point if the lattice is finer than its
# inscribed circle. For the narrowest cells (triangles, at DGGRID's worst
# distortion) the inscribed radius is about 0.35 * sqrt(area), so a spacing under
# 0.49 * sqrt(area) will do.
dg_cells_in_box <- function(dggs, xmin, ymin, xmax, ymax, cellsize = NULL) {
  width <- dg_cell_width(dggs)
  if (!is.null(cellsize)) {
    if (cellsize > 0.5 * width)
      warning(
        'cellsize = ', cellsize, ' is too coarse for this grid, so cells may be missing. ',
        'Omit it to have a suitable value chosen.',
        call. = FALSE
      )
    return(dg_sample_box(dggs, xmin, ymin, xmax, ymax, cellsize))
  }

  cellsize <- 0.3 * width
  cells <- dg_sample_box(dggs, xmin, ymin, xmax, ymax, cellsize)

  # That may miss cells which are mostly outside of the box. So look in a frame
  # around it, broader than any cell, for those with a vertex inside the box.
  pad    <- 2 * width
  bottom <- max(ymin - pad, -90)
  top    <- min(ymax + pad, 90)
  shrink <- cos(max(abs(c(bottom, top))) * pi / 180)
  pad_x  <- min(pad / max(shrink, 1e-9), max(0, (360 - (xmax - xmin)) / 2))
  left   <- xmin - pad_x
  right  <- xmax + pad_x
  frame  <- c(
    dg_sample_box(dggs, left, bottom, right, ymin, cellsize),
    dg_sample_box(dggs, left, ymax, right, top, cellsize),
    dg_sample_box(dggs, left, ymin, xmin, ymax, cellsize),
    dg_sample_box(dggs, xmax, ymin, right, ymax, cellsize)
  )
  frame <- setdiff(frame, cells)
  if (length(frame) == 0) return(cells)

  v <- cpp_boundaries_long(dggs, frame, 0L)
  inside <- v$y >= ymin & v$y <= ymax & (v$x - xmin) %% 360 <= xmax - xmin
  union(cells, v$seqnum[inside])
}



#' @name dgrectgrid
#'
#' @title   Return the coordinates constituting the boundary of cells within a
#'          specified region
#'
#' @description     Note: This may generate odd results for very large
#'                  rectangles, because putting rectangles on spheres is
#'                  weird... as you should know, if you're using this package.
#'
#'                  If \code{minlon > maxlon} the rectangle is taken to cross the
#'                  antimeridian.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param minlat    Minimum latitude of region of interest
#'
#' @param minlon    Minimum longitude of region of interest
#'
#' @param maxlat    Maximum latitude of region of interest
#'
#' @param maxlon    Maximum longitude of region of interest
#'
#' @param cellsize  Distance, in degrees, between the points sampled to find the
#'                  cells. By default this is chosen to suit the size of the
#'                  grid's cells. Larger values may omit cells.
#'
#' @param \dots Further arguments passed to \code{\link{dgcellstogrid}}.
#'
#' @return Returns an sf object.
#'         If \code{!is.na(savegrid)}, returns a filename.
#'
#' @examples
#' library(dggridR)
#' dggs <- dgconstruct(spacing=1000,metric=FALSE,resround='down')
#'
#' #Get grid cells for the conterminous United States
#' grid <- dgrectgrid(dggs,
#'                minlat=24.7433195, minlon=-124.7844079,
#'                maxlat=49.3457868, maxlon=-66.9513812)
#' head(grid)
#' 
#' @export
dgrectgrid <- function(dggs, minlat = -1, minlon = -1, maxlat = -1, maxlon = -1, cellsize = NULL, ...) {
  dgverify(dggs)
  if (minlat > maxlat) stop('minlat must not be greater than maxlat')
  if (minlon > maxlon) maxlon <- maxlon + 360

  dgcellstogrid(dggs, dg_cells_in_box(dggs, minlon, minlat, maxlon, maxlat, cellsize), ...)
}



#' @name dgshptogrid
#'
#' @title           Return boundary coordinates for cells intersecting a
#'                  shapefile
#'
#' @description     Returns the coordinates constituting the boundary of the cells
#'                  which intersect the features (usually polygons) of a
#'                  shapefile or sf data frame. Coordinates are transformed to
#'                  longitude/latitude first if they have another CRS.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param shpfname  Either a sf data frame or the file name of the shapefile. Filename should end with '.shp'.
#'
#' @param cellsize  Distance, in degrees, between the points sampled to find the
#'                  cells. By default this is chosen to suit the size of the
#'                  grid's cells. Larger values may omit cells.
#'
#' @param \dots Further arguments passed to \code{\link{dgcellstogrid}}.
#'
#' @return Returns an sf object.
#'         If \code{!is.na(savegrid)}, returns a filename.
#'
#' @examples
#' library(dggridR)
#'
#' dggs <- dgconstruct(spacing=25, metric=FALSE, resround='nearest')
#' south_africa_grid <- dgshptogrid(dggs,dg_shpfname_south_africa())
#' head(south_africa_grid)
#' 
#' @export
dgshptogrid <- function(dggs, shpfname, cellsize = NULL, ...) {
  dgverify(dggs)

  if (inherits(shpfname, c('sf', 'sfc'))) {
    region <- shpfname
  } else {
    shpfname <- trimws(shpfname)
    if (!grepl('\\.shp$', shpfname))
      stop("Shapefile name does not end with '.shp'!")
    if (!file.exists(shpfname))
      stop('Shapefile does not exist!')
    region <- st_read(shpfname, quiet = TRUE)
  }

  region <- st_geometry(region)
  region <- if (is.na(st_crs(region))) st_set_crs(region, 4326) else st_transform(region, 4326)
  region <- st_make_valid(region)

  # Do each feature separately: together their bounding box may be mostly empty
  cells <- lapply(seq_along(region), function(i) {
    if (st_is_empty(region[i])) return(NULL)
    box        <- st_bbox(region[i])
    candidates <- dg_cells_in_box(dggs, box[['xmin']], box[['ymin']], box[['xmax']], box[['ymax']], cellsize)
    boundaries <- dgcellstogrid(dggs, candidates)
    boundaries$seqnum[lengths(st_intersects(boundaries, region[i])) > 0]
  })

  dgcellstogrid(dggs, unlist(cells), ...)
}
