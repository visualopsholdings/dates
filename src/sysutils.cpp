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
#include <spawn.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include <pwd.h>
#include <cerrno>
#include <cstring>
extern char **environ;
#endif

#if __APPLE__ || _WIN32
#include <ranges>
namespace r = std::ranges;
#else
// for GCC 11, we use range-v3
#include <range/v3/all.hpp> 
namespace r = ranges;
#endif

namespace vops {

std::vector<std::string> loginEnvironment();
int spawnAndRead(const std::vector<std::string> &args, char *const envp[], std::function<void (const char *s, size_t n)> output);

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

bool SysUtils::systemCall(const std::string &cmd, std::function<void (const char *buf, size_t size)> output) {

#ifdef _WIN32
  L_ERROR("systemCall needs an implementation.");
  return false;
#else
  // Runs with the login shell's environment (see loginEnvironment), so nodes-cli and
  // whatever it runs find the user's tools (e.g. mongosh) just as they would in Terminal.
  // we really need to cache this somewhere but this will do for now.
  auto env = loginEnvironment();
  std::vector<char *> envp;
  for (auto &e: env) {
    envp.push_back(const_cast<char *>(e.c_str()));
  }
  envp.push_back(nullptr);

  int status = spawnAndRead({ "/bin/bash", "-c", cmd }, env.empty() ? environ : envp.data(),
    [&output](const char *s, size_t n) { output(s, n); });

  return status == 0;
#endif

  return true;
  
}

std::optional<std::string> SysUtils::system(std::optional<std::string> cmd) {

  if (!cmd) {
    return std::nullopt;
  }
  
  std::ostringstream ss;
  if (!systemCall(*cmd, [&ss](auto s, auto l) { ss << std::string(s, l); })) {
    return std::nullopt;
  }

  return ss.str();

}

void SysUtils::systemRun(std::optional<std::string> cmd, std::ostream& outfile, bool output) {

  if (!cmd) {
    return;
  }
  
  outfile << "$ " << *cmd << std::endl;

  if (!systemCall(*cmd, [&outfile, output](auto s, auto l) {
    auto str = std::string(s, l);
    if (output) {
      std::cout << str << std::flush;
    }
    else {
      L_DEBUG(str);
    }
    outfile << str;
  })) {
    return;
  }
  outfile << std::endl;

}

std::string SysUtils::namify(const std::string &name) {

  auto newname = name;
  transform(newname.begin(), newname.end(), newname.begin(), [](auto c){ return tolower(c); });
  replace(newname.begin(), newname.end(), ' ', '-');
  return newname;
  
}

// Wraps s in single quotes for /bin/sh, so paths with spaces or quotes survive.
std::string SysUtils::shellQuote(const std::string &s) {
  std::string q = "'";
  for (char c: s) {
    if (c == '\'') {
      q += "'\\''";
    } else {
      q += c;
    }
  }
  return q + "'";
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

//  L_DEBUG("makeProcessMap");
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
//      L_DEBUG(e);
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

// The user's login shell, from the user database: an app started from the Finder
// isn't guaranteed to have $SHELL.
std::string loginShell() {
  struct passwd *pw = getpwuid(getuid());
  if (pw && pw->pw_shell && access(pw->pw_shell, X_OK) == 0) {
    return pw->pw_shell;
  }
  const char *shell = getenv("SHELL");
  return shell && *shell ? shell : "/bin/sh";
}

// Runs args (args[0] is a full path) with the environment envp. stdin is /dev/null, so
// nothing can wait for input (e.g. a sudo password). stdout and stderr both go to
// output, in chunks as they arrive. Returns the exit status, or -1 if it didn't run
// or was killed.
int spawnAndRead(const std::vector<std::string> &args, char *const envp[], std::function<void (const char *s, size_t n)> output) {

  int fds[2];
  if (pipe(fds) != 0) {
    return -1;
  }
  // Keep the pipe out of anything else this process starts meanwhile.
  fcntl(fds[0], F_SETFD, FD_CLOEXEC);
  fcntl(fds[1], F_SETFD, FD_CLOEXEC);

  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
  posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
  posix_spawn_file_actions_adddup2(&actions, fds[1], STDERR_FILENO);

  posix_spawnattr_t attr;
  posix_spawnattr_init(&attr);
  // A new session (and so process group), as a Terminal window would give it. Services
  // started with "... &" stay in their starter's process group, and when an app quits,
  // launchd kills every process left in the app's group (as does Xcode's Stop), so
  // without this they'd die with the app.
  short flags = POSIX_SPAWN_SETSID;
#ifdef POSIX_SPAWN_CLOEXEC_DEFAULT
  // macOS: the child gets only stdin, stdout and stderr, none of the app's other descriptors.
  flags |= POSIX_SPAWN_CLOEXEC_DEFAULT;
#endif
  posix_spawnattr_setflags(&attr, flags);

  std::vector<char *> argv;
  for (auto &a: args) {
    argv.push_back(const_cast<char *>(a.c_str()));
  }
  argv.push_back(nullptr);

  pid_t pid;
  int err = posix_spawn(&pid, argv[0], &actions, &attr, argv.data(), envp);
  posix_spawn_file_actions_destroy(&actions);
  posix_spawnattr_destroy(&attr);
  close(fds[1]);
  if (err != 0) {
    close(fds[0]);
    BOOST_LOG_TRIVIAL(error) << "Failed to run " << args[0] << ": " << strerror(err);
    return -1;
  }

  char buffer[4096];
  for (;;) {
    ssize_t n = read(fds[0], buffer, sizeof(buffer));
    if (n > 0) {
      output(buffer, n);
    } else if (n == 0 || errno != EINTR) {
      break;
    }
  }
  close(fds[0]);

  int status;
  while (waitpid(pid, &status, 0) < 0) {
    if (errno != EINTR) {
      return -1;
    }
  }
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

// The environment a Terminal window would have: the login shell's after its profile
// (~/.zprofile etc.) has run, so PATH includes /opt/homebrew/bin for mongosh and the like.
// An app started from the Finder only gets launchd's (PATH=/usr/bin:/bin:/usr/sbin:/sbin).
// Anything the profile prints comes before the marker and is dropped. Empty if it
// couldn't be found; the caller then uses this process's environment.
std::vector<std::string> loginEnvironment() {

  const std::string marker = "\n__NODES_CLI_ENV__\n";
  std::string out;
  int status = spawnAndRead({ loginShell(), "-l", "-c", "printf '\\n__NODES_CLI_ENV__\\n'; exec /usr/bin/env -0" },
    environ, [&out](const char *s, size_t n) { out.append(s, n); });

  std::vector<std::string> env;
  size_t start = out.find(marker);
  if (status != 0 || start == std::string::npos) {
    BOOST_LOG_TRIVIAL(error) << "Couldn't get the login shell's environment; using this process's";
    return env;
  }
  std::stringstream vars(out.substr(start + marker.size()));
  std::string var;
  while (getline(vars, var, '\0')) {
    if (!var.empty()) {
      env.push_back(var);
    }
  }
  return env;
}

#endif
} // vops
