#' @name dgpoints_to_cells
#'
#' @title Return grid cells containing input points
#'
#' @description
#'   Finds the grid cells that contain each of the supplied lon/lat points
#'   and returns their boundaries as an sf data frame (equivalent to DGGRID's
#'   \code{GENERATE_GRID_FROM_POINTS} operation). Duplicate points in the same
#'   cell are deduplicated; only cells with at least one point are returned. Points with
#'   missing coordinates are ignored.
#'
#' @param dggs        A dggs object from \code{\link{dgconstruct}}.
#' @param lon         Numeric vector of longitudes (decimal degrees).
#' @param lat         Numeric vector of latitudes (decimal degrees).
#' @param return_count Logical. If \code{TRUE}, add a \code{count} column with
#'                    the number of input points in each cell. Default: \code{FALSE}.
#' @param savegrid    If given, the shapefile to write the cells to.
#' @param return_sf   If \code{FALSE}, return a data frame of the coordinates of the
#'                    cells' vertices instead.
#' @param densify     Number of extra vertices to add along each edge.
#'
#' @return An sf data frame of cell boundaries. If \code{return_count=TRUE},
#'         includes a \code{count} integer column. If \code{!is.na(savegrid)},
#'         returns a filename.
#'
#' @examples
#' library(dggridR)
#' data(dgquakes)
#' dggs <- dgconstruct(spacing=1000, metric=FALSE, resround='down')
#' grid <- dgpoints_to_cells(dggs, dgquakes$lon, dgquakes$lat, return_count=TRUE)
#' head(grid)
#' 
#' @export
dgpoints_to_cells <- function(dggs, lon, lat, return_count = FALSE,
                              savegrid = NA, return_sf = TRUE, densify = 0L) {
  seqnums <- dgGEO_to_SEQNUM(dggs, lon, lat)$seqnum
  seqnums <- seqnums[!is.na(seqnums)]
  grid    <- dgcellstogrid(dggs, seqnums, return_sf = return_sf || !is.na(savegrid), densify = densify)
  if (return_count) {
    ids        <- unique(seqnums)
    counts     <- tabulate(match(seqnums, ids), length(ids))
    grid$count <- counts[match(grid$seqnum, ids)]
  }
  if (is.na(savegrid)) grid else dgsavegrid(grid, savegrid)
}



#' @name dgbin_points
#'
#' @title Aggregate point data into grid cells
#'
#' @description
#'   Bins a set of lon/lat points — optionally with associated numeric values
#'   — into the cells of a discrete global grid. Returns a data frame (no
#'   geometry) with per-cell statistics (equivalent to DGGRID's
#'   \code{BIN_POINT_VALS} / \code{BIN_POINT_PRESENCE} operations). Points with
#'   missing coordinates are ignored, as are missing values.
#'
#' @param dggs         A dggs object from \code{\link{dgconstruct}}.
#' @param lon          Numeric vector of longitudes (decimal degrees).
#' @param lat          Numeric vector of latitudes (decimal degrees).
#' @param values       Optional numeric vector of values to aggregate (same
#'                     length as \code{lon}/\code{lat}). If \code{NULL}, only
#'                     point counts are computed.
#' @param output_count Logical. Return count of points per cell.
#'                     Default: \code{TRUE} when \code{values} is \code{NULL},
#'                     \code{FALSE} otherwise.
#' @param output_mean  Logical. Return mean of values per cell. Only meaningful
#'                     when \code{values} is supplied. Default: \code{TRUE} when
#'                     \code{values} is not \code{NULL}.
#' @param output_total Logical. Return total (sum) of values per cell. Only
#'                     meaningful when \code{values} is supplied.
#'                     Default: \code{FALSE}.
#'
#' @return A data frame with a \code{seqnum} column (cell ID) plus whichever
#'         of \code{count}, \code{mean}, \code{total} were requested.
#'
#' @examples
#' library(dggridR)
#' data(dgquakes)
#' dggs <- dgconstruct(spacing=1000, metric=FALSE, resround='down')
#'
#' # Count earthquakes per cell
#' dgbin_points(dggs, dgquakes$lon, dgquakes$lat) |> head(20)
#'
#' # Aggregate magnitude per cell
#' dgbin_points(dggs, dgquakes$lon, dgquakes$lat, values=dgquakes$mag,
#'              output_count=TRUE, output_total=TRUE) |> head(20)
#' @export
dgbin_points <- function(dggs, lon, lat, values = NULL,
                         output_count = is.null(values),
                         output_mean  = !is.null(values),
                         output_total = FALSE) {
  has_values <- !is.null(values)
  if (has_values && length(values) != length(lon))
    stop('values must have the same length as lon/lat')
  if (!(output_count || (has_values && (output_mean || output_total))))
    stop('At least one of output_count, output_mean, output_total must be TRUE')

  seqnums <- dgGEO_to_SEQNUM(dggs, lon, lat)$seqnum
  located <- !is.na(seqnums)
  cells   <- GRP(seqnums[located], sort = TRUE)
  result  <- data.frame(seqnum = cells$groups[[1]])

  if (output_count) result$count <- cells$group.sizes
  if (has_values) {
    values <- as.numeric(values)[located]
    if (output_mean)  result$mean  <- fmean(values, cells, use.g.names = FALSE)
    if (output_total) result$total <- fsum(values, cells, use.g.names = FALSE)
  }
  result
}
