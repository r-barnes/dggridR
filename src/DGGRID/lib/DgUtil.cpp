/*******************************************************************************
    Copyright (C) 2023 Kevin Sahr

    This file is part of DGGRID.

    DGGRID is free software: you can redistribute it and/or modify
    it under the terms of the GNU Affero General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    DGGRID is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Affero General Public License for more details.

    You should have received a copy of the GNU Affero General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*******************************************************************************/
////////////////////////////////////////////////////////////////////////////////
//
// DgUtil.cpp: DgUtil class implementation
//
////////////////////////////////////////////////////////////////////////////////

#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>

#include <dglib/DgUtil.h>

namespace dgg { namespace util {

namespace {

// Trim horizontal ASCII whitespace from a token slice and copy it into a
// NUL-terminated buffer (stack buffer for normal tokens, heap fallback if
// unusually long). Returns false if the trimmed token is empty.
struct TrimmedToken {
   char stackBuf[128];
   std::string heapBuf;
   const char* data;
   std::size_t len;

   bool init (const char* start, std::size_t rawLen)
   {
      while (rawLen > 0 && (*start == ' ' || *start == '\t' || *start == '\r')) {
         ++start;
         --rawLen;
      }
      while (rawLen > 0 && (start[rawLen - 1] == ' ' ||
                            start[rawLen - 1] == '\t' ||
                            start[rawLen - 1] == '\r')) {
         --rawLen;
      }
      if (rawLen == 0) {
         data = "";
         len = 0;
         return false;
      }
      len = rawLen;
      if (rawLen < sizeof(stackBuf)) {
         std::memcpy(stackBuf, start, rawLen);
         stackBuf[rawLen] = '\0';
         data = stackBuf;
      } else {
         heapBuf.assign(start, rawLen);
         data = heapBuf.c_str();
      }
      return true;
   }
};

} // namespace

bool Tokenizer::nextToken (const char*& start, std::size_t& len)
{
   while (*cur_ && *cur_ == delim_) ++cur_;
   if (!*cur_) {
      lastStart_ = nullptr;
      lastLen_ = 0;
      start = nullptr;
      len = 0;
      return false;
   }
   start = cur_;
   while (*cur_ && *cur_ != delim_) ++cur_;
   len = static_cast<std::size_t>(cur_ - start);
   lastStart_ = start;
   lastLen_ = len;
   return true;
}

bool Tokenizer::nextToken (std::string& out)
{
   const char* start = nullptr;
   std::size_t len = 0;
   if (!nextToken(start, len)) {
      out.clear();
      return false;
   }
   out.assign(start, len);
   return true;
}

bool Tokenizer::nextLLong (long long int& out)
{
   const char* start = nullptr;
   std::size_t rawLen = 0;
   if (!nextToken(start, rawLen)) return false;

   TrimmedToken tok;
   if (!tok.init(start, rawLen)) return false;

   const unsigned char c0 = static_cast<unsigned char>(tok.data[0]);
   if (c0 != '-' && c0 != '+' && !std::isdigit(c0)) return false;

   errno = 0;
   char* end = nullptr;
   const long long int val = std::strtoll(tok.data, &end, 10);
   if (end != tok.data + tok.len || errno == ERANGE) return false;

   out = val;
   return true;
}

bool Tokenizer::nextInt (int& out)
{
   long long int val = 0;
   if (!nextLLong(val)) return false;
   if (val < INT_MIN || val > INT_MAX) return false;
   out = static_cast<int>(val);
   return true;
}

bool Tokenizer::nextULLong (unsigned long long int& out)
{
   const char* start = nullptr;
   std::size_t rawLen = 0;
   if (!nextToken(start, rawLen)) return false;

   TrimmedToken tok;
   if (!tok.init(start, rawLen)) return false;

   if (!std::isdigit(static_cast<unsigned char>(tok.data[0]))) return false;

   errno = 0;
   char* end = nullptr;
   const unsigned long long int val = std::strtoull(tok.data, &end, 10);
   if (end != tok.data + tok.len || errno == ERANGE) return false;

   out = val;
   return true;
}

bool Tokenizer::nextHex64 (uint64_t& out)
{
   const char* start = nullptr;
   std::size_t rawLen = 0;
   if (!nextToken(start, rawLen)) return false;

   TrimmedToken tok;
   if (!tok.init(start, rawLen)) return false;

   const char* digits = tok.data;
   std::size_t dLen = tok.len;
   if (dLen >= 2 && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X')) {
      digits += 2;
      dLen -= 2;
   }
   if (dLen == 0 || !std::isxdigit(static_cast<unsigned char>(digits[0])))
      return false;

   errno = 0;
   char* end = nullptr;
   const unsigned long long int val = std::strtoull(digits, &end, 16);
   if (end != digits + dLen || errno == ERANGE) return false;

   out = static_cast<uint64_t>(val);
   return true;
}

bool Tokenizer::nextLongDouble (long double& out)
{
   const char* start = nullptr;
   std::size_t rawLen = 0;
   if (!nextToken(start, rawLen)) return false;

   TrimmedToken tok;
   if (!tok.init(start, rawLen)) return false;

   errno = 0;
   char* end = nullptr;
   const long double val = std::strtold(tok.data, &end);
   if (end != tok.data + tok.len || !std::isfinite(val)) return false;

   out = val;
   return true;
}

const char* Tokenizer::rest (void) const
{
   return (*cur_ && *cur_ == delim_) ? (cur_ + 1) : cur_;
}

const char* Tokenizer::restSkipDelims (void) const
{
   const char* p = cur_;
   while (*p && *p == delim_) ++p;
   return p;
}

std::string Tokenizer::lastTokenForMsg (void) const
{
   return (lastStart_ && lastLen_ > 0) ? std::string(lastStart_, lastLen_)
                                       : std::string("\"\"");
}

void ssplit(const std::string& src, std::vector<std::string>& dest, const char *delim)
{
   // split on any character in delim, collapsing runs of delimiters (as
   // strtok does) without modifying src
   std::string::size_type pos = src.find_first_not_of(delim);
   while (pos != std::string::npos) {
      const std::string::size_type end = src.find_first_of(delim, pos);
      dest.push_back(src.substr(pos, end - pos));
      pos = src.find_first_not_of(delim, end);
   }
}

void ssplit(const char *src, std::vector<std::string>& dest, const char *delim)
{
 std::string s(src);
 return ssplit(s, dest, delim);
}

std::string stripQuotes (const std::string& str, char quote) {
   if (str[0] == quote && str.back() == quote && str.length() > 2)
      return str.substr(1, str.length() - 2);
   else
      return str;
}

std::string baseName (const std::string& path) {
  return path.substr(path.find_last_of("/\\") + 1);
}

std::string toUpper (const std::string& str) {
    std::string result = str;
    for (auto & c: result) c = toupper(c);
    return result;
}

////////////////////////////////////////////////////////////////////////////////

}} // namespace dgg::util
