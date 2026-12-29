# The finest resolution DGGRID supports
MAX_RES <- 30

MILES_PER_KM <- 0.621371



#' @name dginfo
#'
#' @title Print info about a dggs object to the screen
#'
#' @description
#'          dggs objects have many settings. This returns all of them, along
#'          with info about the grid being specified.
#'
#' @param dggs A dggs object from dgconstruct()
#'
#' @return No return value. All info is printed to the screen.
#'
#' @examples
#' library(dggridR)
#' dginfo(dgconstruct(res=20))
#' 
#' @export
dginfo <- function(dggs) {
  dgverify(dggs)
  print(dggs)
  print(format(dggetres(dggs), digits = 7, scientific = FALSE))
  invisible(NULL)
}



#' @name dggetres
#'
#' @title      Get table of grid resolution information
#'
#' @description
#'             Gets a grid's resolution and cell property info as a data frame.
#'
#' @param dggs A dggs object from dgconstruct()
#'
#' @return     A data frame containing the resolution levels, number of cells,
#'             area of those cells, intercell spacing, and characteristic length
#'             scale of the cells. All values are in kilometres.
#'
#' @examples
#' library(dggridR)
#' dggetres(dgconstruct(res=20))
#' 
#' @export
dggetres <- function(dggs) {
  dgverify(dggs)
  cpp_grid_stats(dggs, MAX_RES)
}



#' @name dgmaxcell
#'
#' @title      Get largest cell id for a dggs
#'
#' @description
#'             Cells are labeled 1-N. This function returns N. This is useful if
#'             you want to choose cells from the dggs randomly.
#'
#' @param dggs A dggs object from dgconstruct()
#'
#' @param res  If NA, use the resolution specified by the dggs. Otherwise,
#'             override the resolution.
#'
#' @return     The maximum cell id.
#'
#' @examples
#' #Choose a set of cells randomly distributed over the Earth
#' library(dggridR)
#' dggs    <- dgconstruct(spacing=1000, metric=FALSE, resround='down')
#' N       <- 100                                 #Number of cells
#' maxcell <- dgmaxcell(dggs)                     #Get maximum cell id
#' cells   <- sample(1:maxcell, N, replace=FALSE) #Choose random cells
#' grid    <- dgcellstogrid(dggs,cells) #Get grid
#' head(grid)
#' 
#' @export
dgmaxcell <- function(dggs, res = NA) {
  if (!is.na(res)) dggs <- dgsetres(dggs, res)
  dgverify(dggs)
  # Resolutions start from 0
  cpp_grid_stats(dggs, dggs[['res']])$cells[dggs[['res']] + 1]
}



#' @name dg_closest_res
#'
#' @title Determine an appropriate grid resolution based on input data.
#'
#' @description
#'          This is a generic function that is used to determine an appropriate
#'          resolution given an area, cell spacing, or correlated length scale.
#'          It does so by extracting the appropriate length/area column and
#'          searching it for a value close to the input.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param col       Column in which to search for a close value. Should be:
#'                  area_km, spacing_km, or cls_km.
#'
#' @param val       The value to search for
#'
#' @param round     What direction to search in. Must be nearest, up, or down.
#'
#' @param show_info Print the area, spacing, and CLS of the chosen resolution.
#'
#' @param metric    Whether input and output should be in metric (TRUE) or
#'                  imperial (FALSE)
#'
#' @return A number representing the grid resolution
#'
#' @examples
#' library(dggridR)
#' dggs <- dgconstruct(res=20)
#' res  <- dg_closest_res(dggs,'area_km',1)
#' dgsetres(dggs,res)
#' 
#' @export
dg_closest_res <- function(dggs, col, val, round = 'nearest', show_info = TRUE, metric = TRUE) {
  if (!(col %in% c('area_km', 'spacing_km', 'cls_km')))
    stop("'col' must be one of area_km, spacing_km, or cls_km")

  stats <- dggetres(dggs)
  units <- c('km^2', 'km', 'km')
  if (!metric) {
    stats$area_km    <- stats$area_km * MILES_PER_KM^2
    stats$spacing_km <- stats$spacing_km * MILES_PER_KM
    stats$cls_km     <- stats$cls_km * MILES_PER_KM
    units <- c('mi^2', 'mi', 'mi')
  }

  # Cells get smaller with increasing resolution
  sizes <- stats[[col]]
  idx <- switch(
    round,
    up      = utils::tail(which(sizes > val), 1),
    down    = utils::head(which(sizes < val), 1),
    nearest = which.min(abs(sizes - val)),
    stop('Unrecognised rounding direction. Must be up, down, or nearest.', call. = FALSE)
  )
  if (length(idx) == 0)
    stop('No resolution has cells ', if (round == 'up') 'larger' else 'smaller', ' than ', val, call. = FALSE)

  if (show_info)
    # paste0() so that numbers are given in full, whatever options('digits') is
    cat(paste0(
      'Resolution: ', stats$res[idx],
      ', Area (', units[1], '): ', stats$area_km[idx],
      ', Spacing (', units[2], '): ', stats$spacing_km[idx],
      ', CLS (', units[3], '): ', stats$cls_km[idx], '\n'
    ))

  stats$res[idx]
}



