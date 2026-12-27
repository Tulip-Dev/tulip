include_guard(GLOBAL)

set(PYTHON_VERSION_NO_DOT "${Python_VERSION_MAJOR}${Python_VERSION_MINOR}")
set(PYTHON_VERSION "${Python_VERSION_MAJOR}.${Python_VERSION_MINOR}")
set(TulipPythonModulesInstallDir "${CMAKE_INSTALL_PREFIX}/${TulipLibInstallDir}/tulip/python")

cmake_path(GET Python_EXECUTABLE PARENT_PATH PYTHON_HOME_PATH)

# Ensure proper detection of Python bundles (Python.org, MacPorts, Homebrew) on macOS
if(APPLE AND NOT Python_EXECUTABLE MATCHES "^/usr/bin/python")
  cmake_path(GET PYTHON_HOME_PATH PARENT_PATH _python_framework_root)
  list(PREPEND CMAKE_PREFIX_PATH "${_python_framework_root}")

  if(EXISTS "${_python_framework_root}/Headers")
    set(Python_INCLUDE_DIRS "${_python_framework_root}/Headers" CACHE PATH "" FORCE)
  endif()
endif()

# Invoke SIP via the active Python interpreter to avoid PATH mismatches
set(SIP_BUILD "${Python_EXECUTABLE}" -m sipbuild.tools.build)
set(SIP_MODULE_PROG "${Python_EXECUTABLE}" -m sipbuild.tools.module)
set(SIP_VERSION 6.10)

execute_process(
  COMMAND ${SIP_BUILD} --version
  RESULT_VARIABLE _sip_exit_code
  OUTPUT_VARIABLE SIP_MODULE_OUTPUT
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET
)

if(NOT _sip_exit_code EQUAL 0)
  message(FATAL_ERROR
    "The \"sip\" Python package is not installed. Please install it using:\n"
    "  \"${Python_EXECUTABLE}\" -m pip install \"sip>=${SIP_VERSION}\""
  )
endif()

if(SIP_MODULE_OUTPUT VERSION_LESS SIP_VERSION)
  message(FATAL_ERROR
    "SIP Python package at least version ${SIP_VERSION} not found "
    "(found ${SIP_MODULE_OUTPUT} using ${Python_EXECUTABLE})."
  )
endif()

add_feature_info("SIP ${SIP_MODULE_OUTPUT}" SIP_MODULE_OUTPUT "Bindings generator (required >= ${SIP_VERSION})")

