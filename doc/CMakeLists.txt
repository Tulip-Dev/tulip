SET(TULIP_BUILD_DOC ON CACHE BOOL "Do you want to build the documentation ? [ON|OFF]")

IF(TULIP_BUILD_DOC AND NOT TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
  STRING(TIMESTAMP CurrentYear "%Y")

  FIND_PACKAGE(Sphinx)
  set_package_properties(Sphinx PROPERTIES
    DESCRIPTION "Python documentation generator"
    PURPOSE "Required to generate Python, user, and developer documentation"
    TYPE OPTIONAL
  )
  IF(Sphinx_FOUND)
    ADD_SUBDIRECTORY(python)
    ADD_SUBDIRECTORY(user)
    ADD_SUBDIRECTORY(developer)
  ENDIF(Sphinx_FOUND)

  IF(LINUX AND NOT TULIP_BUILD_FOR_APPIMAGE)
    FIND_PACKAGE(Doxygen 1.8.13 COMPONENTS doxygen dot)
    set_package_properties(Doxygen PROPERTIES
      DESCRIPTION "C++ API documentation generator"
      PURPOSE "Required to generate the Tulip C++ API documentation"
      TYPE OPTIONAL
    )
    IF(Doxygen_FOUND)
      ADD_SUBDIRECTORY(doxygen)
    ENDIF(Doxygen_FOUND)
  ENDIF(LINUX AND NOT TULIP_BUILD_FOR_APPIMAGE)
ENDIF(TULIP_BUILD_DOC AND NOT TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