#' @name dg_closest_res_to_area
#'
#' @title           Determine resolution based on desired area
#'
#' @description
#'                  Determine an appropriate grid resolution based on a desired
#'                  cell area.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param area      The desired area of the grid's cells
#'
#' @param round     What direction to search in. Must be nearest, up, or down.
#'
#' @param show_info Print the area, spacing, and CLS of the chosen resolution.
#'
#' @param metric    Whether input and output should be in metric (TRUE) or
#'                  imperial (FALSE)
#'
#' @return A number representing the grid resolution
#'
#' @examples
#' library(dggridR)
#' dggs <- dgconstruct(res=20)
#' res  <- dg_closest_res_to_area(dggs,1)
#' dgsetres(dggs,res)
#' 
#' @export
dg_closest_res_to_area <- function(dggs, area, round = 'nearest', show_info = TRUE, metric = TRUE) {
  dg_closest_res(dggs, 'area_km', area, round, show_info, metric)
}


#' @name dg_closest_res_to_spacing
#'
#' @title           Determine grid resolution from desired spacing.
#'
#' @description     Determine an appropriate grid resolution based on a desired
#'                  spacing between the center of adjacent cells.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param spacing   The desired spacing between the center of adjacent cells
#'
#' @param round     What direction to search in. Must be nearest, up, or down.
#'
#' @param show_info Print the area, spacing, and CLS of the chosen resolution.
#'
#' @param metric    Whether input and output should be in metric (TRUE) or
#'                  imperial (FALSE)
#'
#' @return A number representing the grid resolution
#'
#' @examples
#' library(dggridR)
#' dggs <- dgconstruct(res=20)
#' res  <- dg_closest_res_to_spacing(dggs,1)
#' dgsetres(dggs,res)
#' 
#' @export
dg_closest_res_to_spacing <- function(dggs, spacing, round = 'nearest', show_info = TRUE, metric = TRUE) {
  dg_closest_res(dggs, 'spacing_km', spacing, round, show_info, metric)
}


#' @name dg_closest_res_to_cls
#'
#' @title Determine an appropriate grid resolution based on a desired
#'        characteristic length scale of the cells.
#'
#' @description
#'          The characteristic length scale (CLS) is the diameter of a spherical
#'          cap of the same area as a cell of the specified resolution.
#'
#' @param dggs      A dggs object from dgconstruct()
#'
#' @param cls       The desired CLS of the cells.
#'
#' @param round     What direction to search in. Must be nearest, up, or down.
#'
#' @param show_info Print the area, spacing, and CLS of the chosen resolution.
#'
#' @param metric    Whether input and output should be in metric (TRUE) or
#'                  imperial (FALSE)
#'
#' @return A number representing the grid resolution
#'
#' @examples
#' library(dggridR)
#' dggs <- dgconstruct(res=20)
#' res  <- dg_closest_res_to_cls(dggs,1)
#' dgsetres(dggs,res)
#' 
#' @export
dg_closest_res_to_cls <- function(dggs, cls, round = 'nearest', show_info = TRUE, metric = TRUE) {
  dg_closest_res(dggs, 'cls_km', cls, round, show_info, metric)
}