##########################################################
if(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  set(TULIP_PYTHON_WHEEL_NAME "tulip-python")
  string(REPLACE "-" "_" TULIP_PYTHON_WHEEL_NAME_ "${TULIP_PYTHON_WHEEL_NAME}")

  if(WIN32)
    set(WHEEL_INSTALL_PATH "\\")
  else()
    set(WHEEL_INSTALL_PATH "/")
  endif()

  if(NOT TULIP_WHEELS_PREFIX)
    set(TULIP_WHEELS_PREFIX "${TULIP_PYTHON_ROOT_FOLDER}/dist")
  endif()

  # Fast check for the 'build' Python package
  execute_process(
    COMMAND "${Python_EXECUTABLE}" -c "import build"
    RESULT_VARIABLE _build_exit_code
    OUTPUT_QUIET
    ERROR_QUIET
  )
  if(NOT _build_exit_code EQUAL 0)
    message(FATAL_ERROR
      "The \"build\" Python package is not installed. Please install it using:\n"
      "  \"${Python_EXECUTABLE}\" -m pip install build"
    )
  endif()

  add_custom_target(wheel
    COMMAND "${Python_EXECUTABLE}" -m build --wheel
    WORKING_DIRECTORY "${TULIP_PYTHON_ROOT_FOLDER}"
    COMMENT "Building ${TULIP_PYTHON_WHEEL_NAME} wheel"
  )

  # Repair wheel on Linux (manylinux x86_64)
  if(LINUX)
    find_program(AUDITWHEEL_CMD auditwheel REQUIRED)
    set(TULIP_PYTHON_WHEEL_FILE "${TULIP_PYTHON_WHEEL_NAME_}-${Tulip_VERSION}-cp${PYTHON_VERSION_NO_DOT}-cp${PYTHON_VERSION_NO_DOT}-linux_x86_64.whl")

    add_custom_command(TARGET wheel POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E env "LD_LIBRARY_PATH=${Qhull_LIBDIR}:$ENV{LD_LIBRARY_PATH}"
      "${AUDITWHEEL_CMD}" repair -L native -w "${TULIP_WHEELS_PREFIX}" "./dist/${TULIP_PYTHON_WHEEL_FILE}"
      WORKING_DIRECTORY "${TULIP_PYTHON_ROOT_FOLDER}"
      COMMENT "Repairing ${TULIP_PYTHON_WHEEL_NAME} wheel with auditwheel"
      VERBATIM
    )
  endif()

  # Helper paths for delvewheel (Windows) and delocate-wheel (macOS)
  if(WIN32 OR APPLE)
    cmake_path(GET Python_EXECUTABLE PARENT_PATH _py_exe_dir)
    execute_process(
      COMMAND "${Python_EXECUTABLE}" -m site --user-base
      OUTPUT_VARIABLE _user_base_dir
      OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(WIN32)
      set(_wheel_tool_hints "${_user_base_dir}/../Scripts" "${_py_exe_dir}/Scripts")
    else()
      set(_wheel_tool_hints "${_user_base_dir}/bin" "${_py_exe_dir}")
    endif()
    file(TO_NATIVE_PATH "${TULIP_WHEELS_PREFIX}" TULIP_WHEELS_PREFIX)
  endif()

  # Repair wheel on Windows
  if(WIN32)
    find_program(DELVEWHEEL_CMD delvewheel HINTS ${_wheel_tool_hints} REQUIRED)
    set(TULIP_PYTHON_WHEEL_FILE "${TULIP_PYTHON_WHEEL_NAME_}-${Tulip_VERSION}-cp${PYTHON_VERSION_NO_DOT}-${Python_SOABI}.whl")

    add_custom_command(TARGET wheel POST_BUILD
      # --ignore-existing prevents delvewheel from bundling libtulip-core-x.dll twice
      COMMAND "${DELVEWHEEL_CMD}" repair -v --ignore-existing
      --add-path "${TULIP_PYTHON_NATIVE_FOLDER}"
      --wheel-dir "${TULIP_WHEELS_PREFIX}"
      "./dist/${TULIP_PYTHON_WHEEL_FILE}"
      WORKING_DIRECTORY "${TULIP_PYTHON_ROOT_FOLDER}"
      COMMENT "Repairing ${TULIP_PYTHON_WHEEL_NAME} wheel with delvewheel"
      VERBATIM
    )
  endif()

  # Repair wheel on macOS
  if(APPLE)
    find_program(DELOCATE_CMD delocate-wheel HINTS ${_wheel_tool_hints} REQUIRED)

    if(CMAKE_OSX_ARCHITECTURES)
      set(_macos_arch "${CMAKE_OSX_ARCHITECTURES}")
    else()
      set(_macos_arch "${CMAKE_HOST_SYSTEM_PROCESSOR}")
    endif()

    execute_process(
      COMMAND sw_vers -productVersion
      OUTPUT_VARIABLE _macos_ver
      OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    string(REGEX MATCH "^[0-9]+\\.[0-9]+" _macos_ver "${_macos_ver}")
    string(REPLACE "." "_" _macos_ver "${_macos_ver}")

    set(TULIP_PYTHON_WHEEL_FILE "${TULIP_PYTHON_WHEEL_NAME_}-${Tulip_VERSION}-cp${PYTHON_VERSION_NO_DOT}-cp${PYTHON_VERSION_NO_DOT}-macosx_${_macos_ver}_${_macos_arch}.whl")

    add_custom_command(TARGET wheel POST_BUILD
      COMMAND bash -c "mv ./dist/${TULIP_PYTHON_WHEEL_NAME_}-${Tulip_VERSION}-cp${PYTHON_VERSION_NO_DOT}-*.whl ./dist/${TULIP_PYTHON_WHEEL_FILE}"
      COMMAND "${DELOCATE_CMD}" "./dist/${TULIP_PYTHON_WHEEL_FILE}" -w "${TULIP_WHEELS_PREFIX}"
      WORKING_DIRECTORY "${TULIP_PYTHON_ROOT_FOLDER}"
      COMMENT "Repairing ${TULIP_PYTHON_WHEEL_NAME} wheel with delocate-wheel"
      VERBATIM
    )
  endif()
endif()
#####################################

set(SIP_MODULE "tulip.native.sip")
string(REPLACE "." "_" SIP_MODULE_ "${SIP_MODULE}")
set(SIP_LIB sip)
set(SIP_INCLUDE_DIR "${PROJECT_BINARY_DIR}/thirdparty/sip")

file(MAKE_DIRECTORY "${SIP_INCLUDE_DIR}")
execute_process(
  COMMAND ${SIP_MODULE_PROG} --sdist --target-dir "${SIP_INCLUDE_DIR}" "${SIP_MODULE}"
  COMMAND_ERROR_IS_FATAL ANY
)

file(GLOB SIP_DIST LIST_DIRECTORIES false "${SIP_INCLUDE_DIR}/${SIP_MODULE_}-*.tar.gz")
list(SORT SIP_DIST)
list(GET SIP_DIST -1 SIP_DIST)

string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" SIP_API_FULL "${SIP_DIST}")
set(SIP_H_DIR "${SIP_INCLUDE_DIR}/${SIP_MODULE_}-${SIP_API_FULL}")

file(ARCHIVE_EXTRACT
  INPUT "${SIP_DIST}"
  DESTINATION "${SIP_INCLUDE_DIR}"
  PATTERNS "*.c" "*.h"
)

# Expose SIP headers as a clean INTERFACE target for tulip-gui and tulip-python
if(NOT TARGET SIP::SIP)
  add_library(SIP::SIP INTERFACE IMPORTED)
  set_target_properties(SIP::SIP PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${SIP_H_DIR}"
  )
endif()

##########################################################
# Compile the SIP module directly with CMake instead of pip
file(GLOB SIP_PYTHON_MODULE_SRC "${SIP_H_DIR}/*.c")

Python_add_library(${SIP_LIB} MODULE WITH_SOABI ${SIP_PYTHON_MODULE_SRC})
target_include_directories(${SIP_LIB} PRIVATE "${SIP_H_DIR}")
target_compile_definitions(${SIP_LIB} PRIVATE "DYNAMIC_ANNOTATIONS_ENABLED=1")
target_compile_options(${SIP_LIB} PRIVATE -w)

set_target_properties(${SIP_LIB} PROPERTIES
  OUTPUT_NAME sip
  LIBRARY_OUTPUT_DIRECTORY "$<1:${TULIP_PYTHON_NATIVE_FOLDER}>"
  RUNTIME_OUTPUT_DIRECTORY "$<1:${TULIP_PYTHON_NATIVE_FOLDER}>"
)
IF(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  ADD_DEPENDENCIES(wheel ${SIP_LIB})
ENDIF(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)

TULIP_INSTALL_PYTHON_FILES(tulip/native ${SIP_LIB})
