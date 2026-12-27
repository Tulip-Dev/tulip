SET(LIB_SRCS
    MouseLassoNodesSelector.cpp
)

QT_ADD_LIBRARY(MouseLassoNodesSelector-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_RESOURCES(MouseLassoNodesSelector-${Tulip_VERSION} "icons"
    FILES i_lasso.png
)

TARGET_LINK_LIBRARIES(MouseLassoNodesSelector-${Tulip_VERSION}
            PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(MouseLassoNodesSelector-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
