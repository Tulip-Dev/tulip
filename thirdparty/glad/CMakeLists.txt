ADD_LIBRARY(glad SHARED
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gl.c
)

target_include_directories(glad PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${TulipIncludeInstallDir}/tulip/>
)

IF(UNIX)
    target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})
ENDIF(UNIX)
set_target_properties(glad PROPERTIES POSITION_INDEPENDENT_CODE ON)

INSTALL(TARGETS glad
    RUNTIME DESTINATION ${TulipBinInstallDir} COMPONENT tulip_ogl
    LIBRARY DESTINATION ${TulipLibInstallDir} COMPONENT tulip_ogl
    ARCHIVE DESTINATION ${TulipLibInstallDir} COMPONENT tulip_ogl_dev
)

INSTALL(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/
    DESTINATION ${TulipIncludeInstallDir}/tulip/
    COMPONENT tulip_ogl_dev
)