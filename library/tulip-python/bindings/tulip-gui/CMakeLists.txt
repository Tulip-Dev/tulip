set(TULIP_GUI_SIP_FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/Interactor.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Module.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/View.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/GlMainView.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/NodeLinkDiagramComponent.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/TulipGui.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/ColorScalesManager.sip"
  CACHE INTERNAL ""
)

set(TULIPGUI_BINDINGS_DIR "${CMAKE_CURRENT_BINARY_DIR}/build/_tulipgui")
set(_sip_gui_parts 0 1 2 3)
list(TRANSFORM _sip_gui_parts PREPEND "${TULIPGUI_BINDINGS_DIR}/sip_tulipguipart")
list(TRANSFORM _sip_gui_parts APPEND ".cpp")

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/pyproject.toml.in"
  "${CMAKE_CURRENT_BINARY_DIR}/pyproject.toml"
  @ONLY
)

add_custom_command(
  OUTPUT ${_sip_gui_parts} "${CMAKE_CURRENT_BINARY_DIR}/build/tulipgui.api"
  COMMAND ${SIP_BUILD} --verbose --protected-is-public --concatenate 4 --api-dir "${CMAKE_CURRENT_BINARY_DIR}"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS ${TULIP_GUI_SIP_FILES} ${TULIP_SIP_FILES}
  COMMENT "Generating Python bindings and API file for libtulip-gui"
  VERBATIM
)

Python_add_library(${LibTulipGUIPythonBindingsName} MODULE WITH_SOABI ${_sip_gui_parts})

target_compile_definitions(${LibTulipGUIPythonBindingsName} PRIVATE
  "protected=public"
  "SIP_PROTECTED_IS_PUBLIC"
  "DYNAMIC_ANNOTATIONS_ENABLED=1"
)

target_compile_options(${LibTulipGUIPythonBindingsName} PRIVATE -w)

target_include_directories(${LibTulipGUIPythonBindingsName} PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/build"
  ${TulipGUIInclude}
  ${TulipCoreBuildInclude}
  ${TulipCoreInclude}
  ${TulipPythonInclude}
)

add_dependencies(${LibTulipGUIPythonBindingsName} ${LibTulipCorePythonBindingsName})

target_link_libraries(${LibTulipGUIPythonBindingsName} PRIVATE
  ${LibTulipCoreName}
  ${LibTulipGUIName}
  SIP::SIP
)

set_target_properties(${LibTulipGUIPythonBindingsName} PROPERTIES
  PREFIX "_"
  OUTPUT_NAME tulipgui
  LIBRARY_OUTPUT_DIRECTORY "$<1:${TULIPGUI_PYTHON_NATIVE_FOLDER}>"
  RUNTIME_OUTPUT_DIRECTORY "$<1:${TULIPGUI_PYTHON_NATIVE_FOLDER}>"
)

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/__init__.py.in"
  "${TULIPGUI_PYTHON_FOLDER}/__init__.py"
  @ONLY
)

# Configure install RPATH so the tulipgui module can be imported without LD_LIBRARY_PATH / DYLD_LIBRARY_PATH
file(RELATIVE_PATH TulipLibsInstallRelPath "${TulipPythonModulesInstallDir}/tulipgui/native" "${CMAKE_INSTALL_PREFIX}/${TulipLibInstallDir}")

if(APPLE)
  set_property(TARGET ${LibTulipGUIPythonBindingsName} APPEND PROPERTY
    INSTALL_RPATH "@loader_path/${TulipLibsInstallRelPath}" "@loader_path/../../../../Frameworks"
  )
elseif(LINUX)
  set_property(TARGET ${LibTulipGUIPythonBindingsName} APPEND PROPERTY
    INSTALL_RPATH "$ORIGIN/${TulipLibsInstallRelPath}"
  )
endif()

tulip_install_python_files(tulipgui "${TULIPGUI_PYTHON_FOLDER}/__init__.py")
tulip_install_python_files(tulipgui/native ${LibTulipGUIPythonBindingsName})

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/build/tulipgui.api"
  DESTINATION "${TulipShareInstallDir}/apiFiles"
  COMPONENT tulip_python
)

set_directory_properties(PROPERTIES ADDITIONAL_CLEAN_FILES "build;tulipgui_module")
