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
#include <tulip/PluginLibraryLoader.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <tulip/PluginLoader.h>
#include <tulip/TlpTools.h>
#include <tulip/TulipRelease.h>
#include <tulip/tulipconf.h>


using namespace tlp;

std::string PluginLibraryLoader::_message, PluginLibraryLoader::_pluginPath,
    PluginLibraryLoader::_currentPluginLibrary;

void PluginLibraryLoader::loadFromSingleDir(const std::string &dir, PluginLoader *loader,
                                            bool recursive, const std::string &userLocalPath) {
  // backup current plugin path as the pluginPath variable can be modified as a side effect
  // while loading a plugin that loads plugins
  std::string currentPluginPath = _pluginPath;

  PluginLoader::current = loader;
  _pluginPath = dir;
  _message.clear();

  if (initPluginDir(loader, recursive, userLocalPath)) {
    if (loader) {
      loader->finished(true, _message);
    }
  }
#ifndef NDEBUG
  else {
    tlp::debug() << "loadPlugins info: " << _message << '\n';
  }
#endif

  PluginLoader::current = nullptr;
  _pluginPath = currentPluginPath;
}

void PluginLibraryLoader::loadPlugins(PluginLoader *loader, const std::string &folder) {
  std::string_view remaining(TulipPluginsPath);
  while (!remaining.empty()) {
    size_t pos = remaining.find(PATH_DELIMITER);
    std::string_view baseDir = remaining.substr(0, pos);
    remaining = (pos == std::string_view::npos) ? std::string_view{} : remaining.substr(pos + 1);

    if (baseDir.empty()) {
      continue;
    }

    // load the plugins in 'folder' for each path in TulipPluginsPath (TulipPluginsPath/folder)
    std::string dir = folder.empty() ? std::string(baseDir) : std::string(baseDir) + "/" + folder;
    loadFromSingleDir(dir, loader);
  }

  // register our exit handler after the plugins load
  tlp::registerTulipExitHandler();
}

void PluginLibraryLoader::loadPluginsFromDir(const std::string &rootPath, PluginLoader *loader,
                                             const std::string &userLocalPath) {
  loadFromSingleDir(rootPath, loader, true, userLocalPath);

  // register our exit handler after the plugins load
  tlp::registerTulipExitHandler();
}

bool PluginLibraryLoader::initPluginDir(PluginLoader *loader, bool recursive,
                                        const std::string &userPluginsPath) {
  namespace fs = std::filesystem;

  std::error_code ec;
  fs::path pluginDir = fs::u8path(_pluginPath);
  if (!fs::exists(pluginDir, ec) || !fs::is_directory(pluginDir, ec)) {
    _message += _pluginPath + " - " + (ec ? ec.message() : "Directory not found");
    return false;
  }

#ifdef _WIN32
  constexpr std::string_view sharedLibExt = ".dll";
#elif defined(__APPLE__)
  constexpr std::string_view sharedLibExt = ".dylib";
#else
  constexpr std::string_view sharedLibExt = ".so";
#endif

  std::vector<fs::path> libs;
  std::vector<fs::path> subdirs;

  for (const auto &entry : fs::directory_iterator(pluginDir, ec)) {
    if (entry.is_directory(ec)) {
      if (recursive) {
        subdirs.push_back(entry.path());
      }
    } else if (entry.is_regular_file(ec) && entry.path().extension() == sharedLibExt) {
      libs.push_back(entry.path());
    }
  }

  std::sort(libs.begin(), libs.end());
  std::sort(subdirs.begin(), subdirs.end());

  if (loader != nullptr) {
    loader->numberOfFiles(libs.size());
    loader->start(_pluginPath);
  }

  const std::string_view tulip_mm_version(TULIP_MM_VERSION);
  const std::string_view tulip_version(TULIP_VERSION);

  for (const auto &libPath : libs) {
    std::string lib = libPath.filename().u8string();

           // don't print error messages when trying to load Tulip Python binary modules
    if (lib.rfind("_", 0) == 0 || lib.find("sip") != std::string::npos) {
      continue;
    }

    _currentPluginLibrary = _pluginPath + "/" + lib;

           // looking for a suffix matching -A.B.C.(dll/so/dylib)
    size_t idx = lib.rfind('.');
    if (idx != std::string::npos && idx == (lib.find(tulip_mm_version) + tulip_version.size())) {
      // if a user local plugin with the same name exists, do not load the current one
      if (!userPluginsPath.empty() && pathExist(userPluginsPath + "/" + lib)) {
        continue;
      }

      if (loader != nullptr) {
        loader->loading(lib);
      }
      loadPluginLibrary(_currentPluginLibrary, loader);
    } else if (loader != nullptr) {
      loader->aborted(_currentPluginLibrary,
                      _currentPluginLibrary + " is not compatible with Tulip " + TULIP_VERSION);
    }
  }

  if (recursive) {
    std::string rootPath = _pluginPath;
    for (const auto &subdir : subdirs) {
      _pluginPath = subdir.generic_u8string();
      initPluginDir(loader, true, userPluginsPath);
      _pluginPath = rootPath;
    }
  }

  return true;
}

#ifdef _WIN32
bool PluginLibraryLoader::loadPluginLibrary(const std::string &filename, PluginLoader *loader) {
  std::error_code ec;
  auto winPath = std::filesystem::absolute(std::filesystem::u8path(filename), ec).make_preferred();
  HMODULE hDLL = LoadLibraryExW(winPath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);

  if (hDLL == nullptr) {
    if (loader != nullptr) {
      DWORD dwErrCode = GetLastError();
      std::string errMsg = std::system_category().message(static_cast<int>(dwErrCode));
      loader->aborted(filename, filename + ": " + errMsg + " (error " + std::to_string(dwErrCode) + ")");
    }
    return false;
  }

  return true;
}
#else
bool PluginLibraryLoader::loadPluginLibrary(const std::string &filename, PluginLoader *loader) {
  void *handle = dlopen(filename.c_str(), RTLD_NOW);

  if (handle == nullptr) {
    if (loader != nullptr) {
      const char *err = dlerror();
      loader->aborted(filename, err ? err : "Unknown dlopen error");
    }
    return false;
  }

  return true;
}
#endif
