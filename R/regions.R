KM_PER_DEGREE <- 111.195  # Of a great circle

# How many points we may look up at once; bounds memory use
SAMPLE_CHUNK <- 1e6

# The width of the grid's cells in degrees: the square root of their area
dg_cell_width <- function(dggs) {
  sqrt(dggetres(dggs)$area_km[dggs[['res']] + 1]) / KM_PER_DEGREE
}

# IDs of the cells containing the points of lattices over longitude/latitude
# boxes. The bounds are vectors, with an element for each box. Looking up all of
# the points together matters: preparing a grid takes longer than using it.
dg_sample_boxes <- function(dggs, xmin, ymin, xmax, ymax, cellsize) {
  # A row of points, along a parallel, is described by its box and latitude
  n_lats <- ceiling((ymax - ymin) / cellsize) + 1
  box    <- rep(seq_along(n_lats), n_lats)
  step   <- (ymax - ymin) / pmax(n_lats - 1, 1)
  lat    <- pmin(ymin[box] + (sequence(n_lats) - 1) * step[box], ymax[box])
  # Meridians converge, so fewer points are needed towards the poles
  width  <- (xmax - xmin)[box]
  n_lons <- ceiling(width * cos(lat * pi / 180) / cellsize) + 1

  chunks <- split(seq_along(lat), cumsum(n_lons) %/% SAMPLE_CHUNK)
  cells <- lapply(chunks, function(rows) {
    row  <- rep(rows, n_lons[rows])
    lon  <- xmin[box[row]] + (sequence(n_lons[rows]) - 1) * (width / pmax(n_lons - 1, 1))[row]
    unique(dgGEO_to_SEQNUM(dggs, lon, lat[row])$seqnum)
  })
  unique(unlist(cells, use.names = FALSE))
}

# The longitude/latitude box around each feature
dg_bounds <- function(region) {
  if (!sf_use_s2()) {
    box <- vapply(region, function(feature) as.numeric(st_bbox(feature)), numeric(4))
    return(list(xmin = box[1, ], ymin = box[2, ], xmax = box[3, ], ymax = box[4, ]))
  }
  # st_bbox() is only about the vertices. But edges are arcs of great circles,
  # which go further towards the poles than their ends do, and features may
  # contain a pole or cross the antimeridian.
  box     <- s2_bounds_rect(region)
  crosses <- box$lng_lo > box$lng_hi
  list(xmin = box$lng_lo, ymin = box$lat_lo, xmax = box$lng_hi + 360 * crosses, ymax = box$lat_hi)
}

# IDs of cells which include all of those that intersect longitude/latitude boxes.
#
# A cell is certain to contain a lattice point if the lattice is finer than its
# inscribed circle. For the narrowest cells (triangles, at DGGRID's worst
# distortion) the inscribed radius is about 0.35 * sqrt(area), so a spacing under
# 0.49 * sqrt(area) will do.
#
# That may miss cells which are mostly outside of a box. So `nearby` has those in
# a frame around it, broader than any cell, which may or may not intersect it.
dg_cells_in_boxes <- function(dggs, xmin, ymin, xmax, ymax, cellsize = NULL) {
  width <- dg_cell_width(dggs)
  if (!is.null(cellsize)) {
    if (cellsize > 0.5 * width)
      warning(
        'cellsize = ', cellsize, ' is too coarse for this grid, so cells may be missing. ',
        'Omit it to have a suitable value chosen.',
        call. = FALSE
      )
    return(list(inside = dg_sample_boxes(dggs, xmin, ymin, xmax, ymax, cellsize), nearby = numeric()))
  }

  cellsize <- 0.3 * width
  pad      <- 2 * width
  bottom   <- pmax(ymin - pad, -90)
  top      <- pmin(ymax + pad, 90)
  shrink   <- cos(pmax(abs(bottom), abs(top)) * pi / 180)
  pad_x    <- pmin(pad / pmax(shrink, 1e-9), pmax(0, (360 - (xmax - xmin)) / 2))
  left     <- xmin - pad_x
  right    <- xmax + pad_x

  inside <- dg_sample_boxes(dggs, xmin, ymin, xmax, ymax, cellsize)
  frame  <- dg_sample_boxes(
    dggs,
    xmin = c(left,   left,  left, xmax),
    ymin = c(bottom, ymax,  ymin, ymin),
    xmax = c(right,  right, xmin, right),
    ymax = c(ymin,   top,   ymax, ymax),
    cellsize
  )
  list(inside = inside, nearby = setdiff(frame, inside))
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

  cells <- dg_cells_in_boxes(dggs, minlon, minlat, maxlon, maxlat, cellsize)
  v     <- cpp_boundaries_long(dggs, cells$nearby, 0L)
  # Those nearby cells which intersect the rectangle have a vertex inside of it
  inside <- v$y >= minlat & v$y <= maxlat & (v$x - minlon) %% 360 <= maxlon - minlon

  dgcellstogrid(dggs, union(cells$inside, v$seqnum[inside]), ...)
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

  region <- region[!st_is_empty(region)]

  cells    <- numeric()
  is_point <- st_is(region, c('POINT', 'MULTIPOINT'))
  if (any(is_point)) {
    points <- st_coordinates(region[is_point])
    cells  <- dgGEO_to_SEQNUM(dggs, points[, 'X'], points[, 'Y'])$seqnum
  }

  region <- region[!is_point]
  if (length(region) > 0) {
    # A box for each feature, since a box around all of them may be mostly empty
    box        <- dg_bounds(region)
    candidates <- dg_cells_in_boxes(dggs, box$xmin, box$ymin, box$xmax, box$ymax, cellsize)
    boundaries <- dgcellstogrid(dggs, c(candidates$inside, candidates$nearby))
    cells      <- c(cells, boundaries$seqnum[lengths(st_intersects(boundaries, region)) > 0])
  }

  dgcellstogrid(dggs, cells, ...)
}
