// R-console-backed streams for DGGRID's dgcout/dgcerr macros
// (see tools/patches/0001-r-console-streams.patch).
//
// CRAN forbids writing to stdout/stderr from compiled code, and Rcpp::Rcout
// would require <Rcpp.h> in every DGGRID translation unit.

#include <ostream>
#include <streambuf>

#include <R_ext/Print.h>

namespace {

class RConsoleBuf : public std::streambuf {
 public:
  explicit RConsoleBuf(const bool is_err) : is_err_(is_err) {}

 protected:
  int_type overflow(const int_type c) override {
    if (!traits_type::eq_int_type(c, traits_type::eof())) {
      const char ch = traits_type::to_char_type(c);
      xsputn(&ch, 1);
    }
    return traits_type::not_eof(c);
  }

  std::streamsize xsputn(const char* const s, const std::streamsize n) override {
    (is_err_ ? REprintf : Rprintf)("%.*s", static_cast<int>(n), s);
    return n;
  }

 private:
  const bool is_err_;
};

}  // namespace

// Function-local statics: DGGRID takes the address of these streams while its
// own globals are being constructed, so they must not depend on link order.
std::ostream& dggridr_cout() {
  static RConsoleBuf buf(false);
  static std::ostream stream(&buf);
  return stream;
}

std::ostream& dggridr_cerr() {
  static RConsoleBuf buf(true);
  static std::ostream stream(&buf);
  return stream;
}
