/*
  sysutils.cpp
  
  Author: Paul Hamilton (paul@visualops.com)
  Date: 21-Dec-2026
    
  Licensed under [version 3 of the GNU General Public License] contained in LICENSE.
 
  https://github.com/visualopsholdings/dates
*/

#include "sysutils.hpp"
#include "stringutils.hpp"

#include "log.hpp"


#include <numeric> // Required for std::accumulate
#include <boost/log/trivial.hpp>
#include <sstream>
#include <iostream>

#ifdef __APPLE__
  #include <TargetConditionals.h>
#endif

#ifdef _WIN32
#ifndef NOMINMAX
  #define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
  #if !TARGET_OS_IOS
    #include <wordexp.h>
  #endif
#endif

#if __APPLE__ || _WIN32
#include <ranges>
namespace r = std::ranges;
#else
// for GCC 11, we use range-v3
#include <range/v3/all.hpp> 
namespace r = ranges;
#endif

#ifdef _WIN32
  #define POPEN  _popen
  #define PCLOSE _pclose
#else
  #define POPEN  popen
  #define PCLOSE pclose
#endif

namespace vops {

#ifndef _WIN32
void demangle(auto t) {
  int status = -1;
  char *demangled_name = abi::__cxa_demangle(typeid(t).name(), NULL, NULL, &status);
  L_DEBUG(demangled_name);
  free(demangled_name);      
}
#endif

std::string SysUtils::stitchBash(const std::vector<std::string> &lines) {

  std::string cmd;
  int n = 0;
  for (auto l: lines) {
    if (!cmd.empty()) {
      cmd += "\n";
    }
    cmd += "echo line " + std::to_string(n) + ":;" + l + " || exit 1;";
    n++;
  }
  
  return cmd;
  
}

std::string SysUtils::expandVar(const std::string &name) {

#ifdef _WIN32
  char* buf = nullptr;
  size_t len = 0;
  if (_dupenv_s(&buf, &len, name.c_str()) != 0 || !buf) return name;
  std::string s(buf);
  free(buf);
  return s;
#else
#if !TARGET_OS_IOS
  wordexp_t p;
  wordexp(name.c_str(), &p, 0);
  std::stringstream ss;
  char** w = p.we_wordv;
  for (size_t i=0; i<p.we_wordc;i++ ) ss << w[i];
  wordfree(&p);
  return ss.str();
#endif
#endif

}

std::string SysUtils::expandTilde(const std::string &path) {

  if (!path.empty() && path[0] == '~') {
    std::string p = path;
    const char* home = getenv("HOME");
    if (home) {
      p.replace(0, 1, home);
    }
    return p;
  }
  
  return path;
  
}

std::optional<std::string> SysUtils::system(std::optional<std::string> cmd) {

  if (!cmd) {
    return std::nullopt;
  }
  
#ifdef _WIN32
  const char *mode = "rt";   // text mode: converts \r\n to \n, like POSIX output
#else
  const char *mode = "r";
#endif

  FILE *pipe = POPEN(cmd->c_str(), mode);
  if (!pipe) {
    BOOST_LOG_TRIVIAL(error) << "Failed to run command " << *cmd;
    return std::nullopt;
  }

  char buffer[128];
  std::ostringstream output;
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    output << buffer;
  }
  PCLOSE(pipe);

  return output.str();

}

void SysUtils::systemRun(std::optional<std::string> cmd, std::ostream& outfile, bool output) {

  if (!cmd) {
    return;
  }
  
  outfile << "$ " << *cmd << std::endl;

#ifdef _WIN32
  const char *mode = "rt";   // text mode: converts \r\n to \n, like POSIX output
#else
  const char *mode = "r";
#endif

  FILE *pipe = POPEN(cmd->c_str(), mode);
  if (!pipe) {
    BOOST_LOG_TRIVIAL(error) << "Failed to run command " << *cmd;
    return;
  }
  
  char buffer[128];
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    if (output) {
      std::cout << buffer << std::flush;
    }
    else {
      L_DEBUG(buffer);
    }
    outfile << buffer;
  }
  outfile << std::endl;
  PCLOSE(pipe);

}

std::string SysUtils::namify(const std::string &name) {

  auto newname = name;
  transform(newname.begin(), newname.end(), newname.begin(), [](auto c){ return tolower(c); });
  replace(newname.begin(), newname.end(), ' ', '-');
  return newname;
  
}

int SysUtils::getSocketFDPort(int sockfd) {

#ifdef _WIN32
  const SOCKET s = static_cast<SOCKET>(sockfd);
#else
  const int s = sockfd;
#endif

  sockaddr_in addr2;
  socklen_t asize = sizeof(addr2);
  if (getpeername(s, (sockaddr*)&addr2, &asize) != 0) {
    return -1;
  }

  return htons(addr2.sin_port);

}

#ifndef _WIN32
struct Line : std::string {
  friend std::istream& operator>>(std::istream& is, Line& line) {
    return getline(is, line);
  }
};

void SysUtils::makeProcessMap(std::map<std::string, int> *procs) {

  // get all the running processes
  // ps -ef | grep "build/nodes --tag=" | grep -v grep | awk '{print $2, $9}'
  
  std::stringstream ss;
  ss << "ps -ef | grep \"build/nodes --tag=\" | grep -v grep | awk '{print $2, $9}'";
  auto result = SysUtils::system(ss.str());
  
  // build a map of names against the processor ids.
  if (result && result->size() > 0) {
    std::istringstream input(*result);
    transform(std::istream_iterator<Line>(input), std::istream_iterator<Line>(), inserter(*procs, procs->end()), [](auto e) {
      std::string procid;
      std::string tag;
      StringUtils::splitString(e, ' ', &procid, &tag);
      std::string name = StringUtils::stringAfter(tag, '=');
      return std::make_pair(name, stol(procid));
    });
  }
//   L_DEBUG("procmap");
//   for (auto e: *procs) {
//     L_DEBUG(get<0>(e) << " " << get<1>(e));
//   }
  
}

void SysUtils::makeFDMap(std::map<int, int> *fds, int port) {

// lsof -i4 -nP | grep "\->127.0.0.1:5002" | awk '{print $2, $9}'

  std::stringstream ss;
  ss << "lsof -i4 -nP | ";
  ss << "grep \"\\->127.0.0.1:" << port << "\" | ";
  ss << "awk '{print $2, $9}'";
//  L_DEBUG(ss.str());
  auto result = SysUtils::system(ss.str());

  // build a map of ports against the processor ids.
  if (result && result->size() > 0) {
    std::istringstream input(*result);
    transform(std::istream_iterator<Line>(input), std::istream_iterator<Line>(), inserter(*fds, fds->end()), [](auto e) {
      std::string procid;
      std::string portmap;
      StringUtils::splitString(e, ' ', &procid, &portmap);
      return std::make_pair(stol(procid), stol(StringUtils::stringBefore(StringUtils::stringAfter(portmap, ':'), '-')));
    });
  }
//   L_DEBUG("fdmap");
//   for (auto e: *fds) {
//     L_DEBUG(get<0>(e) << " " << get<1>(e));
//   }

}
#endif

} // vops
