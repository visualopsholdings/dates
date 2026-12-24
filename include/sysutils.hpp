/*
  sysutils.hpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 21-Dec-2026
    
  System utilities
  
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#ifndef H_sysutils
#define H_sysutils

#include <string>
#include <optional>
#include <map>
#include <vector>
#include <functional>

namespace vops {

class SysUtils {

public:
  
  static std::string expandTilde(const std::string &path);
  static bool systemCall(const std::string &cmd, std::function<void (const char *buf, size_t size)> output);
  static std::string shellQuote(const std::string &s);
  static std::optional<std::string> system(std::optional<std::string> cmd);
  static void systemRun(std::optional<std::string> cmd, std::ostream& outfile, bool output=false);
  static std::string namify(const std::string &cmd);
  static int getSocketFDPort(int sockfd);
#ifndef _WIN32
  static void makeProcessMap(std::map<std::string, int> *procs);
  static void makeFDMap(std::map<int, int> *fds, int port);
#endif
  static std::string stitchBash(const std::vector<std::string> &lines);
  static std::string expandVar(const std::string &name);
    
};

} // vops

#endif // H_sysutils
