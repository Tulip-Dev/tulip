SET(LIB_SRCS
  NeighborhoodHighlighterConfigWidget.cpp
  NeighborhoodHighlighterInteractor.cpp
  NodeNeighborhoodView.cpp
)

QT_ADD_RESOURCES(LIB_RCC_SRCS
  NeighborhoodHighlighterResource.qrc
)

QT_ADD_LIBRARY(NeighborhoodHighlighter-${Tulip_VERSION} SHARED ${LIB_SRCS} ${LIB_RCC_SRCS})

QT_ADD_UI(NeighborhoodHighlighter-${Tulip_VERSION} SOURCES
NeighborhoodHighlighterConfigWidget.ui  
)

QT_WRAP_CPP(NeighborhoodHighlighter-${Tulip_VERSION}
NeighborhoodHighlighterInteractor.h
NeighborhoodHighlighterConfigWidget.h
)

TARGET_LINK_LIBRARIES(NeighborhoodHighlighter-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(NeighborhoodHighlighter-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
