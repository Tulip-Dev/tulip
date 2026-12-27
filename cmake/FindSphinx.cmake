# Find the Sphinx documentation generator
# Sets:
#   Sphinx_FOUND
#   Sphinx_VERSION
#   SPHINX_EXECUTABLE

set(_sphinx_hints)
if(Python_EXECUTABLE)
  cmake_path(GET Python_EXECUTABLE PARENT_PATH _py_bin_dir)
  if(WIN32)
    list(APPEND _sphinx_hints "${_py_bin_dir}/Scripts" "${_py_bin_dir}")
  else()
    list(APPEND _sphinx_hints "${_py_bin_dir}" "$ENV{HOME}/.local/bin")
  endif()
endif()

find_program(SPHINX_EXECUTABLE
  NAMES sphinx-build sphinx-build3
  HINTS ${_sphinx_hints}
  PATHS /usr/share/sphinx/scripts/python3
  DOC "Sphinx documentation generator"
)

if(SPHINX_EXECUTABLE AND NOT Sphinx_VERSION)
  execute_process(
    COMMAND "${SPHINX_EXECUTABLE}" --version
    OUTPUT_VARIABLE _sphinx_ver_out
    ERROR_VARIABLE _sphinx_ver_err
    RESULT_VARIABLE _sphinx_ver_res
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_STRIP_TRAILING_WHITESPACE
  )
  if(_sphinx_ver_res EQUAL 0)
    string(REGEX MATCH "[0-9]+\\.[0-9]+(\\.[0-9]+)?" Sphinx_VERSION "${_sphinx_ver_out}${_sphinx_ver_err}")
  endif()
endif()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Sphinx
  REQUIRED_VARS SPHINX_EXECUTABLE
  VERSION_VAR Sphinx_VERSION
)

mark_as_advanced(SPHINX_EXECUTABLE)
