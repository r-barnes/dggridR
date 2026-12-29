library(dggridR)

# ── dgconstruct ───────────────────────────────────────────────────────────────

test_that("dgconstruct returns a named list with expected slots", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  expect_type(dggs, "list")
  expect_true(all(c("pole_lon_deg", "pole_lat_deg", "azimuth_deg", "aperture",
                    "aperture_type", "num_aperture_4_res", "aperture_type", "num_aperture_4_res",
                    "res", "topology", "projection", "precision") %in% names(dggs)))
})

test_that("dgconstruct errors when no sizing param is given", {
  expect_error(dgconstruct(show_info = FALSE))
})

test_that("dgconstruct errors when multiple sizing params are given", {
  expect_error(dgconstruct(res = 5, area = 100, show_info = FALSE))
  expect_error(dgconstruct(res = 5, spacing = 100, show_info = FALSE))
  expect_error(dgconstruct(area = 100, cls = 50, show_info = FALSE))
})

test_that("dgconstruct respects the res parameter", {
  dggs <- dgconstruct(res = 7, show_info = FALSE)
  expect_equal(dggs[["res"]], 7)
})

test_that("dgconstruct with area param selects a resolution", {
  dggs <- dgconstruct(area = 1000, show_info = FALSE)
  expect_true(is.numeric(dggs[["res"]]))
  expect_gte(dggs[["res"]], 0)
  expect_lte(dggs[["res"]], 30)
})

test_that("dgconstruct with spacing param selects a resolution", {
  dggs <- dgconstruct(spacing = 1000, metric = FALSE, resround = "down", show_info = FALSE)
  expect_true(is.numeric(dggs[["res"]]))
  expect_gte(dggs[["res"]], 0)
})

test_that("dgconstruct with cls param selects a resolution", {
  dggs <- dgconstruct(cls = 100, show_info = FALSE)
  expect_true(is.numeric(dggs[["res"]]))
  expect_gte(dggs[["res"]], 0)
})

test_that("dgconstruct stores projection, topology, and aperture", {
  dggs <- dgconstruct(projection = "FULLER", aperture = 4, topology = "HEXAGON",
                      res = 3, show_info = FALSE)
  expect_equal(dggs[["projection"]], "FULLER")
  expect_equal(dggs[["aperture"]], 4)
  expect_equal(dggs[["topology"]], "HEXAGON")
})

test_that("dgconstruct stores custom pole parameters", {
  dggs <- dgconstruct(res = 3, pole_lat_deg = 0, pole_lon_deg = 0,
                      azimuth_deg = 45, show_info = FALSE)
  expect_equal(dggs[["pole_lat_deg"]], 0)
  expect_equal(dggs[["pole_lon_deg"]], 0)
  expect_equal(dggs[["azimuth_deg"]], 45)
})

# ── dgsetres ──────────────────────────────────────────────────────────────────

test_that("dgsetres changes only the resolution", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs2 <- dgsetres(dggs, 8)
  expect_equal(dggs2[["res"]], 8)
  expect_equal(dggs2[["projection"]], dggs[["projection"]])
  expect_equal(dggs2[["topology"]],   dggs[["topology"]])
})

# ── dgverify ──────────────────────────────────────────────────────────────────

test_that("dgverify errors on resolution out of range", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["res"]] <- 31
  expect_error(dgverify(dggs))
  dggs[["res"]] <- -1
  expect_error(dgverify(dggs))
})

test_that("dgverify errors on unrecognised projection", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["projection"]] <- "BOGUS"
  expect_error(dgverify(dggs))
})

test_that("dgverify errors on unrecognised topology", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["topology"]] <- "PENTAGON"
  expect_error(dgverify(dggs))
})

test_that("dgverify errors on unrecognised aperture", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["aperture"]] <- 5
  expect_error(dgverify(dggs))
})

test_that("dgverify errors on out-of-range pole_lat_deg", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["pole_lat_deg"]] <- 91
  expect_error(dgverify(dggs))
})

test_that("dgverify errors on out-of-range pole_lon_deg", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["pole_lon_deg"]] <- 181
  expect_error(dgverify(dggs))
})

test_that("dgverify errors on non-integer resolution", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  dggs[["res"]] <- 5.5
  expect_error(dgverify(dggs))
})

# ── dggetres ──────────────────────────────────────────────────────────────────

test_that("dggetres returns a data frame with expected columns", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  ret <- dggetres(dggs)
  expect_s3_class(ret, "data.frame")
  expect_true(all(c("res", "cells", "area_km", "spacing_km", "cls_km") %in% colnames(ret)))
})

test_that("dggetres has 31 rows (resolutions 0..30)", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  ret <- dggetres(dggs)
  expect_equal(nrow(ret), 31)
})

test_that("dggetres area_km is strictly decreasing with resolution", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  ret <- dggetres(dggs)
  expect_true(all(diff(ret$area_km) < 0))
})

test_that("dggetres cells is strictly increasing with resolution", {
  dggs <- dgconstruct(res = 5, show_info = FALSE)
  ret <- dggetres(dggs)
  expect_true(all(diff(ret$cells) > 0))
})

