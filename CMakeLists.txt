CMAKE_MINIMUM_REQUIRED(VERSION 3.30...4.5)

#Setting project name and version (W.X.Y.Z if necessary)
PROJECT(Tulip
    VERSION 7.0.0
    DESCRIPTION "Large graphs analysis and drawing"
    HOMEPAGE_URL "https://tulip.labri.fr")
include(FeatureSummary)

#Check if we are in a Conda environment
if(NOT "$ENV{CONDA_PREFIX}" STREQUAL "")
  list(PREPEND CMAKE_PREFIX_PATH "$ENV{CONDA_PREFIX}")
  add_feature_info("Conda environment" _conda_detected "Prefix: $ENV{CONDA_PREFIX}")
  set(_conda_detected TRUE)
else()
  set(_conda_detected FALSE)
endif()

# enable the use of ccache for Tulip developers to speed up the build process
include(CMakeDependentOption)
find_program(CCACHE_PROGRAM ccache)
cmake_dependent_option(TULIP_USE_CCACHE "Use ccache to speed up the build process" ON "CCACHE_PROGRAM" OFF)
if(TULIP_USE_CCACHE)
  set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
  set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

SET(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR}/cmake)

# Force build type to release with debug info if none has been provided
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "" FORCE)
endif()

## ========================================================
## Consider *BSD as Linux
## ========================================================
IF(BSD)
    SET(LINUX TRUE)
ENDIF(BSD)

## ========================================================
## AppImage build
## ========================================================
IF (TULIP_BUILD_FOR_APPIMAGE)
  ADD_COMPILE_DEFINITIONS(APPIMAGE_BUILD)
ENDIF (TULIP_BUILD_FOR_APPIMAGE)

## ========================================================
## Install paths
## ========================================================

INCLUDE(GNUInstallDirs)

SET(TulipLibInstallDir ${CMAKE_INSTALL_LIBDIR})
SET(TulipPluginsInstallDir ${TulipLibInstallDir}/tulip)
SET(TulipGlyphPluginsInstallDir ${TulipPluginsInstallDir}/glyph)
SET(TulipViewPluginsInstallDir ${TulipPluginsInstallDir}/view)
SET(TulipInteractorPluginsInstallDir ${TulipPluginsInstallDir}/interactor)
SET(TulipPerspectivePluginsInstallDir ${TulipPluginsInstallDir}/perspective)
SET(TulipBinInstallDir ${CMAKE_INSTALL_BINDIR})
SET(TulipIncludeInstallDir ${CMAKE_INSTALL_INCLUDEDIR})
SET(TulipShareInstallDir ${CMAKE_INSTALL_DATADIR}/tulip)
SET(TulipBitmapInstallDir ${TulipShareInstallDir}/bitmaps)

## ========================================================
## Tulip CMake macros
## ========================================================
INCLUDE(cmake/TulipUseFile.cmake)

## ========================================================
## Tulip version variables
## ========================================================
SET(TulipMMVersion "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
# Use two digits for the minor version when generating the Tulip integer version number
# as there was a 4.10 release that breaks preprocessor test like TULIP_INT_VERSION >= 4100 since the 5.0 release
# (see https://sourceforge.net/p/auber/bugs/869/)
STRING(LENGTH "${Tulip_VERSION_MINOR}" TulipMinorVersionNbDigits)
IF(TulipMinorVersionNbDigits LESS 2)
  SET(TulipMinorVersionTwoDigits "0${Tulip_VERSION_MINOR}")
ELSE(TulipMinorVersionNbDigits LESS 2)
  SET(TulipMinorVersionTwoDigits "${PROJECT_VERSION_MINOR}")
ENDIF(TulipMinorVersionNbDigits LESS 2)
SET(TulipIntMMVersion "${Tulip_VERSION_MAJOR}${TulipMinorVersionTwoDigits}")
SET(TulipIntVersion "${Tulip_VERSION_MAJOR}${TulipMinorVersionTwoDigits}${PROJECT_VERSION_PATCH}")

## ========================================================
## Tulip libraries names
## ========================================================
SET(LibTulipCoreName "tulip-core-${TulipMMVersion}")
SET(LibTulipOGLName "tulip-ogl-${TulipMMVersion}")
SET(LibTulipGUIName "tulip-gui-${TulipMMVersion}")
SET(LibTulipCorePythonBindingsName "tulip-core-python-bindings")
SET(LibTulipGUIPythonBindingsName "tulip-gui-python-bindings")
SET(TulipLibs ${LibTulipCoreName} ${LibTulipOGLName} ${LibTulipGUIName})

## ========================================================
## Compiler-specific options
## ========================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(LINUX)
  add_compile_definitions(_LINUX)
elseif(WIN32)
  add_compile_definitions(_WIN32 WIN32 _USE_MATH_DEFINES)
elseif(APPLE)
  add_compile_definitions(__APPLE__ GL_SILENCE_DEPRECATION)
endif()

add_compile_options(-Wall -Wextra -Wunused -Wno-long-long)
if(NOT APPLE)
  add_compile_options(-pedantic)
endif()

add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wold-style-cast>)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wno-dtor-name>)
endif()

