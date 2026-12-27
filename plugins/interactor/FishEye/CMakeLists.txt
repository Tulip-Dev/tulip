SET(LIB_SRCS
    FishEyeInteractor.cpp 
    FishEyeConfigWidget.cpp
)

QT_ADD_LIBRARY(FishEyeInteractor-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_UI(FishEyeInteractor-${Tulip_VERSION} SOURCES
    FishEyeConfigWidget.ui  
)

QT_ADD_RESOURCES(FishEyeInteractor-${Tulip_VERSION} "icons"
    FILES i_fisheye.png
)

TARGET_LINK_LIBRARIES(FishEyeInteractor-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(FishEyeInteractor-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
