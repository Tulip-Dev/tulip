SET(LIB_SRCS
    PathFinder.cpp
    PathFinderComponent.cpp
    PathFinderConfigurationWidget.cpp
    PathFinderTools.cpp
    PathFinding/PathAlgorithm.cpp
    PathFinding/DFS/DFS.cpp
    highlighters/EnclosingCircleHighlighter.cpp
    highlighters/PathHighlighter.cpp
    highlighters/ZoomAndPanHighlighter.cpp
)

QT_ADD_LIBRARY(PathFinder-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_UI(PathFinder-${Tulip_VERSION} SOURCES
    designer/EnclosingCircleConfiguration.ui
    designer/PathFinderConfiguration.ui
)

QT_WRAP_CPP(PathFinder-${Tulip_VERSION}
      PathFinderConfigurationWidget.h
      PathFinder.h
      highlighters/EnclosingCircleHighlighter.h
)

QT_ADD_RESOURCES(PathFinder-${Tulip_VERSION} "icons"
    FILES pathfinder.png
)

TARGET_LINK_LIBRARIES(PathFinder-${Tulip_VERSION} PRIVATE ${LibTulipOGLName} ${LibTulipGUIName})

TULIP_INSTALL_PLUGIN(PathFinder-${Tulip_VERSION} ${TulipInteractorPluginsInstallDir})
