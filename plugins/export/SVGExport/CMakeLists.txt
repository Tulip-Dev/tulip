FILE(GLOB LIB_SRCS "*.cpp")

ADD_LIBRARY(SVGExport-${Tulip_VERSION} SHARED ${LIB_SRCS})
TARGET_LINK_LIBRARIES(SVGExport-${Tulip_VERSION} PRIVATE ${LibTulipCoreName} ${LibTulipGUIName} ${LibTulipOGLName})

TULIP_INSTALL_PLUGIN(SVGExport-${Tulip_VERSION} ${TulipPluginsInstallDir})
