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

  // see if we are embedded in another build and use those files.
  path path = current_path().parent_path() / depsrc / "test";
  if (exists(path)) {
    return path;
  }
  
#ifdef _WIN32
  auto twoup = current_path().parent_path().parent_path();
  // Running from CTest put's you in the build/toolpath dir.
  auto t = twoup / "test";
  if (exists(t)) {
    return t;
  }
  // Running interactively will put you in the build/toolpath/Debug dir
  return twoup.parent_path() / "test";
#else
  // on most platforms, you run the tests from the build dir/
  return current_path().parent_path() / "test";
#endif

}

} // vops
