configure_file(
                                                         "${CMAKE_CURRENT_SOURCE_DIR}/conf.py.in"
                                                         "${CMAKE_CURRENT_BINARY_DIR}/conf.py"
                                                         @ONLY
)

# Copy helper .py files into the build directory without polluting the source tree with __pycache__
file(GLOB _sphinx_py_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.py")
foreach(_py_file IN LISTS _sphinx_py_files)
                                                         cmake_path(GET _py_file FILENAME _py_filename)
                                                         configure_file("${_py_file}" "${CMAKE_CURRENT_BINARY_DIR}/${_py_filename}" COPYONLY)
endforeach()

# Pass CMAKE_LIBRARY_PATH as a comma-separated string so all entries survive -D CLI forwarding
string(REPLACE ";" "," _library_path_str "${CMAKE_LIBRARY_PATH}")
if(CMAKE_GENERATOR MATCHES "MSYS")
                                                         file(TO_CMAKE_PATH "${_library_path_str}" _library_path_str)
endif()

# Resolve Qt6 DLL directory cleanly from imported target (replaces legacy QT_BINARY_DIR)
set(_qt_bin_dir "")
if(TARGET Qt6::Core)
                                                         set(_qt_bin_dir "$<TARGET_FILE_DIR:Qt6::Core>")
endif()

add_custom_target(pythonBindingsDoc ALL
                                                         COMMAND "${CMAKE_COMMAND}"
                                                         -DSPHINX_EXECUTABLE=${SPHINX_EXECUTABLE}
                                                         -DPython_EXECUTABLE=${Python_EXECUTABLE}
                                                         -DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}
                                                         -DBIN_DIR=${CMAKE_CURRENT_BINARY_DIR}
                                                         -DTULIP_SOURCE_DIR=${PROJECT_SOURCE_DIR}
                                                         -DTULIP_BUILD_DIR=${PROJECT_BINARY_DIR}
                                                         -DTULIP_PYTHON_NATIVE_FOLDER=${TULIP_PYTHON_NATIVE_FOLDER}
                                                         -DQT_BIN_DIR=${_qt_bin_dir}
                                                         -DAPPLE=${APPLE}
                                                         -DWIN32=${WIN32}
                                                         -DCMAKE_LIBRARY_PATH=${_library_path_str}
                                                         -P "${CMAKE_CURRENT_SOURCE_DIR}/genSphinxDoc.cmake"
                                                         WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
                                                         DEPENDS
                                                                ${LibTulipCorePythonBindingsName}
                                                                ${LibTulipGUIPythonBindingsName}
                                                                ${TULIP_PLUGIN_TARGETS}
                                                                copyTulipPythonPlugins
                                                                copyTulipPluginsPyInBuild
                                                         COMMENT "Generating Tulip Python API documentation with Sphinx"
                                                         VERBATIM
)

set_directory_properties(PROPERTIES ADDITIONAL_CLEAN_FILES "html;doctrees")

install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/html"
                                                         DESTINATION "${CMAKE_INSTALL_DOCDIR}/tulip-python"
                                                         COMPONENT tulip_python_doc
                                                         OPTIONAL
)
