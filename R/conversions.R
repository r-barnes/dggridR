# Components of each coordinate system, in the order used by the C++ code
COORDS <- list(
  GEO     = c('lon_deg', 'lat_deg'),
  PROJTRI = c('tnum', 'tx', 'ty'),
  Q2DD    = c('quad', 'qx', 'qy'),
  Q2DI    = c('quad', 'i', 'j'),
  SEQNUM  = c('seqnum'),
  PLANE   = c('px', 'py')
)

dg_convert <- function(dggs, from, to, ...) {
  dgverify(dggs)
  result <- cpp_convert(dggs, from, to, list(...))
  names(result) <- COORDS[[to]]
  result
}



#' @name dg_conversions
#'
#' @title Convert between coordinate systems
#'
#' @description
#' \code{dgX_to_Y(dggs, ...)} converts positions from coordinate system \code{X}
#' to \code{Y}. The functions you most likely want are
#' \code{dgGEO_to_SEQNUM()}, which finds the cells containing some points, and
#' \code{dgSEQNUM_to_GEO()}, which finds the centers of some cells.
#'
#' The coordinate systems are:
#' \describe{
#'   \item{GEO}{Longitude and latitude, in degrees.}
#'   \item{SEQNUM}{Cell ID: whole numbers from 1 to \code{\link{dgmaxcell}(dggs)}.
#'     Converting to SEQNUM and back moves a point to the center of its cell.}
#'   \item{Q2DI}{Cell address: a quad (one of 12 regions of the globe) and the
#'     cell's integer coordinates \code{i} and \code{j} on it.}
#'   \item{Q2DD}{A quad and real-valued coordinates on it.}
#'   \item{PROJTRI}{A triangular face of the icosahedron and real-valued
#'     coordinates on it.}
#'   \item{PLANE}{Position on the unfolded icosahedron. Output only.}
#' }
#'
#' @param dggs       A dggs object from \code{\link{dgconstruct}()}.
#' @param in_lon_deg,in_lat_deg Vectors of longitudes and latitudes, in degrees.
#'                   Mind the order!
#' @param in_seqnum  Vector of cell IDs.
#' @param in_quad    Vector of quad numbers.
#' @param in_i,in_j  Vectors of cell coordinates on the quad.
#' @param in_qx,in_qy Vectors of coordinates on the quad.
#' @param in_tnum    Vector of triangle numbers.
#' @param in_tx,in_ty Vectors of coordinates on the triangle.
#'
#' @return A list of vectors, one for each component of the output coordinates:
#'   \code{lon_deg} and \code{lat_deg}; \code{seqnum}; \code{quad}, \code{i}, and
#'   \code{j}; \code{quad}, \code{qx}, and \code{qy}; \code{tnum}, \code{tx}, and
#'   \code{ty}; or \code{px} and \code{py}. Positions with missing inputs have
#'   missing outputs.
#'
#' @examples
#' library(dggridR)
#' data(dgquakes)
#' dggs  <- dgconstruct(res = 5)
#' cells <- dgGEO_to_SEQNUM(dggs, dgquakes$lon, dgquakes$lat)$seqnum
#' head(cells)
#'
#' centers <- dgSEQNUM_to_GEO(dggs, cells)
#' head(centers$lon_deg)
NULL

#' @rdname dg_conversions
#' @export
dgGEO_to_GEO <- function(dggs, in_lon_deg, in_lat_deg) dg_convert(dggs, 'GEO', 'GEO', in_lon_deg, in_lat_deg)

#' @rdname dg_conversions
#' @export
dgGEO_to_PROJTRI <- function(dggs, in_lon_deg, in_lat_deg) dg_convert(dggs, 'GEO', 'PROJTRI', in_lon_deg, in_lat_deg)

#' @rdname dg_conversions
#' @export
dgGEO_to_Q2DD <- function(dggs, in_lon_deg, in_lat_deg) dg_convert(dggs, 'GEO', 'Q2DD', in_lon_deg, in_lat_deg)

#' @rdname dg_conversions
#' @export
dgGEO_to_Q2DI <- function(dggs, in_lon_deg, in_lat_deg) dg_convert(dggs, 'GEO', 'Q2DI', in_lon_deg, in_lat_deg)

#' @rdname dg_conversions
#' @export
dgGEO_to_SEQNUM <- function(dggs, in_lon_deg, in_lat_deg) dg_convert(dggs, 'GEO', 'SEQNUM', in_lon_deg, in_lat_deg)

#' @rdname dg_conversions
#' @export
dgGEO_to_PLANE <- function(dggs, in_lon_deg, in_lat_deg) dg_convert(dggs, 'GEO', 'PLANE', in_lon_deg, in_lat_deg)

#' @rdname dg_conversions
#' @export
dgPROJTRI_to_GEO <- function(dggs, in_tnum, in_tx, in_ty) dg_convert(dggs, 'PROJTRI', 'GEO', in_tnum, in_tx, in_ty)

#' @rdname dg_conversions
#' @export
dgPROJTRI_to_PROJTRI <- function(dggs, in_tnum, in_tx, in_ty) dg_convert(dggs, 'PROJTRI', 'PROJTRI', in_tnum, in_tx, in_ty)

