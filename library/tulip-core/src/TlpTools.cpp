/**
 *
 * This file is part of Tulip (https://tulip.labri.fr)
 *
 * Authors: David Auber and the Tulip development Team
 * from LaBRI, University of Bordeaux
 *
 * Tulip is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation, either version 3
 * of the License, or (at your option) any later version.
 *
 * Tulip is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 */

#include <tulip/TulipException.h>
#include <tulip/TlpTools.h>
#include <tulip/Plugin.h>
#include <tulip/PluginLoader.h>
#include <tulip/PropertyTypes.h>
#include <tulip/TulipRelease.h>

#include <algorithm>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <string>
#include <iostream>
#include <clocale>
#include <cerrno>
#include <fstream>
#include <sstream>
#include <memory>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <zstr.hpp>

using namespace std;
using namespace tlp;

static const char *TULIP_PLUGINS_PATH_VARIABLE = "TLP_PLUGINS_PATH";

// the relative path (a string), from the install dir
// of the directory where the tulip libraries are installed
#define TULIP_INSTALL_LIBDIR_STR STRINGIFY(TULIP_INSTALL_LIBDIR)

string tlp::TulipLibDir;
string tlp::TulipPluginsPath;
string tlp::TulipBitmapDir;
string tlp::TulipShareDir;
// indicates that the end of the program has been reached
bool tlp::TulipProgramExiting = false;

// must be called at exit to ensure a clean exit
static void atExit() {
  tlp::TulipProgramExiting = true;
}

// as the exit handlers are called in reverse order
// of their registration our own has to be registered after
// this shared lib has been loaded (see initTulipLib) and
// after the plugins are loaded (see PluginLibraryLoader::loadPlugins...)
void tlp::registerTulipExitHandler() {
  atexit(atExit);
}

// A function that retrieves the Tulip libraries directory based on
// the path of the loaded shared library libtulip-core-X.Y.[dll, so, dylib]
namespace {
std::string getTulipLibDir() {
  std::filesystem::path libPath;

#ifdef _WIN32
  HMODULE hmod = nullptr;
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                             GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         reinterpret_cast<LPCSTR>(&getTulipLibDir), &hmod)) {
    wchar_t szPath[MAX_PATH];
    DWORD dwLen = GetModuleFileNameW(hmod, szPath, MAX_PATH);
    if (dwLen > 0 && dwLen < MAX_PATH) {
      libPath = std::filesystem::path(szPath);
    }
  }
#else
  Dl_info info;
  if (dladdr(reinterpret_cast<void *>(&getTulipLibDir), &info) && info.dli_fname) {
    libPath = std::filesystem::path(info.dli_fname);
  }
#endif

  if (libPath.empty()) {
    return {};
  }
  return (libPath.parent_path() / ".." / TULIP_INSTALL_LIBDIR_STR)
      .lexically_normal()
      .generic_u8string();
}
} // namespace


// throw an exception if an expected directory does not exist
static void checkDirectory(const std::string &dir, bool tlpDirSet, bool throwEx) {
  if (!pathExist(dir)) {
    std::stringstream ess;
    ess << "Error - " << dir << ":\n" << getStrError() << '\n';
    if (tlpDirSet) {
      ess << "\nCheck your TLP_DIR environment variable";
    }
    if (throwEx)
      throw TulipException(ess.str());
    else if ( // output only if not in a python installed wheel
        (dir.find("/tulip/native/") == string::npos) &&
        // and not building tulip-core bindings
        (dir.find("library/tulip-core/src") == string::npos)) {
      tlp::error() << ess.str();
    }
  }
}

//=========================================================
void tlp::initTulipLib(const char *appDirPath) {
  if (!TulipShareDir.empty()) // already initialized
    return;

  namespace fs = std::filesystem;

         // we use curDir to ease debugging
         // Tulip..Dir global variables may be invisible
         // when using gdb
  std::string curDir;
  const char *getEnvTlp = std::getenv("TLP_DIR");

  if (getEnvTlp == nullptr) {
    if (appDirPath) {
      // one dir up to initialize the lib dir
      curDir = (fs::u8path(appDirPath).parent_path() / TULIP_INSTALL_LIBDIR_STR)
                   .lexically_normal()
                   .generic_u8string();
    } else {
      // if no appDirPath is provided, retrieve dynamically the Tulip lib dir
      curDir = getTulipLibDir();
    }
  } else {
    curDir = fs::u8path(getEnvTlp).lexically_normal().generic_u8string();
  }

         // ensure it is '/' terminated
  if (!curDir.empty() && curDir.back() != '/')
    curDir += '/';

         // check that TulipLibDir exists
  bool tlpDirSet = (getEnvTlp != nullptr);
  bool throwExOnCheck = appDirPath != nullptr;
  TulipLibDir = curDir;
  checkDirectory(TulipLibDir, tlpDirSet, throwExOnCheck);

  getEnvTlp = std::getenv(TULIP_PLUGINS_PATH_VARIABLE);
  if (getEnvTlp != nullptr) {
    curDir = getEnvTlp;
#ifdef _WIN32
    // ensure it is a unix-style path
    std::replace(curDir.begin(), curDir.end(), '\\', '/');
#endif
    TulipPluginsPath = TulipLibDir + "tulip" + PATH_DELIMITER + curDir;
  } else {
    TulipPluginsPath = TulipLibDir + "tulip";
  }

         // one dir up to initialize the share dir
  fs::path libDirPath = fs::u8path(TulipLibDir).lexically_normal().parent_path();
  curDir = (libDirPath.parent_path() / "share/tulip/").lexically_normal().generic_u8string();

#ifndef _WIN32
  // special case for Debian when Tulip install prefix is /usr
  // as libraries are installed in <prefix>/lib/<arch>
  if (!pathExist(curDir)) {
    curDir = (libDirPath.parent_path().parent_path() / "share/tulip/")
    .lexically_normal()
        .generic_u8string();
  }
#endif

         // register our exit handler enabling exit detection
  registerTulipExitHandler();

         // check that TulipShareDir exists
  TulipShareDir = curDir;
  checkDirectory(TulipShareDir, tlpDirSet, throwExOnCheck);

         // check that TulipBitmapDir exists
  TulipBitmapDir = TulipShareDir + "bitmaps/";
  checkDirectory(TulipBitmapDir, tlpDirSet, throwExOnCheck);

         // initialize serializers
  initTypeSerializers();

         // initialize pseudo random number generator seed
  initRandomSequence();
}

