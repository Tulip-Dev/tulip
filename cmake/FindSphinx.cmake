# Find the Sphinx documentation generator
# Sets:
#   SPHINX_FOUND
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

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Sphinx
  REQUIRED_VARS SPHINX_EXECUTABLE
)

mark_as_advanced(SPHINX_EXECUTABLE)
