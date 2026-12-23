/*
  stringutils.hpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 24-Sep-2026
    
  Utilities for strings.
  
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#ifndef H_stringutils
#define H_stringutils

#include <string>
#include <vector>
#include <list>

namespace vops {

class StringUtils {

public:
  
  static void splitString(const std::string &s, char token, std::string *s1, std::string *s2);
  static void splitString(const std::string &s, char token, std::vector<std::string> *parts);
  static std::string stringBefore(const std::string &s, char token);
  static std::string stringAfter(const std::string &s, char token);
  static std::string trim(const std::string& str);
  static bool extractAfter(const std::string &text, const std::string &prefix, std::string *value);
  static std::string join(const std::vector<std::string> &words, const std::string &sep);
  static std::string join(const std::list<std::string> &words, const std::string &sep);

};

} // vops

#endif // H_stringutils