#' @rdname dg_conversions
#' @export
dgPROJTRI_to_Q2DD <- function(dggs, in_tnum, in_tx, in_ty) dg_convert(dggs, 'PROJTRI', 'Q2DD', in_tnum, in_tx, in_ty)

#' @rdname dg_conversions
#' @export
dgPROJTRI_to_Q2DI <- function(dggs, in_tnum, in_tx, in_ty) dg_convert(dggs, 'PROJTRI', 'Q2DI', in_tnum, in_tx, in_ty)

#' @rdname dg_conversions
#' @export
dgPROJTRI_to_SEQNUM <- function(dggs, in_tnum, in_tx, in_ty) dg_convert(dggs, 'PROJTRI', 'SEQNUM', in_tnum, in_tx, in_ty)

#' @rdname dg_conversions
#' @export
dgPROJTRI_to_PLANE <- function(dggs, in_tnum, in_tx, in_ty) dg_convert(dggs, 'PROJTRI', 'PLANE', in_tnum, in_tx, in_ty)

#' @rdname dg_conversions
#' @export
dgQ2DD_to_GEO <- function(dggs, in_quad, in_qx, in_qy) dg_convert(dggs, 'Q2DD', 'GEO', in_quad, in_qx, in_qy)

#' @rdname dg_conversions
#' @export
dgQ2DD_to_PROJTRI <- function(dggs, in_quad, in_qx, in_qy) dg_convert(dggs, 'Q2DD', 'PROJTRI', in_quad, in_qx, in_qy)

#' @rdname dg_conversions
#' @export
dgQ2DD_to_Q2DD <- function(dggs, in_quad, in_qx, in_qy) dg_convert(dggs, 'Q2DD', 'Q2DD', in_quad, in_qx, in_qy)

#' @rdname dg_conversions
#' @export
dgQ2DD_to_Q2DI <- function(dggs, in_quad, in_qx, in_qy) dg_convert(dggs, 'Q2DD', 'Q2DI', in_quad, in_qx, in_qy)

#' @rdname dg_conversions
#' @export
dgQ2DD_to_SEQNUM <- function(dggs, in_quad, in_qx, in_qy) dg_convert(dggs, 'Q2DD', 'SEQNUM', in_quad, in_qx, in_qy)

#' @rdname dg_conversions
#' @export
dgQ2DD_to_PLANE <- function(dggs, in_quad, in_qx, in_qy) dg_convert(dggs, 'Q2DD', 'PLANE', in_quad, in_qx, in_qy)

#' @rdname dg_conversions
#' @export
dgQ2DI_to_GEO <- function(dggs, in_quad, in_i, in_j) dg_convert(dggs, 'Q2DI', 'GEO', in_quad, in_i, in_j)

#' @rdname dg_conversions
#' @export
dgQ2DI_to_PROJTRI <- function(dggs, in_quad, in_i, in_j) dg_convert(dggs, 'Q2DI', 'PROJTRI', in_quad, in_i, in_j)

#' @rdname dg_conversions
#' @export
dgQ2DI_to_Q2DD <- function(dggs, in_quad, in_i, in_j) dg_convert(dggs, 'Q2DI', 'Q2DD', in_quad, in_i, in_j)

#' @rdname dg_conversions
#' @export
dgQ2DI_to_Q2DI <- function(dggs, in_quad, in_i, in_j) dg_convert(dggs, 'Q2DI', 'Q2DI', in_quad, in_i, in_j)

#' @rdname dg_conversions
#' @export
dgQ2DI_to_SEQNUM <- function(dggs, in_quad, in_i, in_j) dg_convert(dggs, 'Q2DI', 'SEQNUM', in_quad, in_i, in_j)

#' @rdname dg_conversions
#' @export
dgQ2DI_to_PLANE <- function(dggs, in_quad, in_i, in_j) dg_convert(dggs, 'Q2DI', 'PLANE', in_quad, in_i, in_j)

#' @rdname dg_conversions
#' @export
dgSEQNUM_to_GEO <- function(dggs, in_seqnum) dg_convert(dggs, 'SEQNUM', 'GEO', in_seqnum)

#' @rdname dg_conversions
#' @export
dgSEQNUM_to_PROJTRI <- function(dggs, in_seqnum) dg_convert(dggs, 'SEQNUM', 'PROJTRI', in_seqnum)

#' @rdname dg_conversions
#' @export
dgSEQNUM_to_Q2DD <- function(dggs, in_seqnum) dg_convert(dggs, 'SEQNUM', 'Q2DD', in_seqnum)

#' @rdname dg_conversions
#' @export
dgSEQNUM_to_Q2DI <- function(dggs, in_seqnum) dg_convert(dggs, 'SEQNUM', 'Q2DI', in_seqnum)

#' @rdname dg_conversions
#' @export
dgSEQNUM_to_SEQNUM <- function(dggs, in_seqnum) dg_convert(dggs, 'SEQNUM', 'SEQNUM', in_seqnum)

#' @rdname dg_conversions
#' @export
dgSEQNUM_to_PLANE <- function(dggs, in_seqnum) dg_convert(dggs, 'SEQNUM', 'PLANE', in_seqnum)