//=========================================================
#if defined(__GNUC__) || defined(__clang__)
#include <cxxabi.h>
#include <string_view>
std::string tlp::demangleClassName(const char *className, bool hideTlp) {
  int status = 0;
  std::unique_ptr<char, decltype(&std::free)> demangled(
      abi::__cxa_demangle(className, nullptr, nullptr, &status), &std::free);

  std::string_view result = (status == 0 && demangled) ? demangled.get() : className;

  if (hideTlp && result.rfind("tlp::", 0) == 0) {
    result.remove_prefix(5);
  }
  return std::string(result);
}
#else
#error define symbols demangling function
#endif


namespace {
struct IStreamHolder {
  std::unique_ptr<std::ifstream> _ifs;
  IStreamHolder(std::unique_ptr<std::ifstream> ifs) : _ifs(std::move(ifs)) {}
};

class OwnedZstrIStream : private IStreamHolder, public zstr::istream {
public:
  OwnedZstrIStream(std::unique_ptr<std::ifstream> ifs)
      : IStreamHolder(std::move(ifs)), zstr::istream(*_ifs) {}
};

struct OStreamHolder {
  std::unique_ptr<std::ofstream> _ofs;
  OStreamHolder(std::unique_ptr<std::ofstream> ofs) : _ofs(std::move(ofs)) {}
};

class OwnedZstrOStream : private OStreamHolder, public zstr::ostream {
public:
  OwnedZstrOStream(std::unique_ptr<std::ofstream> ofs)
      : OStreamHolder(std::move(ofs)), zstr::ostream(*_ofs) {}
};
} // namespace

//=========================================================
std::ostream *tlp::getOgzstream(const std::string &name, int open_mode) {
  auto mode = static_cast<std::ios_base::openmode>(open_mode) | std::ios::binary;
  auto ofs = std::make_unique<std::ofstream>(std::filesystem::u8path(name), mode);
  if (!ofs->is_open()) {
    ofs->setstate(std::ios::badbit);
    return ofs.release();
  }
  return new OwnedZstrOStream(std::move(ofs));
}

// random sequence management
//=========================================================

static unsigned int randomSeed = UINT_MAX;

void tlp::setSeedOfRandomSequence(unsigned int seed) {
  randomSeed = seed;
  tlp::initRandomSequence();
}

unsigned int tlp::getSeedOfRandomSequence() {
  return randomSeed;
}

void tlp::initRandomSequence() {
  if (randomSeed == UINT_MAX) {
    std::random_device rd;
    tlpmt.seed(rd());
  } else {
    tlpmt.seed(randomSeed);
  }
}

int tlp::randomInteger(int max) {
  if (max == 0) {
    return 0;
  } else if (max > 0) {
    std::uniform_int_distribution<int> dist(0, max);
    return dist(tlpmt);
  } else {
    std::uniform_int_distribution<int> dist(max, 0);
    return dist(tlpmt);
  }
}

unsigned int tlp::randomUnsignedInteger(unsigned int max) {
  if (max == 0) {
    return 0;
  } else {
    std::uniform_int_distribution<unsigned int> dist(0, max);
    return dist(tlpmt);
  }
}

double tlp::randomDouble(double max) {
  std::uniform_real_distribution<double> dist(0, std::nextafter(max, DBL_MAX));
  return dist(tlpmt);
}

//=========================================================


bool tlp::pathExist(const std::string &pathname) {
  std::error_code ec;
  return std::filesystem::exists(std::filesystem::u8path(pathname), ec);
}

//=========================================================

std::istream *tlp::getInputFileStream(const std::string &filename, std::ios_base::openmode mode) {
  auto ifs = std::make_unique<std::ifstream>(std::filesystem::u8path(filename), mode | std::ios::binary);
  if (!ifs->is_open()) {
    return ifs.release();
  }

 //check magic bytes of a gz file
  unsigned char magic[2] = {0, 0};
  ifs->read(reinterpret_cast<char *>(magic), 2);
  bool isGzip = (ifs->gcount() == 2 && magic[0] == 0x1F && magic[1] == 0x8B);

  ifs->clear();
  ifs->seekg(0, std::ios::beg);

  if (isGzip) {
    return new OwnedZstrIStream(std::move(ifs));
  }

  if ((mode & std::ios::binary) == 0) {
    return new std::ifstream(std::filesystem::u8path(filename), mode);
  }
  return ifs.release();
}

//=========================================================
std::ostream *tlp::getOutputFileStream(const std::string &filename,
                                       std::ios_base::openmode open_mode) {
  return new std::ofstream(std::filesystem::u8path(filename), open_mode);
}

char *tlp::getStrError() {
  thread_local std::string msg;
  msg = std::system_category().message(errno);
  return msg.data();
}

//=========================================================

// Gui Test mode
static bool GuiTestingMode = false;

bool tlp::inGuiTestingMode() {
  return GuiTestingMode;
}

void tlp::setGuiTestingMode(bool enabled) {
  GuiTestingMode = enabled;
}
