SET(LIB_SRCS
    MouseLassoNodesSelector.cpp
)

QT_ADD_RESOURCES(LIB_RCC_SRCS
    MouseLassoNodesSelectorResource.qrc
)

ADD_LIBRARY(MouseLassoNodesSelector-${Tulip_VERSION} SHARED ${LIB_SRCS} ${LIB_RCC_SRCS})
TARGET_LINK_LIBRARIES(MouseLassoNodesSelector-${Tulip_VERSION}
            PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(MouseLassoNodesSelector-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
