# Spherical geometry, written independently of both DGGRID and s2 so that it can
# be used to check them.

to_xyz <- function(lon, lat) {
  lon <- lon * pi / 180
  lat <- lat * pi / 180
  cbind(cos(lat) * cos(lon), cos(lat) * sin(lon), sin(lat))
}

random_points <- function(n) {
  data.frame(lon = runif(n, -180, 180), lat = asin(runif(n, -1, 1)) * 180 / pi)
}

angle_between <- function(a, b) 2 * asin(pmin(1, sqrt(rowSums((a - b)^2)) / 2))

# Every combination we support, as arguments to dgconstruct()
grid_types <- function() {
  shapes <- list(
    list(topology = "HEXAGON", aperture = 3),
    list(topology = "HEXAGON", aperture = 4),
    list(topology = "HEXAGON", aperture = 7),
    list(topology = "HEXAGON", aperture_type = "MIXED43", num_aperture_4_res = 1),
    list(topology = "DIAMOND", aperture = 4),
    list(topology = "TRIANGLE", aperture = 4)
  )
  orientations <- list(
    list(),
    list(pole_lon_deg = -33.3, pole_lat_deg = 12.3, azimuth_deg = 47)
  )
  types <- list()
  for (projection in c("ISEA", "FULLER"))
    for (shape in shapes)
      for (orientation in orientations)
        types[[length(types) + 1]] <- c(list(projection = projection), shape, orientation)
  types
}

make_grid <- function(type, res) {
  if (!is.null(type$num_aperture_4_res)) type$num_aperture_4_res <- min(type$num_aperture_4_res, res)
  do.call(dgconstruct, c(type, list(res = res)))
}

describe_grid <- function(dggs) paste(format(dggs), collapse = "; ")

# Vertices of every cell, each listed once per cell, with an integer ID shared by
# vertices at the same place
cell_vertices <- function(dggs) {
  v <- dgearthgrid(dggs, return_sf = FALSE)
  v <- v[-cumsum(rle(v$seqnum)$lengths), ]  # Rings repeat their first vertex
  xyz <- to_xyz(v$x, v$y)
  # Adding 0 turns -0 into 0
  key <- paste(round(xyz[, 1], 7) + 0, round(xyz[, 2], 7) + 0, round(xyz[, 3], 7) + 0)
  v$vertex <- match(key, unique(key))
  v
}

# Areas of the cells as fractions of the sphere. Each is fanned out into triangles
# around the cell's centre; see Van Oosterom & Strackee (1983) for the formula.
cell_areas <- function(dggs, v) {
  n    <- nrow(v)
  last <- cumsum(rle(v$seqnum)$lengths)
  nxt  <- seq_len(n) + 1
  nxt[last] <- c(1, head(last, -1) + 1)

  a <- to_xyz(v$x, v$y)
  b <- a[nxt, ]
  centers <- dgSEQNUM_to_GEO(dggs, v$seqnum)
  o <- to_xyz(centers$lon_deg, centers$lat_deg)

  det <- o[, 1] * (a[, 2] * b[, 3] - a[, 3] * b[, 2]) +
         o[, 2] * (a[, 3] * b[, 1] - a[, 1] * b[, 3]) +
         o[, 3] * (a[, 1] * b[, 2] - a[, 2] * b[, 1])
  excess <- 2 * atan2(det, 1 + rowSums(o * a) + rowSums(a * b) + rowSums(b * o))
  as.vector(rowsum(excess, v$seqnum)) / (4 * pi)
}
