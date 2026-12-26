# Restore CMAKE_LIBRARY_PATH list from comma-separated CLI argument
string(REPLACE "," ";" CMAKE_LIBRARY_PATH "${CMAKE_LIBRARY_PATH}")

# On Windows, add all DLL dependency folders to PATH so Python can import Tulip modules
if(WIN32)
                         set(DEPENDENCIES_PATHS
                                                  "${TULIP_BUILD_DIR}/library/tulip-core/src"
                                                  "${TULIP_BUILD_DIR}/library/tulip-gui/src"
                                                  "${TULIP_BUILD_DIR}/library/tulip-ogl/src"
                                                  "${TULIP_BUILD_DIR}/library/tulip-ogdf/src"
                                                  "${TULIP_BUILD_DIR}/library/tulip-python/src"
                                                  "${TULIP_BUILD_DIR}/thirdparty/gzstream"
                                                  "${TULIP_BUILD_DIR}/thirdparty/ftgl"
                                                  "${TULIP_BUILD_DIR}/thirdparty/OGDF"
                                                  "${TULIP_BUILD_DIR}/thirdparty/libtess2"
                                                  ${CMAKE_LIBRARY_PATH}
                                                  "${QT_BIN_DIR}"
                         )
                         cmake_path(CONVERT "${DEPENDENCIES_PATHS}" TO_NATIVE_PATH_LIST DEPENDENCIES_PATHS NORMALIZE)
                         set(ENV{PATH} "${DEPENDENCIES_PATHS};$ENV{PATH}")
                         set(ENV{QT_QPA_PLATFORM_PLUGIN_PATH} "${QT_BIN_DIR}/../plugins/platforms")
endif()

# Configure PYTHONPATH so Sphinx can import tulip, tulipgui, and the compiled sip module
set(PYTHON_PATHS
                         "${TULIP_PYTHON_NATIVE_FOLDER}"
                         "${TULIP_BUILD_DIR}/library/tulip-python/bindings/tulip-core/tulip_module"
                         "${TULIP_BUILD_DIR}/library/tulip-python/bindings/tulip-gui/tulipgui_module"
                         "${TULIP_BUILD_DIR}/library/tulip-python/modules"
                         "${SRC_DIR}"
)
cmake_path(CONVERT "${PYTHON_PATHS}" TO_NATIVE_PATH_LIST PYTHON_PATHS NORMALIZE)
set(ENV{PYTHONPATH} "${PYTHON_PATHS}")

set(ENV{TULIP_BUILD_DIR} "${TULIP_BUILD_DIR}")
set(ENV{TULIP_SOURCE_DIR} "${TULIP_SOURCE_DIR}")
set(ENV{TULIP_PYTHON_PLUGINS_DIR} "${TULIP_BUILD_DIR}/library/tulip-python/bindings/tulip-core/tulip_module/tulip/plugins")
set(ENV{TULIPGUI_PYTHON_PLUGINS_DIR} "${TULIP_BUILD_DIR}/library/tulip-python/bindings/tulip-gui/tulipgui_module/tulipgui/plugins")

# Ensure UTF-8 locale on macOS
if(APPLE)
                         set(ENV{LC_ALL} "en_US.UTF-8")
endif()

# Generate Tulip plugins documentation file from embedded plugins metadata
execute_process(
                         COMMAND "${Python_EXECUTABLE}" "${BIN_DIR}/gen_plugins_doc.py"
                         WORKING_DIRECTORY "${BIN_DIR}"
                         COMMAND_ERROR_IS_FATAL ANY
)

# Generate the Sphinx HTML documentation
execute_process(
                         COMMAND "${SPHINX_EXECUTABLE}" -c "${BIN_DIR}" -b html -E -d "${BIN_DIR}/doctrees" "${SRC_DIR}" "${BIN_DIR}/html"
                         WORKING_DIRECTORY "${BIN_DIR}"
                         COMMAND_ERROR_IS_FATAL ANY
)
