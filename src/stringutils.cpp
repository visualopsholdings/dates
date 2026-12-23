/*
  stringutils.cpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 24-Sep-2026
    
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#include "stringutils.hpp"

#include "log.hpp"

#include <iostream>
#include <numeric>

#if __APPLE__ || _WIN32
#include <ranges>
namespace r = std::ranges;
#else
// for GCC 11, we use range-v3
#include <range/v3/all.hpp> 
namespace r = ranges;
#endif

namespace vops {

std::string StringUtils::trim(const std::string& str) {

  const std::string whitespace = " \t\n\r\f\v";
  const auto start = str.find_first_not_of(whitespace);
  if (start == std::string::npos) {
    return ""; // string is all white space
  }
  
  const auto end = str.find_last_not_of(whitespace);
  const auto range = end - start + 1;
  
  return str.substr(start, range);
}

void StringUtils::splitString(const std::string &s, char token, std::vector<std::string> *parts) {

  if (!parts) {
    return;
  }

  std::string::size_type start = 0;
  std::string::size_type end;

  while ((end = s.find(token, start)) != std::string::npos) {
      parts->push_back(s.substr(start, end - start));
      start = end + 1;
  }
  parts->push_back(s.substr(start));
  
}

void StringUtils::splitString(const std::string &s, char token, std::string *s1, std::string *s2) {

  auto words = s | r::views::split(token);
  auto i = words.begin();
  if (i == words.end()) {
    L_ERROR("splitString no string");
  }
  *s1 = r::to<std::string>(*i);
  i++;
  if (i == words.end()) {
    L_ERROR("splitString no second string");
  }
  *s2 = r::to<std::string>(*i);

}

std::string StringUtils::stringBefore(const std::string &s, char token) {
  auto words = s | r::views::split(token);
  auto i = words.begin();
  if (i == words.end()) {
    L_ERROR("stringBefore no string");
  }
  return r::to<std::string>(*i);
}

std::string StringUtils::stringAfter(const std::string &s, char token) {
  auto words = s | r::views::split(token);
  auto i = words.begin();
  if (i == words.end()) {
    L_ERROR("stringAfter no string");
  }
  i++;
  if (i == words.end()) {
    L_ERROR("stringAfter no second string");
  }
  return r::to<std::string>(*i);
}

bool StringUtils::extractAfter(const std::string &text, const std::string &prefix, std::string *value) {

    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        line = StringUtils::trim(line);
        if (line.compare(0, prefix.size(), prefix) == 0) {
            *value = StringUtils::trim(line.substr(prefix.size()));
            return true;
        }
    }
    return false;
}

std::string StringUtils::join(const std::vector<std::string> &words, const std::string &sep) {

  return std::accumulate(next(words.begin()), words.end(), *words.begin(), 
    [sep](const std::string &t, const std::string &c) {
      return t + sep + c;
    });
    
}

std::string StringUtils::join(const std::list<std::string> &words, const std::string &sep) {

  return accumulate(next(words.begin()), words.end(), *words.begin(), 
    [sep](const std::string &t, const std::string &c) {
      return t + sep + c;
    });
    
}

} // vops
