# Properties which must hold of *any* correct discrete global grid. These test the
# results against geometry rather than against previously recorded output, so they
# can catch bugs that DGGRID or our use of it has always had.

for_each_grid <- function(resolutions, check) {
  for (type in grid_types()) {
    for (res in resolutions) {
      dggs <- make_grid(type, res)
      check(dggs, describe_grid(dggs))
    }
  }
}

test_that("cell IDs survive a round trip through the cell's centre", {
  for_each_grid(1:3, function(dggs, label) {
    ids     <- seq_len(dgmaxcell(dggs))
    centers <- dgSEQNUM_to_GEO(dggs, ids)
    expect_equal(dgGEO_to_SEQNUM(dggs, centers$lon_deg, centers$lat_deg)$seqnum, ids, label = label)
  })
})

test_that("cells tile the sphere: their areas sum to its area", {
  for_each_grid(1:3, function(dggs, label) {
    areas <- cell_areas(dggs, cell_vertices(dggs))
    expect_length(areas, dgmaxcell(dggs))
    # Which also requires all of them to be drawn counter-clockwise
    expect_true(all(areas > 0), label = label)
    expect_equal(sum(areas), 1, tolerance = 1e-9, label = label)
  })
})

test_that("cells tile the sphere: they meet edge to edge", {
  for_each_grid(1:3, function(dggs, label) {
    v     <- cell_vertices(dggs)
    sides <- tabulate(v$seqnum)

    # Euler's formula: V - E + F = 2, each edge being shared by two cells
    expect_equal(max(v$vertex) - nrow(v) / 2 + dgmaxcell(dggs), 2, label = label)

    if (dggs$topology == "HEXAGON") {
      expect_equal(sum(sides == 5), 12, label = label)
      expect_true(all(sides %in% 5:6), label = label)
      expect_true(all(tabulate(v$vertex) == 3), label = label)
    } else {
      expect_true(all(sides == c(TRIANGLE = 3, DIAMOND = 4)[[dggs$topology]]), label = label)
    }
  })
})

test_that("points are put in a cell which is next to them", {
  set.seed(1)
  p <- random_points(5000)
  for_each_grid(c(1, 4, 9), function(dggs, label) {
    ids <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
    expect_true(all(ids >= 1 & ids <= dgmaxcell(dggs)), label = label)
    centers  <- dgSEQNUM_to_GEO(dggs, ids)
    distance <- angle_between(to_xyz(p$lon, p$lat), to_xyz(centers$lon_deg, centers$lat_deg))
    # A cell's width is about the square root of its area
    expect_lt(max(distance / sqrt(4 * pi / dgmaxcell(dggs))), 1.5, label = label)
  })
})

test_that("points are put in a cell which is next to them, however fine the grid", {
  set.seed(4)
  p     <- random_points(300)
  point <- to_xyz(p$lon, p$lat)
  for (type in grid_types()) {
    # The finest grid whose cells R can number
    cells  <- dggetres(make_grid(type, 1))$cells
    finest <- max(which(cells < 2^53)) - 1
    for (res in c(6, 10, 15, finest)) {
      dggs   <- make_grid(type, res)
      label  <- describe_grid(dggs)
      cell   <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
      center <- dgSEQNUM_to_GEO(dggs, cell)
      width  <- sqrt(4 * pi / dgmaxcell(dggs))
      dist   <- angle_between(point, to_xyz(center$lon_deg, center$lat_deg))
      expect_lt(max(dist), 1.5 * width, label = label)
      expect_identical(dgGEO_to_SEQNUM(dggs, center$lon_deg, center$lat_deg)$seqnum, cell, label = label)
    }
  }
})

test_that("the corners of cells are put in a cell which touches them", {
  # Rounding is most likely to go wrong here
  for_each_grid(2:3, function(dggs, label) {
    v       <- cell_vertices(dggs)
    found   <- dgGEO_to_SEQNUM(dggs, v$x, v$y)$seqnum
    touches <- paste(found, v$vertex) %in% paste(v$seqnum, v$vertex)
    expect_equal(sum(!touches), 0, label = label)
  })
})

test_that("points are inside the boundary of the cell they are put in", {
  set.seed(2)
  p <- random_points(300)
  for_each_grid(2, function(dggs, label) {
    ids   <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
    # Edges are straight in the projection rather than great circles, so they need
    # intermediate vertices to be drawn accurately
    cells <- dgearthgrid(dggs, densify = 50)
    # Edges can still be off by a little, so allow for points being very close
    points <- sf::st_as_sf(p, coords = c("lon", "lat"), crs = 4326)
    width  <- sqrt(5.1e14 / dgmaxcell(dggs))
    distance <- sf::st_distance(points, cells[match(ids, cells$seqnum), ], by_element = TRUE)
    expect_lt(max(as.numeric(distance)) / width, 0.005, label = label)
  })
})

test_that("ISEA cells have equal areas", {
  # Pentagons are 5/6 of the size of the hexagons
  set.seed(3)
  p <- random_points(1e5)
  for (type in Filter(function(t) t$projection == "ISEA", grid_types())) {
    dggs   <- make_grid(type, 2)
    n      <- dgmaxcell(dggs)
    counts <- tabulate(dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum, n)
    weight <- if (type$topology == "HEXAGON") ifelse(tabulate(cell_vertices(dggs)$seqnum) == 5, 5, 6) else rep(1, n)
    expect_gt(chisq.test(counts, p = weight / sum(weight))$p.value, 1e-4, label = describe_grid(dggs))
  }
})

