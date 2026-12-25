configure_file(${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/main.cpp @ONLY)

SET(SRCS
  ${CMAKE_CURRENT_BINARY_DIR}/main.cpp
  src/TulipPerspectiveMainWindow.cpp
)

qt_add_executable(tulip ${SRCS})

QT_WRAP_CPP(tulip
  include/TulipPerspectiveMainWindow.h
)

TARGET_INCLUDE_DIRECTORIES(tulip PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/)
target_link_libraries(tulip PRIVATE
  crash_handling
  ${LibTulipCoreName}
  ${LibTulipOGLName}
  ${LibTulipGUIName}
  Qt6::Widgets
)

if(WIN32)
  string(TIMESTAMP CURRENT_YEAR "%Y")
  include(generate_product_version)
  generate_product_version(
    VersionFiles
    NAME ${PROJECT_NAME}
    ICON "${PROJECT_SOURCE_DIR}/library/tulip-gui/resources/icons/tulip.ico"
    VERSION_MAJOR ${PROJECT_VERSION_MAJOR}
    VERSION_MINOR ${PROJECT_VERSION_MINOR}
    VERSION_PATCH ${PROJECT_VERSION_PATCH}
    COMPANY_NAME "LaBRI, University of Bordeaux"
    COMPANY_COPYRIGHT "(C) Copyright ${CURRENT_YEAR} David Auber and the Tulip development Team"
    ORIGINAL_FILENAME "tulip.exe"
  )
  target_sources(tulip PRIVATE ${VersionFiles})
  set_target_properties(tulip PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

INSTALL(TARGETS tulip
  RUNTIME DESTINATION ${TulipBinInstallDir} COMPONENT tulip_app
  LIBRARY DESTINATION ${TulipLibInstallDir} COMPONENT tulip_app
  ARCHIVE DESTINATION ${TulipLibInstallDir} COMPONENT tulip_app)

if(WIN32)
  option(TULIP_FIXUP_BUNDLE "Gather and copy Tulip and Qt DLL dependencies into the install folder" ON)
  if(TULIP_FIXUP_BUNDLE)
    qt_generate_deploy_app_script(
      TARGET tulip
      OUTPUT_SCRIPT deploy_script
      NO_UNSUPPORTED_PLATFORM_ERROR
    )
    install(SCRIPT ${deploy_script})

    install(CODE "
      set(TulipPluginsInstallDir \"${TulipPluginsInstallDir}\")
      set(CMAKE_PREFIX_PATH \"${CMAKE_PREFIX_PATH}\")
      set(CMAKE_LIBRARY_PATH \"${CMAKE_LIBRARY_PATH}\")
    ")

    install(CODE [[
      if(POLICY CMP0207)
        cmake_policy(SET CMP0207 NEW)
      endif()

      message(STATUS "Gathering Tulip binaries...")
      file(GLOB_RECURSE _tulip_binaries
        "${CMAKE_INSTALL_PREFIX}/bin/*.exe"
        "${CMAKE_INSTALL_PREFIX}/bin/*.dll"
        "${CMAKE_INSTALL_PREFIX}/${TulipPluginsInstallDir}/*.dll"
      )
      list(LENGTH _tulip_binaries _nb_bins)
      message(STATUS "Resolving runtime dependencies for ${_nb_bins} files...")

      file(GET_RUNTIME_DEPENDENCIES
        RESOLVED_DEPENDENCIES_VAR _resolved_deps
        UNRESOLVED_DEPENDENCIES_VAR _unresolved_deps
        LIBRARIES ${_tulip_binaries}
        DIRECTORIES "${CMAKE_PREFIX_PATH}/bin" ${CMAKE_LIBRARY_PATH}
        PRE_EXCLUDE_REGEXES "api-ms-.*" "ext-ms-.*" "Qt6.*\\.dll"
        POST_EXCLUDE_REGEXES ".*[Ss][Yy][Ss][Tt][Ee][Mm]32[/\\\\].*\\.[Dd][Ll][Ll]"
      )

      message(STATUS "Installing resolved runtime dependencies...")
      file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin"
        TYPE SHARED_LIBRARY
        FOLLOW_SYMLINK_CHAIN
        FILES ${_resolved_deps}
      )
    ]])
  endif()
endif()

if(LINUX)
  option(TULIP_LINUX_DESKTOP_REGISTRATION "Register Tulip application and set file associations on Linux desktops" ON)

  if(TULIP_LINUX_DESKTOP_REGISTRATION)
    include(GNUInstallDirs)

    # Fallback to CMAKE_INSTALL_DATADIR if DESKTOP_CONFIG_INSTALL_PREFIX is not set
    if(NOT DESKTOP_CONFIG_INSTALL_PREFIX)
      set(DESKTOP_CONFIG_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")
    endif()
    set(_desktop_data_dir "${DESKTOP_CONFIG_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}")

    configure_file(
      "${CMAKE_CURRENT_SOURCE_DIR}/linux_desktop/Tulip.desktop.in"
      "${CMAKE_CURRENT_BINARY_DIR}/Tulip-${Tulip_VERSION}.desktop"
      @ONLY
    )

    # Install MIME types
    file(GLOB _tulip_mime_files "${CMAKE_CURRENT_SOURCE_DIR}/linux_desktop/application-x-tulip-*.xml")
    install(FILES ${_tulip_mime_files}
      DESTINATION "${_desktop_data_dir}/mime/packages"
    )

    # Install .desktop entry
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Tulip-${Tulip_VERSION}.desktop"
      DESTINATION "${_desktop_data_dir}/applications"
    )

    # Install icons following FreeDesktop hicolor theme specification
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/linux_desktop/tulip-icon.png"
      RENAME tulip.png
      DESTINATION "${_desktop_data_dir}/icons/hicolor/128x128/apps"
    )
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/linux_desktop/tulip-file-icon.png"
      RENAME application-x-tulip.png
      DESTINATION "${_desktop_data_dir}/icons/hicolor/128x128/mimetypes"
    )

    # Update desktop and MIME databases only when not staging for packaging (DESTDIR empty)
    install(CODE "
      if(\"\$ENV{DESTDIR}\" STREQUAL \"\")
        find_program(UPDATE_DESKTOP_DB update-desktop-database)
        if(UPDATE_DESKTOP_DB)
          execute_process(COMMAND \"\${UPDATE_DESKTOP_DB}\" \"${_desktop_data_dir}/applications\" OUTPUT_QUIET ERROR_QUIET)
        endif()

        find_program(UPDATE_MIME_DB update-mime-database)
        if(UPDATE_MIME_DB)
          execute_process(COMMAND \"\${UPDATE_MIME_DB}\" \"${_desktop_data_dir}/mime\" OUTPUT_QUIET ERROR_QUIET)
        endif()
      endif()
    ")
  endif()
endif()
