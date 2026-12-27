add_core_files(.)

set(TULIP_SIP_FILES
  "${CMAKE_CURRENT_SOURCE_DIR}/AcyclicTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/AbstractProperty.sip.in"
  "${CMAKE_CURRENT_SOURCE_DIR}/Algorithm.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/BiconnectedTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/BooleanPropertySpecific.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/BoundingBox.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/ColorScale.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Color.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/ConnectedTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/ConvexHull.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/DataSet.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Delaunay.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/DoublePropertySpecific.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/DrawingTools.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Edge.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/ExportModule.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Graph.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/GraphEvent.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/GraphProperty.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/GraphMeasure.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/GraphTools.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/ImportModule.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/IntegerPropertySpecific.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Iterator.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/LayoutPropertySpecific.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/MapIterator.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Matrix.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/tulip.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Node.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/NumericProperty.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Observable.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/OuterPlanarTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PlanarityTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PluginContext.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PluginLoader.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PluginProgress.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Plugin.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PropertyAlgorithm.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PropertyEvent.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PropertyInterface.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/PropertyProxy.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/SimpleTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/SizePropertySpecific.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Size.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/StringCollection.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/TlpTools.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/TreeTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/TriconnectedTest.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/TulipViewSettings.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/Vector.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/WithDependency.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/WithParameter.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/stl.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_vector.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_string.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_set.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_pair.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_ostream.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_map.sip"
  "${CMAKE_CURRENT_SOURCE_DIR}/../stl/std_list.sip"
  CACHE INTERNAL ""
)

set(_sip_parts 0 1 2 3 4 5 6 7 8 9 10 11)
list(TRANSFORM _sip_parts PREPEND "${CMAKE_CURRENT_BINARY_DIR}/build/_tulip/sip_tulippart")
list(TRANSFORM _sip_parts APPEND ".cpp")

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/pyproject.toml.in"
  "${CMAKE_CURRENT_BINARY_DIR}/pyproject.toml"
  @ONLY
)

add_custom_command(
  OUTPUT ${_sip_parts} "${CMAKE_CURRENT_BINARY_DIR}/build/tulip.api"
  COMMAND "${CMAKE_COMMAND}" -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR} -DBINARY_DIR=${CMAKE_CURRENT_BINARY_DIR} -P "${CMAKE_CURRENT_SOURCE_DIR}/generatePropertiesBindings.cmake"
  COMMAND ${SIP_BUILD} --verbose --protected-is-public --concatenate 12 --api-dir "${CMAKE_CURRENT_BINARY_DIR}"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS
    ${TULIP_SIP_FILES}
    "${CMAKE_CURRENT_SOURCE_DIR}/../../include/tulip/PythonCppTypesConverter.h"
  COMMENT "Generating Python bindings and API file for libtulip"
  VERBATIM
)

Python_add_library(${LibTulipCorePythonBindingsName} MODULE WITH_SOABI
  ${_sip_parts}
  "${CMAKE_CURRENT_SOURCE_DIR}/../../src/PythonCppTypesConverter.cpp"
)

if(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  add_dependencies(wheel ${LibTulipCorePythonBindingsName})
endif()

target_compile_definitions(${LibTulipCorePythonBindingsName} PRIVATE
  $<$<BOOL:${WIN32}>:DLL_TULIP_PYTHON>
  "protected=public"
  "SIP_PROTECTED_IS_PUBLIC"
  "DYNAMIC_ANNOTATIONS_ENABLED=1"
)

target_compile_options(${LibTulipCorePythonBindingsName} PRIVATE -w)

target_include_directories(${LibTulipCorePythonBindingsName} PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/build"
  ${TulipCoreBuildInclude}
  ${TulipCoreInclude}
  ${TulipPythonInclude}
)

target_link_libraries(${LibTulipCorePythonBindingsName} PRIVATE
  ${LibTulipCoreName}
  SIP::SIP
)

set_target_properties(${LibTulipCorePythonBindingsName} PROPERTIES
  PREFIX "_"
  OUTPUT_NAME tulip
  LIBRARY_OUTPUT_DIRECTORY "$<1:${TULIP_PYTHON_NATIVE_FOLDER}>"
  RUNTIME_OUTPUT_DIRECTORY "$<1:${TULIP_PYTHON_NATIVE_FOLDER}>"
)

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/__init__.py.in"
  "${TULIP_PYTHON_FOLDER}/__init__.py"
  @ONLY
)

if(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/packaging/pyproject.toml.in" "${TULIP_PYTHON_FOLDER}/../pyproject.toml" @ONLY)
  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/packaging/setup.py" "${TULIP_PYTHON_FOLDER}/../setup.py" COPYONLY)
  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/packaging/README.rst" "${TULIP_PYTHON_FOLDER}/../README.rst" COPYONLY)
endif()

# Configure install RPATH so the tulip module can be imported without LD_LIBRARY_PATH / DYLD_LIBRARY_PATH
file(RELATIVE_PATH TulipLibsInstallRelPath "${TulipPythonModulesInstallDir}/tulip/native" "${CMAKE_INSTALL_PREFIX}/${TulipLibInstallDir}")

if(APPLE AND NOT TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  set_property(TARGET ${LibTulipCorePythonBindingsName} APPEND PROPERTY
    INSTALL_RPATH "@loader_path/${TulipLibsInstallRelPath}" "@loader_path/../../../../Frameworks"
  )
elseif(LINUX AND NOT TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  set_property(TARGET ${LibTulipCorePythonBindingsName} APPEND PROPERTY
    INSTALL_RPATH "$ORIGIN/${TulipLibsInstallRelPath}"
  )
endif()

# On macOS wheel builds, allow dynamic lookup of Python symbols across Python.org and system Python
if(APPLE AND TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  target_link_options(${LibTulipCorePythonBindingsName} PRIVATE "LINKER:-undefined,dynamic_lookup")
endif()

tulip_install_python_files(tulip "${TULIP_PYTHON_FOLDER}/__init__.py")
tulip_install_python_files(tulip/native ${LibTulipCorePythonBindingsName})

if(NOT TULIP_BUILD_CORE_ONLY)
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/build/tulip.api"
    DESTINATION "${TulipShareInstallDir}/apiFiles"
    COMPONENT tulip_python
  )

  set(_python_api_file "${CMAKE_CURRENT_BINARY_DIR}/build/Python-${PYTHON_VERSION}.api")
  add_custom_command(
    OUTPUT "${_python_api_file}"
    COMMAND "${Python_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/gen_python_api.py" "${_python_api_file}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/gen_python_api.py"
    COMMENT "Generating Python-${PYTHON_VERSION}.api for code completion"
    VERBATIM
  )
  add_custom_target(generate_python_api ALL DEPENDS "${_python_api_file}")

  install(FILES "${_python_api_file}"
    DESTINATION "${TulipShareInstallDir}/apiFiles"
    COMPONENT tulip_python
  )
endif()

set_directory_properties(PROPERTIES ADDITIONAL_CLEAN_FILES
  "build;tulip_module;BooleanProperty.sip;ColorProperty.sip;DoubleProperty.sip;IntegerProperty.sip;LayoutProperty.sip;SizeProperty.sip;StringProperty.sip"
)
