# The boundaries of `cells`, or of every cell if NULL, in the form requested by
# the user of dgcellstogrid() and friends
dg_boundaries <- function(dggs, cells, savegrid, return_sf, densify) {
  densify <- as.integer(densify)
  if (length(densify) != 1 || is.na(densify) || densify < 0)
    stop('densify must be a non-negative integer')

  if (is.na(savegrid) && !return_sf)
    return(list2DF(cpp_boundaries_long(dggs, cells, densify)))

  boundaries <- cpp_boundaries_sfg(dggs, cells, densify)
  grid <- st_sf(seqnum = boundaries$seqnum, geometry = st_sfc(boundaries$geometry, crs = 4326))
  if (is.na(savegrid)) grid else dgsavegrid(grid, savegrid)
}



#' @name dgearthgrid
#'
#' @title   Return the coordinates constituting the boundary of cells for the
#'          entire Earth
#'
#' @description     Note: If you have a high-resolution grid this may take a
#'                  very long time to execute.
#'
#'
#' @param dggs      A dggs object from dgconstruct().
#' @param densify   Integer. Number of extra vertices to add along each cell
#'                  edge (0 = none). Larger values produce smoother boundaries
#'                  for coarse-resolution cells. Default: 0.
#' @inheritParams dgcellstogrid
#'
#'
#' @return Returns an sf object.
#'         If \code{!is.na(savegrid)}, returns a filename.
#'
#' @examples
#' \donttest{
#' library(dggridR)
#' dggs         <- dgconstruct(res=20)
#' res          <- dg_closest_res_to_spacing(dggs,spacing=1000,round='down',metric=FALSE)
#' dggs         <- dgsetres(dggs,res)
#' gridfilename <- dgearthgrid(dggs,savegrid=tempfile(fileext=".shp")) #Save directly to a file
#' }
#' @export
dgearthgrid <- function(dggs, savegrid = NA, return_sf = TRUE, densify = 0L) {
  dgverify(dggs)
  dg_boundaries(dggs, NULL, savegrid, return_sf, densify)
}



#' @name dgcellstogrid
#'
#' @title           Return boundary coordinates for specified cells
#'
#' @description     Returns the coordinates constituting the boundary of a
#'                  specified set of cells. Duplicates are eliminated to reduce
#'                  processing and storage requirements.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param cells     The cells to get the boundaries of
#'
#' @param savegrid  If savegrid is set to a file path, then a shapefile
#'                  containing the grid is written to that path and the filename
#'                  is returned. No other manipulations are done.
#'                  Default: NA (do not save grid, return it)
#'
#' @param return_sf logical. If \code{FALSE}, a long-format data frame giving the coordinates of the vertices of each cell is returned. This is considerably faster and more memory efficient than creating an sf data frame.
#'
#' @param densify   Integer. Number of extra vertices to add along each cell
#'                  edge (0 = none). Larger values produce smoother boundaries
#'                  for coarse-resolution cells. Default: 0.
#'
#' @return Returns an sf object.
#'         If \code{!is.na(savegrid)}, returns a filename.
#'
#' @examples
#' library(dggridR)
#' data(dgquakes)
#'
#' #Construct a grid with cells about ~1000 miles wide
#' dggs          <- dgconstruct(spacing=1000,metric=FALSE)
#' dgquakes$cell <- dgGEO_to_SEQNUM(dggs,dgquakes$lon,dgquakes$lat)$seqnum
#'
#' #Get grid cells for the earthquakes identified
#' grid          <- dgcellstogrid(dggs, dgquakes$cell)
#' head(grid)
#' 
#' @export
dgcellstogrid <- function(dggs, cells, savegrid = NA, return_sf = TRUE, densify = 0L) {
  dgverify(dggs)
  if (is.null(cells)) cells <- numeric()  # Or we'd get every cell
  dg_boundaries(dggs, sort(unique(cells), na.last = TRUE), savegrid, return_sf, densify)
}



#' @name dgsavegrid
#'
#' @title           Saves a generated grid to a shapefile
#'
#' @description     Saves a generated grid to a shapefile
#'
#' @param grid      Grid to be saved
#' @param shpfname  File to save the grid to
#'
#' @return          The filename the grid was saved to
#'
#' @keywords internal
dgsavegrid <- function(grid, shpfname) {
  write_sf(grid, shpfname, driver = 'ESRI Shapefile', layer = 'dggrid')
  shpfname
}
