set(LIB_SRCS
  CrashHandling.cpp
  StackWalker.cpp
)

if(UNIX)
  list(APPEND LIB_SRCS UnixSignalInterposer.cpp)
endif()

if(LINUX OR MINGW)
  find_package(Bfd)
  if(BFD_FOUND)
    list(APPEND LIB_SRCS BfdWrapper.cpp)
    find_package(Iberty)
    find_library(SFRAME_LIBRARY sframe)
    mark_as_advanced(SFRAME_LIBRARY)

    if(MINGW)
      find_package(Intl)
      find_package(Zstd)
    endif()
  else()
    message(WARNING "Install GNU binutils development package to get a detailed stack trace when Tulip crashes.")
  endif()
endif()

add_library(crash_handling STATIC ${LIB_SRCS})

target_include_directories(crash_handling PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" )

target_link_libraries(crash_handling
  PRIVATE ${LibTulipCoreName}
  PUBLIC ${CMAKE_DL_LIBS}
)

if(BFD_FOUND)
  target_compile_definitions(crash_handling PUBLIC
    HAVE_BFD
    PACKAGE
    PACKAGE_VERSION
  )
  target_include_directories(crash_handling BEFORE PUBLIC ${BFD_INCLUDE_DIR})
  target_link_libraries(crash_handling PUBLIC ${BFD_LIBRARY})

  if(IBERTY_LIBRARY)
    target_link_libraries(crash_handling PUBLIC ${IBERTY_LIBRARY})
  endif()

  if(Intl_FOUND)
    target_link_libraries(crash_handling PUBLIC ${Intl_LIBRARIES})
  endif()

  if(SFRAME_LIBRARY)
    target_link_libraries(crash_handling PUBLIC ${SFRAME_LIBRARY} ZLIB::ZLIB)
    if(TARGET zstd::libzstd_shared)
      target_link_libraries(crash_handling PUBLIC zstd::libzstd_shared)
    elseif(TARGET zstd::libzstd_static)
      target_link_libraries(crash_handling PUBLIC zstd::libzstd_static)
    elseif(ZSTD_LIBRARIES)
      target_link_libraries(crash_handling PUBLIC ${ZSTD_LIBRARIES})
    else()
      target_link_libraries(crash_handling PUBLIC zstd)
    endif()
  endif()
endif()

if(MINGW)
  target_link_libraries(crash_handling PUBLIC imagehlp)
endif()
