add_core_files(CMakeLists.txt)

pkg_search_module(CppUnit REQUIRED IMPORTED_TARGET cppunit)
set_package_properties(CppUnit PROPERTIES
  DESCRIPTION "C++ unit testing framework"
  PURPOSE "Required to build and run C++ unit tests"
)

function(unit_test TEST_NAME)
  set(_test_srcs)
  foreach(_arg IN LISTS ARGN)
    if(_arg MATCHES "\\.cpp$")
      list(APPEND _test_srcs "${_arg}")
    endif()
  endforeach()

  if(_test_srcs)
    # C++ (CppUnit) test
    add_executable(${TEST_NAME} ${_test_srcs})
    target_include_directories(${TEST_NAME} PRIVATE
      "${PROJECT_SOURCE_DIR}/tests/include"
      "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_link_libraries(${TEST_NAME} PRIVATE
      ${LibTulipCoreName}
      ${LibTulipGUIName}
      PkgConfig::CppUnit
    )
    add_dependencies(runTests ${TEST_NAME})
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME} ${TEST_NAME})
    set(_target_for_dlls ${TEST_NAME})
  else()
    # Python (unittest) test
    list(GET ARGN 0 _python_test_module)
    configure_file(
      "${CMAKE_CURRENT_SOURCE_DIR}/${_python_test_module}.py"
      "${CMAKE_CURRENT_BINARY_DIR}/${_python_test_module}.py"
      COPYONLY
    )
    add_test(
      NAME ${TEST_NAME}
      COMMAND "${Python_EXECUTABLE}" -m unittest "${_python_test_module}"
      WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
    set(_target_for_dlls ${LibTulipGUIName})
  endif()

  set(_python_paths
    "${TULIP_PYTHON_NATIVE_FOLDER}"
    "${PROJECT_BINARY_DIR}/library/tulip-python/bindings/tulip-core/tulip_module"
    "${PROJECT_BINARY_DIR}/library/tulip-python/bindings/tulip-gui/tulipgui_module"
    "${PROJECT_BINARY_DIR}/library/tulip-python/modules"
  )
  cmake_path(CONVERT "${_python_paths}" TO_NATIVE_PATH_LIST _python_paths NORMALIZE)

  set(_test_env "TULIP_BUILD_DIR=${PROJECT_BINARY_DIR}")
  if(WIN32)
    string(REPLACE ";" "\\;" _python_paths "${_python_paths}")
  endif()
  list(APPEND _test_env "PYTHONPATH=${_python_paths}")

  set_tests_properties(${TEST_NAME} PROPERTIES
    ENVIRONMENT "${_test_env}"
  )

  if(WIN32)
    set_property(TEST ${TEST_NAME} APPEND PROPERTY
      ENVIRONMENT_MODIFICATION
      "PATH=path_list_prepend:$<TARGET_FILE_DIR:${LibTulipGUIName}>\;$<TARGET_FILE_DIR:${LibTulipOGLName}>\;$<JOIN:$<TARGET_RUNTIME_DLL_DIRS:${_target_for_dlls}>,\;>\;$<JOIN:$<TARGET_RUNTIME_DLL_DIRS:${LibTulipGUIName}>,\;>"
    )
  endif()
endfunction()

add_subdirectory(library)

add_dependencies(runTests copyTulipPluginsPyInBuild)

if(NOT TULIP_BUILD_CORE_ONLY)
  add_subdirectory(plugins)
endif()

add_subdirectory(python)
add_subdirectory(external_plugins_build)
