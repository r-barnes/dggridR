# Finding the cells in a region, compared with trying every cell on Earth

# A longitude/latitude rectangle, with enough points along the parallels that it
# makes no difference that sf joins them by great circles
rectangle <- function(xmin, ymin, xmax, ymax) {
  x <- seq(xmin, xmax, length.out = max(2, ceiling((xmax - xmin) / 0.05)))
  sf::st_sfc(sf::st_polygon(list(rbind(cbind(x, ymin), cbind(rev(x), ymax), c(xmin, ymin)))), crs = 4326)
}

cells_meeting <- function(earth, region)
  earth$seqnum[lengths(sf::st_intersects(earth, region)) > 0]

test_that("rectangles don't miss cells whose corner reaches across them", {
  set.seed(7)
  for (type in list(list(), list(topology = "TRIANGLE"), list(topology = "DIAMOND"))) {
    dggs  <- do.call(dgconstruct, c(type, list(res = if (length(type)) 4 else 5)))
    earth <- dgearthgrid(dggs)
    for (i in 1:20) {
      x      <- runif(1, -170, 160)
      y      <- runif(1, -75, 75)
      # Strips along a parallel or a meridian, much thinner than a cell
      size   <- if (i %% 2) c(8, 0.02) else c(0.02, 8)
      strip  <- rectangle(x, y, x + size[1], y + size[2])
      wanted <- cells_meeting(earth, strip)
      found  <- dgrectgrid(dggs, y, x, y + size[2], x + size[1])$seqnum
      expect_setequal(intersect(found, wanted), wanted)
      # However finely it's sampled
      expect_setequal(dgrectgrid(dggs, y, x, y + size[2], x + size[1], cellsize = 0.2)$seqnum, found)
      # Edges aren't quite the great circles that sf draws, so there may be cells
      # which only meet the strip according to DGGRID
      p <- expand.grid(lon = x + size[1] * (0:200) / 200, lat = y + size[2] * (0:200) / 200)
      expect_true(all(setdiff(found, wanted) %in% dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum))
    }
  }
})

test_that("a rectangle which only touches the tip of a cell finds it", {
  for (topology in c("HEXAGON", "TRIANGLE", "DIAMOND")) {
    dggs <- dgconstruct(res = 4, topology = topology)
    v    <- dgcellstogrid(dggs, 1:200, return_sf = FALSE)
    for (id in seq(1, 200, 9)) {
      ring <- v[v$seqnum == id, ]
      if (max(ring$y) > 80 || diff(range(ring$x)) > 90) next
      tip  <- ring[which.max(ring$y), ]
      # A strip just below the northernmost vertex, so without any vertex inside
      strip <- dgrectgrid(dggs, tip$y - 2e-4, tip$x - 3, tip$y - 1e-4, tip$x + 3)
      expect_true(id %in% strip$seqnum, label = paste(topology, id))
    }
  }
})

test_that("a finer cellsize doesn't find fewer cells", {
  dggs   <- dgconstruct(res = 7)
  region <- sf::st_sfc(
    sf::st_polygon(list(cbind(c(0, 30, 0, 0), c(0, 0, 30, 0)))),
    sf::st_linestring(rbind(c(50, 10), c(80, 11))),
    crs = 4326
  )
  wanted <- cells_meeting(dgearthgrid(dggs), region)
  expect_setequal(dgshptogrid(dggs, region)$seqnum, wanted)
  for (cellsize in c(0.4, 0.1))
    expect_setequal(dgshptogrid(dggs, region, cellsize = cellsize)$seqnum, wanted)
})

test_that("features that are much larger than cells are found whole", {
  # Their boxes are split, without the parts that they aren't in
  line   <- function(...) sf::st_linestring(rbind(...))
  ring   <- function(...) sf::st_polygon(list(rbind(...)))
  region <- list(
    diagonal = line(c(-120, 20), c(-60, 50), c(10, -60)),
    dateline = line(c(150, -10), c(-150, 30)),
    polar    = line(c(20, 70), c(-160, 70)),
    cap      = ring(c(0, 60), c(90, 60), c(180, 60), c(-90, 60), c(0, 60)),
    hollow   = sf::st_polygon(list(
      cbind(c(-60, 60, 60, -60, -60), c(-50, -50, 50, 50, -50)),
      cbind(c(-59, -59, 59, 59, -59), c(-49, 49, 49, -49, -49))
    ))
  )
  dggs  <- dgconstruct(res = 7)
  earth <- dgearthgrid(dggs)
  for (name in names(region)) {
    feature <- sf::st_sfc(region[[name]], crs = 4326)
    expect_setequal(dgshptogrid(dggs, feature)$seqnum, cells_meeting(earth, feature))
  }
  all <- sf::st_sfc(region, crs = 4326)
  expect_setequal(dgshptogrid(dggs, all)$seqnum, cells_meeting(earth, all))
})

test_that("edges which bulge into a rectangle are noticed", {
  # At their middle, great circles between these are 1.7 degrees nearer to the pole
  edge  <- function(lat) list(x = c(-20, 20), y = c(lat, lat), seqnum = c(1, 1))
  meets <- function(v, ...) length(dg_cells_meeting_box(v, ...)) == 1
  # They cross the near side of these rectangles twice, and no other
  expect_true(meets(edge(50), -15, 51, 15, 60))
  expect_false(meets(edge(50), -15, 52, 15, 60))
  expect_true(meets(edge(-50), -15, -60, 15, -51))
  expect_false(meets(edge(-50), -15, -60, 15, -52))
  # And only between their ends
  expect_false(meets(edge(50), 21, 40, 30, 60))
})

test_that("boxes aren't thought empty for being wide", {
  # The furthest place from the center of this box isn't one of its corners
  box  <- data.frame(xmin = -170, ymin = -40, xmax = 170, ymax = 60, feature = 1)
  line <- sf::st_sfc(sf::st_linestring(rbind(c(165, -11), c(169, -9))), crs = 4326)
  expect_true(dg_box_has_feature(s2::as_s2_geography(line), box))
})
