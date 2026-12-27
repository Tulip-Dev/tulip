configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/conf.py.in"
  "${CMAKE_CURRENT_BINARY_DIR}/conf.py"
  @ONLY
)

set(_sphinx_env)
if(APPLE)
  list(APPEND _sphinx_env "LC_ALL=en_US.UTF-8")
elseif(WIN32 AND CMAKE_LIBRARY_PATH)
  cmake_path(CONVERT "${CMAKE_LIBRARY_PATH}" TO_NATIVE_PATH_LIST _win_lib_path NORMALIZE)
  list(APPEND _sphinx_env "PATH=${_win_lib_path};$ENV{PATH}")
endif()

add_custom_target(devDoc ALL
  COMMAND "${CMAKE_COMMAND}" -E env ${_sphinx_env}
  "${SPHINX_EXECUTABLE}"
  -q
  -c "${CMAKE_CURRENT_BINARY_DIR}"
  -b html
  -E
  -d "${CMAKE_CURRENT_BINARY_DIR}/doctrees"
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_BINARY_DIR}/html"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  COMMENT "Generating Tulip developer documentation with Sphinx"
  VERBATIM
)

set_directory_properties(PROPERTIES ADDITIONAL_CLEAN_FILES "html;doctrees")

install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/html"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}/tulip-dev"
  COMPONENT tulip_dev_doc
  OPTIONAL
)
