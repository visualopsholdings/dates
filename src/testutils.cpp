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

  path here = current_path();
  
  // on most platforms, you run the tests from the build dir or the root dir.
  if (exists(here / "test")) {
    return here / "test";
  }

  auto parent = here.parent_path();
  
  // see if we are embedded in another build and use those files.
  path path = parent / depsrc / "test";
  if (exists(path)) {
    return path;
  }
  
#ifdef _WIN32
  auto twoup = parent.parent_path();
  // Running from CTest put's you in the build/toolpath dir.
  auto t = twoup / "test";
  if (exists(t)) {
    return t;
  }
  // Running interactively will put you in the build/toolpath/Debug dir
  return twoup.parent_path() / "test";
#else
  return parent / "test";
#endif

}

} // vops