if(BSD)
  add_compile_options(-fno-omit-frame-pointer)
  add_compile_definitions(_GLIBCXX_USE_C99)
endif()

# Multithreading (OpenMP or fallback std::thread)
find_package(Threads REQUIRED)

string(TOLOWER "${CMAKE_BUILD_TYPE}" _build_type_lower)
cmake_dependent_option(TULIP_ENABLE_MULTI_THREADING "Do you want to enable multithreaded code?" ON "NOT _build_type_lower STREQUAL \"debug\"" OFF)

if(TULIP_ENABLE_MULTI_THREADING)
  if(NOT TULIP_CXX_THREADS)
    find_package(OpenMP COMPONENTS C CXX QUIET)
    set_package_properties(OpenMP PROPERTIES
      DESCRIPTION "Parallel programming API for graph and layout algorithms"
      TYPE RECOMMENDED
    )
  endif()

  if(NOT TULIP_CXX_THREADS AND OpenMP_FOUND)
    set(OpenMP_FOUND TRUE CACHE INTERNAL "")
    link_libraries(OpenMP::OpenMP_CXX Threads::Threads)
    add_feature_info("Multithreading" OpenMP_FOUND "Enabled via OpenMP (${OpenMP_CXX_VERSION})")
  else()
    set(OpenMP_FOUND FALSE CACHE INTERNAL "")
    link_libraries(Threads::Threads)
    add_feature_info("Multithreading" OpenMP_FOUND "Enabled via C++17 std::thread")
  endif()
else()
  add_compile_definitions(TLP_NO_THREADS)
  add_feature_info("Multithreading" OpenMP_FOUND "Disabled (TLP_NO_THREADS)")
endif()

## ========================================================
## CORE ONLY
## this used to have a minimal build of Tulip without
## any of the opengl, qt or python components
## ========================================================
SET(TULIP_BUILD_CORE_ONLY OFF CACHE BOOL "Do you want a minimal build of Tulip (no OpenGL rendering, no Qt gui, no documentation) ? [ON|OFF]")

IF(TULIP_BUILD_CORE_ONLY AND LINUX)
# the macro ADD_CORE_FILES will be used
# to collect the files needed to build a minimal Tulip
# in the directory pointed by CMAKE_CURRENT_SOURCE_DIR
  MACRO(ADD_CORE_FILES files)
    SET(CURRENT_SOURCE_DIR ".")
    IF(${CMAKE_CURRENT_SOURCE_DIR} STRGREATER ${PROJECT_SOURCE_DIR})
      EXECUTE_PROCESS(COMMAND echo -n ${CMAKE_CURRENT_SOURCE_DIR}
                      COMMAND sed "s,${PROJECT_SOURCE_DIR}/,,"
                      OUTPUT_VARIABLE CURRENT_SOURCE_DIR)
    ENDIF()
    IF(${files} STREQUAL ".")
      SET(ENV{CORE_FILES} "$ENV{CORE_FILES} \$(find ${CURRENT_SOURCE_DIR} -path \"*/.svn\" -prune -o -type f -print)")
    ELSE()
      FOREACH(core_file ${ARGV})
        SET(ENV{CORE_FILES} "$ENV{CORE_FILES} ${CURRENT_SOURCE_DIR}/${core_file}")
      ENDFOREACH()
    ENDIF()
  ENDMACRO()
  ADD_CORE_FILES(CMakeLists.txt cmake/cmake_uninstall.cmake.in cmake/TULIPConfig.cmake)