test_that("the reported areas and counts agree with the grid itself", {
  for_each_grid(1:3, function(dggs, label) {
    stats <- dggetres(dggs)[dggs$res + 1, ]
    v     <- cell_vertices(dggs)
    expect_equal(stats$cells, length(unique(v$seqnum)), label = label)
    pentagons <- if (dggs$topology == "HEXAGON") 12 else 0
    total     <- stats$area_km * (stats$cells - pentagons / 6)
    expect_equal(total, 4 * pi * 6371.007180918475^2, tolerance = 1e-9, label = label)
  })
})

test_that("the reported spacing is that between the centers of cells", {
  for_each_grid(3, function(dggs, label) {
    centers <- dgSEQNUM_to_GEO(dggs, seq_len(dgmaxcell(dggs)))
    xyz     <- to_xyz(centers$lon_deg, centers$lat_deg)
    v       <- cell_vertices(dggs)
    # Cells sharing an edge share two vertices
    pairs   <- merge(v[c("seqnum", "vertex")], v[c("seqnum", "vertex")], by = "vertex")
    pairs   <- pairs[pairs$seqnum.x < pairs$seqnum.y, c("seqnum.x", "seqnum.y")]
    pairs   <- pairs[duplicated(pairs), ]
    actual  <- mean(angle_between(xyz[pairs$seqnum.x, ], xyz[pairs$seqnum.y, ])) * 6371.007180918475
    # DGGRID's is approximate, but should be equally good for every grid
    ratio   <- dggetres(dggs)$spacing_km[dggs$res + 1] / actual
    expect_gt(ratio, 0.85, label = label)
    expect_lt(ratio, 1.10, label = label)
  })
})

test_that("converting coordinates directly or via another system is the same", {
  set.seed(6)
  p       <- random_points(200)
  convert <- function(dggs, from, to, x) {
    do.call(paste0("dg", from, "_to_", to), c(list(dggs), unname(as.list(x))))
  }
  position <- function(dggs, system, x) {
    geo <- convert(dggs, system, "GEO", x)
    to_xyz(geo$lon_deg, geo$lat_deg)
  }
  systems <- c("GEO", "PROJTRI", "Q2DD", "Q2DI", "SEQNUM")

  for_each_grid(3, function(dggs, label) {
    for (from in systems) {
      x        <- convert(dggs, "GEO", from, p)
      # Of the point, or of its cell's center if that's all `from` represents
      expected <- position(dggs, from, x)
      cells    <- dgGEO_to_SEQNUM(dggs, p$lon, p$lat)$seqnum
      for (to in systems) {
        y <- convert(dggs, from, to, x)
        # Compare positions, since a center on the edge between two faces of the
        # icosahedron may be described relative to either
        if (to %in% c("Q2DI", "SEQNUM"))
          expect_equal(convert(dggs, to, "SEQNUM", y)$seqnum, cells, label = paste(label, from, "to", to))
        else
          expect_lt(max(angle_between(position(dggs, to, y), expected)), 1e-6, label = paste(label, from, "to", to))
      }
    }

    plane <- as.data.frame(dgGEO_to_PLANE(dggs, p$lon, p$lat))
    for (via in c("PROJTRI", "Q2DD"))
      expect_equal(as.data.frame(convert(dggs, via, "PLANE", convert(dggs, "GEO", via, p))), plane,
                   tolerance = 1e-9, label = paste(label, "GEO to PLANE via", via))
  })
})

test_that("neighbours are exactly the cells which share an edge", {
  for_each_grid(0:3, function(dggs, label) {
    if (dggs$topology == "TRIANGLE") return()
    v    <- cell_vertices(dggs)
    last <- cumsum(rle(v$seqnum)$lengths)
    nxt  <- seq_len(nrow(v)) + 1
    nxt[last] <- c(1, head(last, -1) + 1)
    # Cells sharing an edge traverse it in opposite directions
    across   <- match(paste(v$vertex[nxt], v$vertex), paste(v$vertex, v$vertex[nxt]))
    expected <- paste(v$seqnum, v$seqnum[across])

    found <- dgneighbors(dggs, seq_len(dgmaxcell(dggs)))
    expect_setequal(paste(found$seqnum, found$neighbor), expected)
    expect_equal(nrow(found), length(expected), label = label)
  })
})

test_that("parents and children agree with one another", {
  for_each_grid(1:2, function(dggs, label) {
    if (dggs$topology != "HEXAGON") return()
    finer    <- dgsetres(dggs, dggs$res + 1)
    children <- dgchildren(dggs, seq_len(dgmaxcell(dggs)))
    parents  <- dgparent(finer, seq_len(dgmaxcell(finer)))

    expect_setequal(children$child, seq_len(dgmaxcell(finer)))
    expect_equal(parents$seqnum, seq_len(dgmaxcell(finer)), label = label)
    links <- paste(children$seqnum, children$child)
    expect_true(all(paste(parents$parent, parents$seqnum) %in% links), label = label)
  })
})

test_that("our ISEA projection agrees with PROJ's", {
  skip_on_cran()  # Depends upon the version of PROJ
  set.seed(4)
  p    <- random_points(4000)
  dggs <- dgconstruct(res = 5)
  ours <- dgGEO_to_PROJTRI(dggs, p$lon, p$lat)
  proj <- sf::sf_project("+proj=longlat +R=1", "+proj=isea +R=1", cbind(p$lon, p$lat))

  # The two unfold the icosahedron differently, but each of its faces must be the
  # same up to translation, rotation, and scale
  expect_setequal(ours$tnum, 0:19)
  for (face in 0:19) {
    i   <- ours$tnum == face
    fit <- lm.fit(cbind(1, ours$tx[i], ours$ty[i]), proj[i, ])
    expect_lt(max(abs(fit$residuals)), 1e-9)
    m <- fit$coefficients[2:3, ]
    expect_equal(tcrossprod(m), diag(abs(det(m)), 2), tolerance = 1e-9, ignore_attr = TRUE)
  }
})
