/*
  testutils.hpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 2-Dec-2026
    
  Utilities for testing.
  
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#ifndef H_testutils
#define H_testutils

#include <filesystem>

namespace vops {

class TestUtils {

public:
  
  static std::filesystem::path testFiles();
    // return the location of test files on the dev system.
    
};

} // vops

#endif // H_testutils
