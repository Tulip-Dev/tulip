SET(LIB_SRCS
  MouseMagnifyingGlass.cpp
)

QT_ADD_LIBRARY(MouseMagnifyingGlass-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_RESOURCES(MouseMagnifyingGlass-${Tulip_VERSION} "icons"
  FILES i_magnifying_glass.png
)

TARGET_LINK_LIBRARIES(MouseMagnifyingGlass-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(MouseMagnifyingGlass-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
