# `relation` is one of "neighbor", "child", or "parent"
dg_relatives <- function(dggs, cells, relation) {
  result <- list2DF(cpp_relatives(dggs, cells, relation))
  names(result) <- c('seqnum', relation)
  result
}



#' @name dgneighbors
#'
#' @title           Return neighboring cell IDs for each input cell
#'
#' @description     For each cell ID in \code{cells}, returns the IDs of all
#'                  adjacent cells. Triangle grids are not supported.
#'
#' @param dggs      A dggs object from \code{\link{dgconstruct}()}
#' @param cells     Integer vector of cell sequence numbers (SEQNUM)
#'
#' @return A data frame with columns \code{seqnum} (the input cell) and
#'         \code{neighbor} (each adjacent cell ID).
#'
#' @examples
#' library(dggridR)
#' dgneighbors(dgconstruct(res=3), c(1, 2, 3))
#'
#' @export
dgneighbors <- function(dggs, cells) {
  dgverify(dggs)
  if (dggs[['topology']] == 'TRIANGLE')
    stop('dgneighbors() is not supported for TRIANGLE grids', call. = FALSE)
  dg_relatives(dggs, cells, 'neighbor')
}



#' @name dgchildren
#'
#' @title           Return immediate child cell IDs for each input cell
#'
#' @description     For each cell ID in \code{cells} at the current grid
#'                  resolution, returns the IDs of its child cells at resolution
#'                  \code{dggs\$res + 1}. Only hexagonal grids are supported.
#'
#' @param dggs      A dggs object from \code{\link{dgconstruct}()}.
#'                  The child cells will be at \code{dggs\$res + 1}.
#' @param cells     Integer vector of cell sequence numbers (SEQNUM)
#'
#' @return A data frame with columns \code{seqnum} (the input cell) and
#'         \code{child} (each child cell ID at resolution + 1).
#'
#' @examples
#' library(dggridR)
#' dgchildren(dgconstruct(res=3), c(1, 2))
#'
#' @export
dgchildren <- function(dggs, cells) {
  dgverify(dggs)
  if (dggs[['topology']] != 'HEXAGON')
    stop('dgchildren() is only supported for HEXAGON grids', call. = FALSE)
  if (dggs[['res']] >= MAX_RES)
    stop('Cells at the finest resolution have no children', call. = FALSE)
  dg_relatives(dggs, cells, 'child')
}



#' @name dgparent
#'
#' @title           Return parent cell ID for each input cell
#'
#' @description     For each cell ID in \code{cells} at the current grid
#'                  resolution, returns the ID of its parent cell at resolution
#'                  \code{dggs\$res - 1}. Only hexagonal grids are supported.
#'
#' @param dggs      A dggs object from \code{\link{dgconstruct}()}.
#'                  The parent cells will be at \code{dggs\$res - 1}.
#' @param cells     Integer vector of cell sequence numbers (SEQNUM)
#'
#' @return A data frame with columns \code{seqnum} (the input cell) and
#'         \code{parent} (the parent cell ID at resolution - 1).
#'
#' @examples
#' library(dggridR)
#' dgparent(dgconstruct(res=4), c(1, 2))
#'
#' @export
dgparent <- function(dggs, cells) {
  dgverify(dggs)
  if (dggs[['topology']] != 'HEXAGON')
    stop('dgparent() is only supported for HEXAGON grids', call. = FALSE)
  if (dggs[['res']] < 1)
    stop('dgparent() requires res >= 1 (no parent exists at res 0)', call. = FALSE)
  dg_relatives(dggs, cells, 'parent')
}
