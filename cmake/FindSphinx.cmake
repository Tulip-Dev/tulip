# Find the Sphinx documentation generator
# Sets:
#   Sphinx_FOUND
#   Sphinx_VERSION
#   SPHINX_EXECUTABLE

if(NOT Python_EXECUTABLE)
  message(FATAL_ERROR "FindSphinx requires Python_EXECUTABLE to be set.")
endif()

execute_process(
  COMMAND "${Python_EXECUTABLE}" -c
  "import os, sys, sysconfig; dirs = [sysconfig.get_path('scripts'), sysconfig.get_path('scripts', 'nt_user'), os.path.join(os.path.dirname(sys.executable), 'Scripts')]; print(';'.join(d.replace(os.sep, '/') for d in dirs if d))"
  OUTPUT_VARIABLE _py_scripts_dirs
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

find_program(SPHINX_EXECUTABLE
  NAMES sphinx-build sphinx-build3
  HINTS ${_py_scripts_dirs}
  NO_DEFAULT_PATH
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
