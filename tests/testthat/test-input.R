# Input which DGGRID doesn't check, and would crash on or give wrong answers to

test_that("triangle and quad numbers must exist", {
  dggs <- dgconstruct(res = 3)
  # These read past the end of arrays; the last crashed R
  for (index in c(-1, 20, 1e12, 2.5))
    expect_error(dgPROJTRI_to_GEO(dggs, index, 0.5, 0.5), "Triangle numbers")
  for (index in c(-1, 12, 1e12, 2.5)) {
    expect_error(dgQ2DD_to_GEO(dggs, index, 0.5, 0.5), "Quad numbers")
    expect_error(dgQ2DI_to_GEO(dggs, index, 0, 0), "Quad numbers")
  }
})

test_that("points must be on their triangle or quad", {
  for (projection in c("ISEA", "FULLER")) {
    dggs <- dgconstruct(res = 3, projection = projection)
    for (p in list(c(50, 50), c(0.5, 0.9), c(0.1, 0.5), c(0.9, 0.5), c(0.5, -0.1), c(1e300, 0)))
      expect_error(dgPROJTRI_to_GEO(dggs, 3, p[1], p[2]), "outside of triangle")
    for (p in list(c(50, 50), c(-0.6, 0.5), c(1.1, 0.1), c(0.5, -0.1), c(0, 0.9), c(1e300, 0)))
      expect_error(dgQ2DD_to_GEO(dggs, 3, p[1], p[2]), "outside of quad")
    expect_error(dgQ2DD_to_GEO(dggs, 0, 0.1, 0.1), "outside of quad")
    # Their corners are fine
    corners <- dgPROJTRI_to_GEO(dggs, c(3, 3, 3), c(0, 1, 0.5), c(0, 0, sqrt(3) / 2))
    expect_true(all(is.finite(unlist(corners))))
  }
})

test_that("Q2DI coordinates must be those of a cell", {
  # The projection and orientation make no difference
  for (type in Filter(function(type) type$projection == "ISEA" && is.null(type$azimuth_deg), grid_types())) {
    for (res in 0:3) {
      dggs  <- make_grid(type, res)
      cells <- as.data.frame(dgSEQNUM_to_Q2DI(dggs, seq_len(dgmaxcell(dggs))))
      # Try everywhere in, and somewhat beyond, a few of the quads
      last  <- max(cells$i, cells$j) + 2
      try   <- expand.grid(quad = c(0, 1, 7, 11), i = -2:last, j = -2:last)
      if (nrow(try) > 700) try <- try[seq(1, nrow(try), length.out = 700), ]
      works <- vapply(seq_len(nrow(try)), function(k) {
        tryCatch(is.finite(dgQ2DI_to_GEO(dggs, try$quad[k], try$i[k], try$j[k])$lon_deg),
                 error = function(e) FALSE)
      }, logical(1))
      key <- function(x) paste(x$quad, x$i, x$j)
      expect_identical(works, key(try) %in% key(cells), label = describe_grid(dggs))
    }
  }
  dggs <- dgconstruct(res = 3)
  expect_error(dgQ2DI_to_GEO(dggs, 3, 1e30, 0), "has no cell")
  expect_error(dgQ2DI_to_GEO(dggs, 3, 0.5, 0), "has no cell")
})

test_that("arguments can be given by position, as in version 3", {
  dggs <- dgconstruct("ISEA", 3, "HEXAGON", 5)
  expect_equal(dggs$res, 5)
  expect_equal(
    names(formals(dgconstruct))[1:14],
    c("projection", "aperture", "topology", "res", "precision", "area", "spacing", "cls",
      "resround", "metric", "show_info", "azimuth_deg", "pole_lat_deg", "pole_lon_deg")
  )
})

test_that("mixed aperture grids can be made coarser than where the aperture changes", {
  fine   <- dgconstruct(res = 5, aperture_type = "MIXED43", num_aperture_4_res = 3)
  coarse <- dgsetres(fine, 2)
  expect_equal(dgmaxcell(coarse), dgmaxcell(fine, res = 2))
  # Until there, it's an aperture 4 grid
  p <- data.frame(lon = seq(-170, 170, 20), lat = seq(-85, 85, 10))
  expect_equal(dgGEO_to_SEQNUM(coarse, p$lon, p$lat),
               dgGEO_to_SEQNUM(dgconstruct(res = 2, aperture = 4), p$lon, p$lat))
  expect_error(dgconstruct(res = 5, aperture_type = "MIXED43", num_aperture_4_res = 2.5), "integer")
  expect_error(dgconstruct(res = 5, aperture_type = "MIXED43", num_aperture_4_res = 31), "range")
})
