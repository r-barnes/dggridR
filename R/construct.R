#' @name dgconstruct
#'
#' @title      Construct a discrete global grid system (dggs) object
#'
#' @description
#'             Construct a discrete global grid system (dggs) object
#'
#' @param projection Type of grid to use. Options are: ISEA and FULLER.
#'                   Default: ISEA
#'
#' @param topology   Shape of cell. Options are: HEXAGON, DIAMOND, TRIANGLE.
#'                   Default: HEXAGON
#'
#' @param aperture   How finely subsequent resolution levels divide the grid.
#'                   Options are: 3, 4, 7 (HEXAGON only). Not all options work
#'                   with all projections and topologies: DIAMOND and TRIANGLE
#'                   grids are always aperture 4. Default: 3 for HEXAGON, 4
#'                   otherwise.
#'
#' @param res  Resolution. Must be in the range [0,30]. Larger values represent
#'             finer resolutions. Appropriate resolutions can be found with
#'             dg_closest_res_to_area(), dg_closest_res_to_spacing(), and
#'             dg_closest_res_to_cls(). Default is 9, which corresponds to a
#'             cell area of ~2600 sq km and a cell spacing of ~50 km.
#'             Only one of res, area, spacing, or cls should be used.
#'
#' @param precision Round output to this number of decimal places. Must be in
#'                  the range [0,30]. Default: 7.
#'
#' @param area      The desired area of the grid's cells.
#'                  Only one of res, area, spacing, or cls should be used.
#'
#' @param spacing   The desired spacing between the center of adjacent cells.
#'                  Only one of res, area, spacing, or cls should be used.
#'
#' @param cls       The desired CLS of the cells.
#'                  Only one of res, area, spacing, or cls should be used.
#'
#' @param resround  What direction to search in. Must be nearest, up, or down.
#'
#' @param show_info Print the area, spacing, and CLS of the chosen resolution.
#'
#' @param metric    Whether input and output should be in metric (TRUE) or
#'                  imperial (FALSE)
#'
#' @param azimuth_deg   Rotation in degrees of grid about its pole, value in [0,360].
#'                      Default=0.
#'
#' @param pole_lat_deg  Latitude in degrees of the pole, value in [-90,90].
#'                      Default=58.28252559.
#'
#' @param pole_lon_deg  Longitude in degrees of the pole, value in [-180,180].
#'                      Default=11.25.
#'
#' @param aperture_type  Aperture sequence type. Options are: \code{"PURE"} (single
#'                       aperture value), \code{"MIXED43"} (aperture-4
#'                       resolutions followed by aperture-3 ones, HEXAGON only). Default: \code{"PURE"}.
#'
#' @param num_aperture_4_res  For \code{aperture_type = "MIXED43"}: number of
#'                            aperture-4 resolutions before switching to aperture-3.
#'                            Must be in [0,30]. If it's more than \code{res}, every
#'                            resolution up to that has aperture 4. Default: 0.
#'
#' @param orient    Grid orientation. Options are: \code{"SPECIFIED"} (use explicit
#'                  pole and azimuth values) or \code{"RANDOM"} (random uniform
#'                  orientation; use \code{set.seed()} before for reproducibility).
#'                  Default: \code{"SPECIFIED"}.
#'
#' @return          Returns a dggs object (a list of class \code{"dggs"}) which can be passed to other dggridR
#'                  functions
#'
#' @examples
#' library(dggridR)
#' dggs <- dgconstruct(res=20)
#' str(dggs)
#'
#' dggs <- dgconstruct(area=5,metric=FALSE)
#'
#' # Aperture-7 hexagonal grid (ISEA7H)
#' dggs7 <- dgconstruct(aperture=7, res=3)
#'
#' # Mixed aperture grid (ISEA43H)
#' dggsM <- dgconstruct(aperture_type='MIXED43', num_aperture_4_res=2, res=5)
#'
#' # Random orientation (reproducible with set.seed)
#' set.seed(42)
#' dggs_r <- dgconstruct(res=4, orient='RANDOM')
#' @export
dgconstruct <- function(
  projection         = 'ISEA',
  aperture           = if (topology == 'HEXAGON') 3 else 4,
  topology           = 'HEXAGON',
  res                = NA,
  precision          = 7,
  area               = NA,
  spacing            = NA,
  cls                = NA,
  resround           = 'nearest',
  metric             = TRUE,
  show_info          = TRUE,
  azimuth_deg        = 0,
  pole_lat_deg       = 58.28252559,
  pole_lon_deg       = 11.25,
  # New arguments go last, so that code which gives the others by position works
  aperture_type      = 'PURE',
  num_aperture_4_res = 0L,
  orient             = 'SPECIFIED'
) {
  if (sum(!is.na(c(res, area, spacing, cls))) != 1)
    stop('Exactly one of res, area, spacing, or cls must be given')

  if (!(orient %in% c('SPECIFIED', 'RANDOM')))
    stop("orient must be 'SPECIFIED' or 'RANDOM'")

  if (orient == 'RANDOM') {
    pole_lat_deg <- asin(stats::runif(1, -1, 1)) * 180 / pi
    pole_lon_deg <- stats::runif(1, -180, 180)
    azimuth_deg  <- stats::runif(1, 0, 360)
  }

  dggs <- structure(
    list(
      pole_lon_deg       = pole_lon_deg,
      pole_lat_deg       = pole_lat_deg,
      azimuth_deg        = azimuth_deg,
      aperture           = aperture,
      aperture_type      = aperture_type,
      num_aperture_4_res = num_aperture_4_res,
      # Unless given, this is a placeholder until we know the grid's cell sizes
      res                = if (is.na(res)) MAX_RES else res,
      topology           = topology,
      projection         = projection,
      precision          = precision
    ),
    class = 'dggs'
  )
  dgverify(dggs)

  size <- c(area_km = area, spacing_km = spacing, cls_km = cls)
  size <- size[!is.na(size)]
  if (length(size) == 1)
    dggs <- dgsetres(dggs, dg_closest_res(dggs, names(size), size[[1]], resround, show_info, metric))

  dggs
}



