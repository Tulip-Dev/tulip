SET(LIB_SRCS
    FishEyeInteractor.cpp 
    FishEyeConfigWidget.cpp
)

QT_ADD_RESOURCES(LIB_RCC_SRCS
    FishEyeInteractorResource.qrc
)

QT_ADD_LIBRARY(FishEyeInteractor-${Tulip_VERSION} SHARED ${LIB_SRCS} ${LIB_RCC_SRCS})

QT_ADD_UI(FishEyeInteractor-${Tulip_VERSION} SOURCES
    FishEyeConfigWidget.ui  
)

TARGET_LINK_LIBRARIES(FishEyeInteractor-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(FishEyeInteractor-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
