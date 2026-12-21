TULIP_DISABLE_COMPILER_WARNINGS()

ADD_CORE_FILES(CMakeLists.txt
               utf8-cpp/source/utf8.h
               utf8-cpp/source/utf8/checked.h
               utf8-cpp/source/utf8/core.h
               utf8-cpp/source/utf8/unchecked.h
               utf8-cpp/source/utf8/cpp11.h
               utf8-cpp/source/utf8/cpp17.h
)

ADD_SUBDIRECTORY(gzstream)
ADD_SUBDIRECTORY(OGDF)
ADD_SUBDIRECTORY(antlr)
ADD_SUBDIRECTORY(xdkbibtex)

IF(NOT TULIP_BUILD_CORE_ONLY)
  add_library(glad STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/glad/src/gl.c
  )

  target_include_directories(glad PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/glad/include
  )

  if(UNIX)
    target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})
  endif()
  set_target_properties(glad PROPERTIES POSITION_INDEPENDENT_CODE ON)
  ADD_SUBDIRECTORY(ftgl)
  ADD_SUBDIRECTORY(libtess2)
ENDIF(NOT TULIP_BUILD_CORE_ONLY)
