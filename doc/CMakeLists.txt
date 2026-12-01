SET(TULIP_BUILD_DOC ON CACHE BOOL "Do you want to build the documentation ? [ON|OFF]")

#Only
IF(TULIP_BUILD_DOC AND NOT TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  STRING(TIMESTAMP CurrentYear "%Y")

  FIND_PACKAGE(Sphinx)
  IF(Sphinx_FOUND)
    ADD_SUBDIRECTORY(python)
    ADD_SUBDIRECTORY(user)
    ADD_SUBDIRECTORY(developer)
  ELSE(Sphinx_FOUND)
    MESSAGE(AUTHOR_WARNING "Sphinx not found: unable to generate the documentation.")
  ENDIF(Sphinx_FOUND)

  IF(LINUX AND NOT TULIP_BUILD_FOR_APPIMAGE)
    FIND_PACKAGE(Doxygen 1.8.13 COMPONENTS doxygen dot)
    IF(Doxygen_FOUND)
      ADD_SUBDIRECTORY(doxygen)
    ELSE(Doxygen_FOUND)
      MESSAGE(AUTHOR_WARNING "doxygen not found: unable to generate the Tulip API documentation.")
    ENDIF(Doxygen_FOUND)
  ENDIF(LINUX AND NOT TULIP_BUILD_FOR_APPIMAGE)
ENDIF(TULIP_BUILD_DOC AND NOT TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