#' @name dgsetres
#'
#' @title Set the resolution of a dggs object
#'
#' @description
#'             Set the resolution of a dggs object
#'
#' @param dggs A dggs object from dgconstruct().
#'
#' @param res  Resolution. Must be in the range [0,30]. Larger values represent
#'             finer resolutions. Appropriate resolutions can be found with
#'             dg_closest_res_to_area(), dg_closest_res_to_spacing(), and
#'             dg_closest_res_to_cls(). Default is 9, which corresponds to a
#'             cell area of ~2600 sq km and a cell spacing of ~50 km.
#'             Default: 9.
#'
#' @return     Returns a dggs object which can be passed to other dggridR
#'             functions
#'
#' @examples
#' library(dggridR)
#' dgsetres(dgconstruct(res=20), 10)
#' 
#' @export
dgsetres <- function(dggs, res) {
  dggs[['res']] <- res
  dgverify(dggs)
  dggs
}



#' @name dgverify
#'
#' @title Verify that a dggs object has appropriate values
#'
#' @description
#'             Verify that a dggs object has appropriate values
#'
#' @param dggs The dggs object to be verified
#'
#' @return     The function has no return value. A stop signal is raised if the
#'             object is misspecified
#' @examples
#' library(dggridR)
#' dgverify(dgconstruct(res=20))
#' 
#' @export
dgverify <- function(dggs) {
  fail <- function(...) stop(..., call. = FALSE)
  is_number <- function(x) is.numeric(x) && length(x) == 1 && is.finite(x)
  check_range <- function(field, low, high) {
    if (!is_number(dggs[[field]]) || dggs[[field]] < low || dggs[[field]] > high)
      fail('dggs ', field, ' must be a number in the range [', low, ',', high, ']')
  }
  check_choice <- function(field, value, choices) {
    if (length(value) != 1 || !(value %in% choices))
      fail('Unrecognised dggs ', field, ': must be one of ', paste(choices, collapse = ', '))
  }

  # Objects saved by dggridR < 4 don't have the mixed-aperture fields
  aperture_type <- dggs[['aperture_type']]
  if (is.null(aperture_type)) aperture_type <- 'PURE'

  check_choice('projection', dggs[['projection']], c('ISEA', 'FULLER'))
  check_choice('topology', dggs[['topology']], c('HEXAGON', 'DIAMOND', 'TRIANGLE'))
  check_choice('aperture_type', aperture_type, c('PURE', 'MIXED43'))

  check_range('res', 0, MAX_RES)
  if (dggs[['res']] != round(dggs[['res']]))
    fail('dggs res must be an integer')

  if (aperture_type == 'MIXED43') {
    if (dggs[['topology']] != 'HEXAGON')
      fail("aperture_type 'MIXED43' requires topology 'HEXAGON'")
    # This describes the whole sequence of grids, whichever `res` we're at
    check_range('num_aperture_4_res', 0, MAX_RES)
    if (dggs[['num_aperture_4_res']] != round(dggs[['num_aperture_4_res']]))
      fail('dggs num_aperture_4_res must be an integer')
  } else if (dggs[['topology']] == 'HEXAGON') {
    check_choice('aperture', dggs[['aperture']], c(3, 4, 7))
  } else if (!identical(as.numeric(dggs[['aperture']]), 4)) {
    fail('Unrecognised dggs aperture: ', dggs[['topology']], ' grids must have aperture 4')
  }

  check_range('azimuth_deg', 0, 360)
  check_range('pole_lat_deg', -90, 90)
  check_range('pole_lon_deg', -180, 180)

  invisible(NULL)
}



#' @export
format.dggs <- function(x, ...) {
  mixed <- identical(x[['aperture_type']], 'MIXED43')
  c(
    sprintf(
      '<dggs> %s%s%s, resolution %d',
      x[['projection']], if (mixed) '43' else x[['aperture']], substr(x[['topology']], 1, 1), x[['res']]
    ),
    if (mixed) sprintf('Aperture:    4 up to resolution %d, then 3', x[['num_aperture_4_res']]),
    sprintf(
      'Orientation: pole at %g, %g (lon, lat), azimuth %g',
      x[['pole_lon_deg']], x[['pole_lat_deg']], x[['azimuth_deg']]
    )
  )
}



#' @export
print.dggs <- function(x, ...) {
  writeLines(format(x, ...))
  invisible(x)
}
