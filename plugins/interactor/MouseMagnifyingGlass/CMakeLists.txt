SET(LIB_SRCS
  MouseMagnifyingGlass.cpp
)

QT_ADD_RESOURCES(LIB_RCC_SRCS
MouseMagnifyingGlassResource.qrc
)

QT_ADD_LIBRARY(MouseMagnifyingGlass-${Tulip_VERSION} SHARED ${LIB_SRCS} ${LIB_RCC_SRCS})
TARGET_LINK_LIBRARIES(MouseMagnifyingGlass-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(MouseMagnifyingGlass-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
