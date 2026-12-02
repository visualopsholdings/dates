/*
  testutils.cpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 2-Dec-2026
    
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#include "testutils.hpp"

using namespace std;
using namespace std::filesystem;
  
namespace vops {

path TestUtils::testFiles(const string &depsrc) {

  path path = current_path().parent_path() / depsrc / "test";
  if (exists(path)) {
    return path;
  }
  
#ifdef _WIN32
  return current_path().parent_path().parent_path().parent_path() / "test";
#else
  return current_path().parent_path() / "test";
#endif

}

} // vops
