# Binning points, compared with counting them one by one

points <- function() {
  set.seed(1)
  p <- random_points(500)
  p$value <- rnorm(500, mean = 10)
  p
}

test_that("dgbin_points counts, averages, and adds up the points of each cell", {
  dggs   <- dgconstruct(res = 3)
  p      <- points()
  cell   <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
  binned <- dgbin_points(dggs, p$lon, p$lat, p$value, output_count = TRUE, output_total = TRUE)
  expect_named(binned, c("seqnum", "count", "mean", "total"))
  expect_equal(binned$seqnum, sort(unique(cell)))
  for (i in seq_len(nrow(binned))) {
    inside <- p$value[cell == binned$seqnum[i]]
    expect_equal(binned$count[i], length(inside))
    expect_equal(binned$mean[i], mean(inside))
    expect_equal(binned$total[i], sum(inside))
  }
})

test_that("dgbin_points returns what's asked for", {
  dggs <- dgconstruct(res = 3)
  p    <- points()
  expect_named(dgbin_points(dggs, p$lon, p$lat), c("seqnum", "count"))
  expect_named(dgbin_points(dggs, p$lon, p$lat, p$value), c("seqnum", "mean"))
  expect_error(dgbin_points(dggs, p$lon, p$lat, 1:3), "same length")
  expect_error(dgbin_points(dggs, p$lon, p$lat, output_count = FALSE), "At least one")
})

test_that("dgpoints_to_cells counts the points inside of each cell", {
  dggs  <- dgconstruct(res = 3)
  p     <- points()
  cell  <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
  cells <- dgpoints_to_cells(dggs, p$lon, p$lat, return_count = TRUE)
  expect_setequal(cells$seqnum, cell)
  expect_equal(cells$count, vapply(cells$seqnum, function(id) sum(cell == id), 0))
  expect_equal(cells$seqnum, dgcellstogrid(dggs, unique(cell))$seqnum)
  expect_false("count" %in% names(dgpoints_to_cells(dggs, p$lon, p$lat)))
})

test_that("dgpoints_to_cells can save counts", {
  dggs <- dgconstruct(res = 3)
  p    <- points()
  file <- tempfile(fileext = ".shp")
  expect_equal(dgpoints_to_cells(dggs, p$lon, p$lat, return_count = TRUE, savegrid = file), file)
  saved <- sf::st_read(file, quiet = TRUE)
  cells <- dgpoints_to_cells(dggs, p$lon, p$lat, return_count = TRUE)
  expect_equal(saved$seqnum, cells$seqnum)
  expect_equal(saved$count, cells$count)

  long <- dgpoints_to_cells(dggs, p$lon, p$lat, return_count = TRUE, return_sf = FALSE)
  expect_equal(long$count, cells$count[match(long$seqnum, cells$seqnum)])
})