# ── dgmaxcell ─────────────────────────────────────────────────────────────────

test_that("dgmaxcell returns known cell counts for ISEA3H", {
  # Regression values from the README table
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  expect_equal(dgmaxcell(dggs), 32)

  dggs <- dgconstruct(res = 2, show_info = FALSE)
  expect_equal(dgmaxcell(dggs), 92)

  dggs <- dgconstruct(res = 5, show_info = FALSE)
  expect_equal(dgmaxcell(dggs), 2432)
})

test_that("dgmaxcell accepts an explicit res override", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  expect_equal(dgmaxcell(dggs, res = 2), 92)
  expect_equal(dgmaxcell(dggs, res = 5), 2432)
})

# ── dg_closest_res_* ──────────────────────────────────────────────────────────

test_that("dg_closest_res_to_area returns a valid resolution", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  res <- dg_closest_res_to_area(dggs, area = 1000, show_info = FALSE)
  expect_gte(res, 0)
  expect_lte(res, 30)
})

test_that("dg_closest_res_to_spacing returns a valid resolution", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  res <- dg_closest_res_to_spacing(dggs, spacing = 500, show_info = FALSE)
  expect_gte(res, 0)
  expect_lte(res, 30)
})

test_that("dg_closest_res_to_cls returns a valid resolution", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  res <- dg_closest_res_to_cls(dggs, cls = 200, show_info = FALSE)
  expect_gte(res, 0)
  expect_lte(res, 30)
})

test_that("dg_closest_res resround='up' selects coarser resolution than 'down'", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  res_down <- dg_closest_res_to_area(dggs, area = 1000, round = "down",    show_info = FALSE)
  res_up   <- dg_closest_res_to_area(dggs, area = 1000, round = "up",      show_info = FALSE)
  # 'up' means cells larger than target → lower resolution number
  expect_lte(res_up, res_down)
})

test_that("dg_closest_res errors on unrecognised round direction", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  expect_error(dg_closest_res(dggs, "area_km", 1000, round = "sideways", show_info = FALSE))
})

test_that("dg_closest_res errors on unrecognised column", {
  dggs <- dgconstruct(res = 1, show_info = FALSE)
  expect_error(dg_closest_res(dggs, "bogus_col", 1000, show_info = FALSE))
})

test_that("dginfo prints output without error", {
  dggs <- dgconstruct(res = 3, show_info = FALSE)
  expect_output(dginfo(dggs))
})

test_that("dg_closest_res reports what it chose, in the units asked for", {
  dggs  <- dgconstruct(res = 1)
  stats <- dggetres(dggs)
  chosen <- function(metric) {
    text <- capture.output(res <- dg_closest_res(dggs, "area_km", 1000, metric = metric))
    expect_match(text, paste0("Resolution: ", res, ","), fixed = TRUE)
    area <- as.numeric(sub(".*Area \\([a-z]+\\^2\\): ([0-9.e+]+),.*", "\\1", text))
    list(res = res, area = area, text = text)
  }
  km <- chosen(TRUE)
  mi <- chosen(FALSE)
  expect_match(km$text, "Area (km^2)", fixed = TRUE)
  expect_match(mi$text, "Area (mi^2)", fixed = TRUE)
  expect_equal(km$area, stats$area_km[km$res + 1], tolerance = 1e-13)
  expect_equal(mi$area, stats$area_km[mi$res + 1] / 1.609344^2, tolerance = 1e-5)
})

test_that("dg_closest_res chooses the resolution nearest to a size, on the side asked for", {
  dggs  <- dgconstruct(res = 1)
  stats <- dggetres(dggs)
  for (col in c("area_km", "spacing_km", "cls_km")) {
    for (metric in c(TRUE, FALSE)) {
      sizes <- stats[[col]]
      if (!metric) sizes <- sizes / 1.609344^(if (col == "area_km") 2 else 1)
      closest <- function(size, round)
        dg_closest_res(dggs, col, size, round = round, show_info = FALSE, metric = metric)
      # Sizes between those of resolutions 7 and 8, whose places in the table are 8 and 9
      for (weight in c(0.1, 0.9)) {
        size <- weight * sizes[8] + (1 - weight) * sizes[9]
        expect_equal(closest(size, "up"), 7)
        expect_equal(closest(size, "down"), 8)
        expect_equal(closest(size, "nearest"), if (weight > 0.5) 7 else 8)
      }
    }
  }
})

test_that("RANDOM orientations are uniform over the sphere", {
  set.seed(6)
  grids <- lapply(1:2000, function(i) dgconstruct(res = 1, orient = "RANDOM"))
  value <- function(name) vapply(grids, function(g) g[[name]], 0)
  # Equal areas of a sphere have equal ranges of height, not of latitude
  expect_gt(ks.test(sin(value("pole_lat_deg") * pi / 180), "punif", -1, 1)$p.value, 0.001)
  expect_gt(ks.test(value("pole_lon_deg"), "punif", -180, 180)$p.value, 0.001)
  expect_gt(ks.test(value("azimuth_deg"), "punif", 0, 360)$p.value, 0.001)
})
