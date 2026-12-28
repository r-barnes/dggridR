# Bugs found in earlier versions

test_that("diamond grids put points in the right cell", {
  # Diamonds were built with the hexagon metric, giving up to 7% of points an
  # invalid cell ID or one far away
  set.seed(1)
  p    <- random_points(20000)
  dggs <- dgconstruct(topology = "DIAMOND", aperture = 4, res = 1)
  ids  <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
  expect_setequal(ids, 1:40)
  # What DGGRID 9.41's own command-line program gives
  expect_equal(
    dgGEO_to_SEQNUM(dggs, c(-84.41688, -46.03540, 26.22721), c(-35.36580, -50.39227, -45.17570))$seqnum,
    c(24, 26, 29)
  )
})

test_that("PLANE coordinates are on the unfolded icosahedron", {
  # Out of bounds reads in DGGRID made them NaN, infinite, or arbitrary
  set.seed(1)
  p     <- random_points(2000)
  plane <- dgGEO_to_PLANE(dgconstruct(res = 5), p$lon, p$lat)
  expect_true(all(plane$px >= 0 & plane$px <= 5.5))
  expect_true(all(plane$py >= 0 & plane$py <= 3 * sqrt(3) / 2 + 1e-9))
})

test_that("missing coordinates give missing cells", {
  # These used to give a cell ID of 1.5e19
  dggs  <- dgconstruct(res = 5)
  cells <- dgGEO_to_SEQNUM(dggs, c(0, NA, 0, NaN, Inf), c(0, 0, NA, 0, 0))$seqnum
  expect_equal(is.na(cells), c(FALSE, TRUE, TRUE, TRUE, TRUE))

  binned <- dgbin_points(dggs, c(0, 0, NA), c(0, 0, 0), values = c(1, 3, 100))
  expect_equal(binned$mean, 2)
  expect_equal(nrow(dgpoints_to_cells(dggs, c(0, NA), c(0, 0))), 1)
})

test_that("invalid input is an error", {
  dggs <- dgconstruct(res = 5)
  # Read past the end of the shorter vector
  expect_error(dgGEO_to_SEQNUM(dggs, c(1, 2, 3), 1), "same length")
  # Swapped latitude and longitude went unnoticed
  expect_error(dgGEO_to_SEQNUM(dggs, 45, 140), "swapped")
  # Gave NaN, or cells which don't exist
  expect_error(dgSEQNUM_to_GEO(dggs, 0), "Cell IDs")
  expect_error(dgSEQNUM_to_GEO(dggs, dgmaxcell(dggs) + 1), "Cell IDs")
  expect_error(dgSEQNUM_to_GEO(dggs, 1.5), "Cell IDs")
  expect_error(dgcellstogrid(dggs, c(1, NA)), "Cell IDs")
  expect_error(dgconstruct(res = 2.5), "integer")
  expect_error(dgconstruct(topology = "DIAMOND", aperture = 3, res = 2), "aperture 4")
})

test_that("cells are labelled with their own IDs", {
  # Development versions labelled these 1, 2, 3 and wrote out of bounds
  cells <- c(1, 500000, 3)
  dggs  <- dgconstruct(res = 12)
  expect_setequal(dgcellstogrid(dggs, cells)$seqnum, cells)
})

test_that("areas in square miles are converted as areas", {
  stats <- dggetres(dgconstruct(res = 1))
  res   <- dgconstruct(area = 1000, metric = FALSE, show_info = FALSE)$res
  expect_equal(res, which.min(abs(stats$area_km * 0.621371^2 - 1000)) - 1)
})

test_that("rounding towards a resolution which doesn't exist is an error", {
  dggs <- dgconstruct(res = 1)
  expect_error(dg_closest_res_to_area(dggs, 1e12, round = "up"), "No resolution")
})

test_that("mixed aperture grids count their cells correctly", {
  dggs <- dgconstruct(res = 5, aperture_type = "MIXED43", num_aperture_4_res = 2)
  expect_equal(dgmaxcell(dggs), 4322)
  expect_equal(nrow(dgearthgrid(dggs)), 4322)
})

test_that("cell counts don't overflow", {
  stats <- dggetres(dgconstruct(res = 1, aperture = 7))
  expect_true(all(diff(stats$cells) > 0))
  expect_true(all(diff(stats$area_km) < 0))
  # But we can't number so many cells
  expect_error(dgGEO_to_SEQNUM(dgconstruct(res = 28, aperture = 4), 0, 0), "too many cells")
})

box <- function(xmin, ymin, xmax, ymax) {
  sf::st_as_sfc(sf::st_bbox(c(xmin = xmin, ymin = ymin, xmax = xmax, ymax = ymax), crs = 4326))
}

test_that("regions don't miss cells, however fine the grid", {
  # The fixed cellsize used to skip most cells of fine grids (#61, #77)
  for (type in list(list(), list(topology = "TRIANGLE"), list(topology = "DIAMOND"))) {
    dggs  <- do.call(dgconstruct, c(type, list(res = if (length(type)) 9 else 11)))
    cells <- dgrectgrid(dggs, minlat = 50, minlon = 10, maxlat = 51, maxlon = 11.5)
    # Random points find the cells independently of the lattice
    set.seed(5)
    ids <- dgGEO_to_SEQNUM(dggs, runif(200000, 10, 11.5), runif(200000, 50, 51))$seqnum
    expect_length(setdiff(ids, cells$seqnum), 0)
  }
})

test_that("a cellsize which would miss cells gives a warning", {
  dggs <- dgconstruct(res = 14)
  expect_warning(dgrectgrid(dggs, 50, 10, 50.2, 10.2, cellsize = 0.1), "too coarse")
})

test_that("rectangles may cross the antimeridian", {
  dggs    <- dgconstruct(res = 7)
  cells   <- dgrectgrid(dggs, minlat = -5, minlon = 175, maxlat = 5, maxlon = -175)
  centers <- dgSEQNUM_to_GEO(dggs, cells$seqnum)
  expect_true(all(abs(centers$lon_deg) > 173))
  expect_true(any(centers$lon_deg > 0) && any(centers$lon_deg < 0))
})

test_that("dgshptogrid returns the cells that intersect the features", {
  # It used to return those that intersect their bounding box
  triangle <- sf::st_sfc(sf::st_polygon(list(cbind(c(0, 10, 0, 0), c(0, 0, 10, 0)))), crs = 4326)
  dggs     <- dgconstruct(res = 9)
  found    <- dgshptogrid(dggs, triangle)
  in_box   <- dgrectgrid(dggs, 0, 0, 10, 10)
  expected <- in_box[lengths(sf::st_intersects(in_box, triangle)) > 0, ]
  expect_setequal(found$seqnum, expected$seqnum)
  expect_lt(nrow(found), 0.6 * nrow(in_box))
})

test_that("dgshptogrid understands other coordinate systems", {
  dggs   <- dgconstruct(res = 9)
  region <- box(10, 50, 12, 51)
  expect_setequal(dgshptogrid(dggs, sf::st_transform(region, 3857))$seqnum,
                  dgshptogrid(dggs, region)$seqnum)
})
