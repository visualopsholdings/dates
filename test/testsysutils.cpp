/*
  testsysutils.cpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 23-Dec-2026
  
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#include <iostream>

#include "sysutils.hpp"

#define BOOST_AUTO_TEST_MAIN
#include <boost/test/unit_test.hpp>

using namespace std;
using namespace vops;

BOOST_AUTO_TEST_CASE( namify )
{
  cout << "=== namify ===" << endl;
  
  BOOST_CHECK_EQUAL(SysUtils::namify("Downstream 2"), "downstream-2");
  
}

