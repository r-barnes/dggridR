Structure
=========

* `R/` - The user-facing functions. `R/RcppExports.R` is generated.
* `src/dggrid_bridge.cpp` - The only C++ which knows about both R and DGGRID
* `src/r_console.cpp` - Sends DGGRID's messages to the R console
* `src/DGGRID/` - The DGGRID engine. **Generated: don't edit it**
* `src/Makevars` - **Generated: don't edit it**
* `submodules/DGGRID` - The upstream engine, pinned to a release
* `tools/` - What generates the above from the submodule (see below)

Common tasks
============

    Rcpp::compileAttributes()   # After changing the signature of an exported C++ function
    devtools::document()        # After changing a roxygen comment
    devtools::test()
    devtools::check()

To build with Clang and extra warnings:

    R_MAKEVARS_USER="$PWD/tools/Makevars.warnings" R CMD INSTALL --preclean .

CI fails if these find anything in our own C++. Warnings from `src/DGGRID` should be
fixed upstream.

The tests which matter most are in `tests/testthat/test-invariants.R`. They check
properties which any correct grid must have, for every kind of grid we support. If
you add a kind of grid, add it to `grid_types()` in `helper-geometry.R`.

Updating DGGRID
===============

    git submodule update --init
    git -C submodules/DGGRID fetch --tags
    git -C submodules/DGGRID checkout v9.41    # Or whichever release
    tools/update-dggrid.sh

Then run the tests and commit `submodules/DGGRID`, `src/DGGRID`, and `src/Makevars`
together. CI checks that they agree.

* If linking fails because of undefined symbols, DGGRID has gained a source file
  that we need: add it to `tools/dggrid-sources.txt`.
* If a patch in `tools/patches` doesn't apply, redo it against the new version.
  Please keep these few and small. Fixes to DGGRID itself belong
  [upstream](https://github.com/sahrk/DGGRID).