# the macro ADD_CORE_DIRECTORY_EXCEPT will be used
# to exclude the files not needed to build a minimal Tulip
# in the directory pointed by CMAKE_CURRENT_SOURCE_DIR
  MACRO(ADD_CORE_DIRECTORY_EXCEPT files)
    SET(CURRENT_SOURCE_DIR ".")
    IF(${CMAKE_CURRENT_SOURCE_DIR} STRGREATER ${PROJECT_SOURCE_DIR})
      EXECUTE_PROCESS(COMMAND echo -n ${CMAKE_CURRENT_SOURCE_DIR}
                      COMMAND sed "s,${PROJECT_SOURCE_DIR}/,,"
                      OUTPUT_VARIABLE CURRENT_SOURCE_DIR)
    ENDIF()
    SET(find_command "\$(find ${CURRENT_SOURCE_DIR} -path \"*/.svn\" -prune -o -type f")
    FOREACH(exclude_file ${ARGV})
      SET(find_command "${find_command} -a ! -name \"${exclude_file}\"")
    ENDFOREACH()
    SET(ENV{CORE_FILES} "$ENV{CORE_FILES} ${find_command} -print)")
  ENDMACRO()
ELSE()
  MACRO(ADD_CORE_FILES files)
  ENDMACRO()
  MACRO(ADD_CORE_DIRECTORY_EXCEPT files)
  ENDMACRO()
ENDIF()

  SET(TULIP_PYTHON_ROOT_FOLDER ${CMAKE_BINARY_DIR}/library/tulip-python/bindings/tulip-core/tulip_module)
  SET(TULIP_PYTHON_FOLDER ${TULIP_PYTHON_ROOT_FOLDER}/tulip)
  SET(TULIPGUI_PYTHON_ROOT_FOLDER ${CMAKE_BINARY_DIR}/library/tulip-python/bindings/tulip-gui/tulipgui_module)
  SET(TULIPGUI_PYTHON_FOLDER ${TULIPGUI_PYTHON_ROOT_FOLDER}/tulipgui)
  SET(TULIP_PYTHON_NATIVE_FOLDER ${TULIP_PYTHON_FOLDER}/native)
  SET(TULIPGUI_PYTHON_NATIVE_FOLDER ${TULIPGUI_PYTHON_FOLDER}/native)
  SET(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET OFF CACHE BOOL "Add a wheel make target for generating Python tulip-core module wheel ? [ON|OFF]")
  IF(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
    SET(TULIP_BUILD_CORE_ONLY ON)
    # build binaries with install rpath when generating Tulip Python wheels
    # as we don't install the project in that case
    SET(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
    IF(LINUX)
        #check we are running under manylinux
        find_program(MANYLINUX_INTERPRETERS_EXE manylinux-interpreters)
        if(MANYLINUX_INTERPRETERS_EXE)
          execute_process(
            COMMAND "${MANYLINUX_INTERPRETERS_EXE}" list
            RESULT_VARIABLE EXIT_CODE
            OUTPUT_QUIET
            ERROR_QUIET
    )
      endif()
    if(NOT MANYLINUX_INTERPRETERS_EXE OR NOT EXIT_CODE EQUAL 0)
      message(FATAL_ERROR
        "Python binary wheels for Linux platform must be compiled using manylinux from the Python Packaging Authority.\n"
        "See https://github.com/pypa/manylinux for more details."
      )
    endif()
    ENDIF(LINUX)
  ENDIF(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)

  ## ========================================================
  ## Required packages
  ## ========================================================

  FIND_PACKAGE(ZLIB REQUIRED)
  set_package_properties(ZLIB PROPERTIES DESCRIPTION "Compression library")

# Python (need to put this here to initialize Qhull properly when compiling Python wheels
#qhull libs from manylinux-2.28 (Almalinux 8) does not work. Package cmeel-qhull should be used instead
if(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  # When building tulip wheels we make a loop of cmake builds,
  # with only a change of Python_EXECUTABLE CMake variable;
  # so we need to unset the previous values of the CMake Python cache variables
  # to force their recomputation (while keeping user-provided overrides)
  get_cmake_property(_cache_vars CACHE_VARIABLES)
  foreach(_var IN LISTS _cache_vars)
    if(_var MATCHES "^_?Python_" AND NOT _var STREQUAL "Python_EXECUTABLE" AND NOT _var STREQUAL "Python_INCLUDE_DIRS")
      unset(${_var} CACHE)
    endif()
  endforeach()

  # force to rediscover Qhull for each build (use the cmeel package from the same Python version)
  unset(PKG_CONFIG_ARGN CACHE)
  unset(Qhull_FOUND CACHE)
  unset(Qhull_LIBDIR CACHE)

  set(PYTHON_COMPONENTS Interpreter Development.Module)
else()
  set(PYTHON_COMPONENTS Interpreter Development)
endif()
FIND_PACKAGE(Python 3.11...<3.16 REQUIRED COMPONENTS ${PYTHON_COMPONENTS})
set_package_properties(Python PROPERTIES
  DESCRIPTION "Python interpreter and development headers")
add_feature_info("Python ${Python_VERSION}" Python_VERSION "Executable: ${Python_EXECUTABLE}")

FIND_PACKAGE(PkgConfig REQUIRED)
IF(LINUX AND TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
#QHULL bundled with manylinux 2.28 is not working
#use the cmeel-qhull package from Pypi (need to be installed before running cmake)
SET(PKG_CONFIG_ARGN "--with-path=${Python_SITELIB}/cmeel.prefix/lib/pkgconfig")
ENDIF(LINUX AND TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
PKG_search_module(Qhull REQUIRED qhull_r>8 IMPORTED_TARGET)
PKG_search_module(Yajl REQUIRED yajl>2 IMPORTED_TARGET)

#Python
INCLUDE(cmake/TulipPython.cmake)

IF(NOT TULIP_BUILD_CORE_ONLY)
  # OpenGL
  FIND_PACKAGE(OpenGL REQUIRED COMPONENTS OpenGL)

  # Freetype
  FIND_PACKAGE(Freetype REQUIRED)

  # Qt
  find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Network OpenGL OpenGLWidgets )
  set_package_properties(Qt6 PROPERTIES
    DESCRIPTION "GUI and application framework"
    TYPE REQUIRED
  )
  add_feature_info("Qt ${Qt6_VERSION}" Qt6_VERSION "GUI framework (required >= 6.8)")

  FIND_PACKAGE(libzip REQUIRED)
  set_package_properties(OpenGL PROPERTIES DESCRIPTION "3D graph rendering")
  set_package_properties(Freetype PROPERTIES DESCRIPTION "Font rendering for OpenGL")
  set_package_properties(libzip PROPERTIES DESCRIPTION "TLPX archive support")
ENDIF(NOT TULIP_BUILD_CORE_ONLY)

## ========================================================
## Include and library paths
## ========================================================
SET(GZStreamInclude ${PROJECT_SOURCE_DIR}/thirdparty/gzstream/)
SET(GZStreamLibrary gzstream)
IF(NOT TULIP_BUILD_CORE_ONLY)
  SET(FTGLInclude ${PROJECT_SOURCE_DIR}/thirdparty/ftgl/)
  SET(FTGLLibrary ftgl)
  ADD_COMPILE_DEFINITIONS(FTGL_LIBRARY_STATIC)
  SET(Tess2Include ${PROJECT_SOURCE_DIR}/thirdparty/libtess2/Include)
  SET(Tess2Library tess2)
  ADD_COMPILE_DEFINITIONS(TESS2_LIBRARY_STATIC)
ENDIF(NOT TULIP_BUILD_CORE_ONLY)

SET(OGDFInclude ${PROJECT_SOURCE_DIR}/thirdparty/OGDF/include)
#determine build type
string(TOLOWER ${CMAKE_BUILD_TYPE} build_type)
if(build_type STREQUAL debug)
  SET(BuildType debug)
else(build_type STREQUAL debug)
  SET(BuildType release)
endif(build_type STREQUAL debug)
SET(OGDFBuildInclude ${PROJECT_BINARY_DIR}/thirdparty/OGDF/include/ogdf-${BuildType})
SET(OGDFLibrary OGDF)

#utf8-cpp
find_package(utf8cpp QUIET)
if(utf8cpp_FOUND)
  if(TARGET utf8cpp AND NOT TARGET utf8cpp::utf8cpp)
    add_library(utf8cpp::utf8cpp ALIAS utf8cpp) # Gentoo Linux exposes 'utf8cpp' without namespace
  endif()
  set_package_properties(utf8cpp PROPERTIES DESCRIPTION "UTF-8 string handling library" TYPE REQUIRED)
  get_target_property(UTF8CppInclude utf8cpp::utf8cpp INTERFACE_INCLUDE_DIRECTORIES)
  add_feature_info("System utf8cpp" utf8cpp_FOUND "Headers: ${UTF8CppInclude}")
else()
  # Remove utf8cpp from PACKAGES_NOT_FOUND since the bundled version is used
  get_property(_not_found_pkgs GLOBAL PROPERTY PACKAGES_NOT_FOUND)
  list(REMOVE_ITEM _not_found_pkgs "utf8cpp")
  set_property(GLOBAL PROPERTY PACKAGES_NOT_FOUND "${_not_found_pkgs}")

  set(UTF8_TESTS OFF CACHE BOOL "" FORCE)
  set(UTF8_SAMPLES OFF CACHE BOOL "" FORCE)
  set(UTF8_INSTALL OFF CACHE BOOL "" FORCE)
  add_subdirectory("${PROJECT_SOURCE_DIR}/thirdparty/utf8-cpp" EXCLUDE_FROM_ALL)
  add_feature_info("Bundled utf8cpp" CMAKE_VERSION "Using thirdparty/utf8-cpp")
endif()

SET(TulipCoreInclude ${PROJECT_SOURCE_DIR}/library/tulip-core/include/)
SET(TulipCoreBuildInclude ${PROJECT_BINARY_DIR}/library/tulip-core/include/)
SET(TulipOGLInclude ${PROJECT_SOURCE_DIR}/library/tulip-ogl/include/)
SET(TulipGUIInclude ${PROJECT_SOURCE_DIR}/library/tulip-gui/include/)
SET(TulipUIGUIInclude ${PROJECT_BINARY_DIR}/library/tulip-gui/src/)
SET(TulipGUIBuildInclude ${PROJECT_BINARY_DIR}/library/tulip-gui/include/)
SET(TulipPythonInclude ${PROJECT_SOURCE_DIR}/library/tulip-python/include)

## ========================================================
## Point RPATH to lib folder
## ========================================================
if(APPLE)
  if(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
    set(CMAKE_INSTALL_RPATH "@loader_path/;@loader_path/../")
  else()
    set(CMAKE_INSTALL_RPATH
      "@loader_path/../${CMAKE_INSTALL_LIBDIR}"
      "@loader_path/../lib"
      "@loader_path/../Frameworks"
      "${QT_FRAMEWORKS_DIR}"
    )
  endif()
elseif(LINUX)
  set(CMAKE_INSTALL_RPATH
    "$ORIGIN"
    "$ORIGIN/../"
    "$ORIGIN/../../"
    "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}"
  )
elseif(UNIX)
  set(CMAKE_INSTALL_RPATH "$ORIGIN:$ORIGIN/../:$ORIGIN/../../")
endif()

## ========================================================
## Tests
## ========================================================
SET(TULIP_BUILD_TESTS OFF CACHE BOOL "Do you want to build the unit tests (target called 'test') ? [OFF|ON]")

## ========================================================
## Create library/tulip/include/tulip/TulipRelease.h based on TulipRelease.h.in
## ========================================================
string(REGEX MATCH "^(Release|RelWithDebInfo)$" TULIP_BUILD_RELEASE "${CMAKE_BUILD_TYPE}")
configure_file("library/tulip-core/include/tulip/TulipRelease.h.in" "${CMAKE_CURRENT_BINARY_DIR}/library/tulip-core/include/tulip/TulipRelease.h")

## ========================================================
## Configure file for uninstall target
## ========================================================
CONFIGURE_FILE("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmake_uninstall.cmake.in" "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake" @ONLY)
ADD_CUSTOM_TARGET(uninstall COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake VERBATIM)

ADD_SUBDIRECTORY(thirdparty)
ADD_SUBDIRECTORY(library)
ADD_SUBDIRECTORY(plugins)
IF(NOT TULIP_BUILD_CORE_ONLY)
    ADD_SUBDIRECTORY(doc)
    install(DIRECTORY textures/ DESTINATION ${TulipBitmapInstallDir}/ COMPONENT tulip_textures
        PATTERN "headerlogo.bmp" EXCLUDE)
    ADD_SUBDIRECTORY(externalplugins)
    ADD_SUBDIRECTORY(software)
ENDIF(NOT TULIP_BUILD_CORE_ONLY)

IF(TULIP_BUILD_TESTS)
  INCLUDE(CTest)
  IF(CMAKE_CONFIGURATION_TYPES)
    ADD_CUSTOM_TARGET(runTests COMMAND ${CMAKE_CTEST_COMMAND} --force-new-ctest-process --output-on-failure --build-config "$<CONFIGURATION>")
  ELSE(CMAKE_CONFIGURATION_TYPES)
    ADD_CUSTOM_TARGET(runTests COMMAND ${CMAKE_CTEST_COMMAND} --force-new-ctest-process --output-on-failure)
  ENDIF(CMAKE_CONFIGURATION_TYPES)
  ADD_SUBDIRECTORY(tests)
ENDIF(TULIP_BUILD_TESTS)

INSTALL(FILES AUTHORS
              COPYING.LESSER
        DESTINATION ${TulipShareInstallDir})

if(OpenMP_FOUND)
  set(TULIP_WITH_OPENMP TRUE)
else()
  set(TULIP_WITH_OPENMP FALSE)
endif()

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TULIPConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/TULIPConfig.cmake"
  @ONLY
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/TULIPConfig.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/TULIP"
)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/TULIPConfigVersion.cmake"
  COMPATIBILITY SameMajorVersion
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/TULIPConfigVersion.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/TULIP"
)

IF(NOT TULIP_BUILD_CORE_ONLY)
    ADD_SUBDIRECTORY(bundlers)
    IF(WIN32)
      GET_FILENAME_COMPONENT(NSIS_PATH "[HKEY_LOCAL_MACHINE\\SOFTWARE\\NSIS]" ABSOLUTE)
      STRING(COMPARE EQUAL "${NSIS_PATH}" "" NSIS_PATH_EMPTY)
      IF(NSIS_PATH_EMPTY)
	GET_FILENAME_COMPONENT(NSIS_PATH "[HKEY_LOCAL_MACHINE\\SOFTWARE\\Wow6432Node\\NSIS]" ABSOLUTE)
	STRING(COMPARE EQUAL "${NSIS_PATH}" "" NSIS_PATH_EMPTY)
      ENDIF(NSIS_PATH_EMPTY)

      IF(NOT NSIS_PATH_EMPTY)

	IF(EXISTS "${NSIS_PATH}/Plugins/inetc.dll" OR EXISTS "${NSIS_PATH}/Plugins/x86-ansi/inetc.dll")

          STRING(REPLACE "/" "\\" NSIS_PATH "${NSIS_PATH}")
          STRING(REPLACE "/" "\\" BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}")
          STRING(REPLACE "/" "\\" TLP_DIR "${CMAKE_INSTALL_PREFIX}")
          STRING(REPLACE "/" "\\" QTX_PLUGINS_DIR "${QT_PLUGINS_DIR}")

          IF(TulipBuildIsRelease)
            SET(DEBUG_MODE "FALSE")
          ELSE(TulipBuildIsRelease)
            SET(DEBUG_MODE "TRUE")
          ENDIF(TulipBuildIsRelease)

          ADD_CUSTOM_TARGET(bundle
                            COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_install.cmake
                            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/bundlers/win/win_bundle.bat ${CMAKE_CURRENT_BINARY_DIR}/bundlers/win/win_bundle.bat
                            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/bundlers/win/FileAssociation.nsh ${CMAKE_CURRENT_BINARY_DIR}/FileAssociation.nsh
                            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/COPYING.LESSER ${CMAKE_CURRENT_BINARY_DIR}/bundlers/win/COPYING.LESSER
                            COMMAND cmd //C win_bundle.bat \"${NSIS_PATH}\" \"${TLP_DIR}\" \"${BINARY_DIR}\" "WITH_PYTHON" ${DEBUG_MODE}
                            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bundlers/win)

           ADD_CUSTOM_TARGET(no_python_bundle
                            COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_install.cmake
                            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/bundlers/win/win_bundle.bat ${CMAKE_CURRENT_BINARY_DIR}/bundlers/win/win_bundle.bat
                            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/bundlers/win/FileAssociation.nsh ${CMAKE_CURRENT_BINARY_DIR}/FileAssociation.nsh
                            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/COPYING.LESSER ${CMAKE_CURRENT_BINARY_DIR}/bundlers/win/COPYING.LESSER
                            COMMAND cmd //C win_bundle.bat \"${NSIS_PATH}\" \"${TLP_DIR}\" \"${BINARY_DIR}\" "WITHOUT_PYTHON" ${DEBUG_MODE}
                            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bundlers/win)

        ELSE(EXISTS "${NSIS_PATH}/Plugins/inetc.dll" OR EXISTS "${NSIS_PATH}/Plugins/x86-ansi/inetc.dll")

          MESSAGE("NSIS Inetc plugin is required to build the Tulip installer.")
          MESSAGE("Extract ${CMAKE_CURRENT_SOURCE_DIR}/bundlers/win/Inetc.zip in ${NSIS_PATH}.")

        ENDIF(EXISTS "${NSIS_PATH}/Plugins/inetc.dll" OR EXISTS "${NSIS_PATH}/Plugins/x86-ansi/inetc.dll")

      ELSE(NOT NSIS_PATH_EMPTY)

	MESSAGE("Nullsoft Scriptable Install System is not installed on your system")
	MESSAGE("Tulip installer can not be generated without Nullsoft NSIS.")

      ENDIF(NOT NSIS_PATH_EMPTY)

    ENDIF(WIN32)

    IF(APPLE)

      SET(TULIP_PYTHON_BUNDLE ON)
      CONFIGURE_FILE("${CMAKE_CURRENT_SOURCE_DIR}/bundlers/mac/mac_bundle.sh.in" "${CMAKE_CURRENT_BINARY_DIR}/bundlers/mac/mac_bundle.sh" @ONLY)
      ADD_CUSTOM_TARGET(bundle
                        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_install.cmake
                        COMMAND sh mac_bundle.sh ${CMAKE_CURRENT_BINARY_DIR}
                        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bundlers/mac)
      SET(TULIP_PYTHON_BUNDLE OFF)
      CONFIGURE_FILE("${CMAKE_CURRENT_SOURCE_DIR}/bundlers/mac/mac_bundle.sh.in" "${CMAKE_CURRENT_BINARY_DIR}/bundlers/mac/mac_no_python_bundle.sh" @ONLY)
      ADD_CUSTOM_TARGET(no_python_bundle
                        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_install.cmake
                        COMMAND sh mac_no_python_bundle.sh ${CMAKE_CURRENT_BINARY_DIR}
                        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bundlers/mac)

    ENDIF(APPLE)

    IF(LINUX)
      CONFIGURE_FILE("${CMAKE_CURRENT_SOURCE_DIR}/bundlers/linux/make_appimage_bundle.sh.in" "${CMAKE_CURRENT_BINARY_DIR}/bundlers/linux/make_appimage_bundle.sh" @ONLY)
    ENDIF(LINUX)

  ELSE(NOT TULIP_BUILD_CORE_ONLY)

    IF(LINUX)
      # generate script to make a tar archive of minimal set of tulip core files
      SET(make_tar_file ${PROJECT_BINARY_DIR}/tar-tulip-${Tulip_VERSION}-corefiles.sh)
      EXECUTE_PROCESS(COMMAND rm ${make_tar_file} OUTPUT_QUIET ERROR_QUIET)
      EXECUTE_PROCESS(COMMAND echo "#!/bin/sh
if [ $# -eq 0 ]; then
TAR_FILE=${PROJECT_BINARY_DIR}/tulip-${Tulip_VERSION}-corefiles.tar.gz
else
TAR_FILE=$1
fi
cd ${PROJECT_SOURCE_DIR}
tar zcvf \${TAR_FILE} $ENV{CORE_FILES}
echo archive \${TAR_FILE} successfully generated" OUTPUT_FILE ${make_tar_file})

    MESSAGE(STATUS "${make_tar_file} successfully generated")
  ENDIF(LINUX)

ENDIF(NOT TULIP_BUILD_CORE_ONLY)

add_feature_info("Tulip ${Tulip_VERSION}" Tulip_VERSION "Build type: ${CMAKE_BUILD_TYPE}, Prefix: ${CMAKE_INSTALL_PREFIX}")
add_feature_info("CMake ${CMAKE_VERSION}" CMAKE_VERSION "Build system generator: ${CMAKE_GENERATOR}")

feature_summary(WHAT ALL INCLUDE_QUIET_PACKAGES FATAL_ON_MISSING_REQUIRED_PACKAGES)
