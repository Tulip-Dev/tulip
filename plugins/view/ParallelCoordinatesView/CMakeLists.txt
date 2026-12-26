SET(LIB_SRCS
    src/ParallelCoordinatesView.cpp
      src/ParallelCoordinatesDrawing.cpp
      src/ParallelCoordinatesGraphProxy.cpp
      src/ParallelAxis.cpp
      src/NominalParallelAxis.cpp
      src/AxisConfigDialogs.cpp
      src/QuantitativeParallelAxis.cpp
      src/ParallelCoordsElementShowInfo.cpp
      src/ParallelCoordsElementsSelector.cpp
      src/ParallelCoordsGlEntitiesSelector.cpp
      src/ParallelCoordsElementDeleter.cpp
      src/ParallelCoordsElementHighlighter.cpp
      src/ParallelCoordsAxisSwapper.cpp
      src/ParallelCoordsAxisSliders.cpp
      src/ParallelCoordsAxisBoxPlot.cpp
      src/ParallelCoordsAxisSpacer.cpp
      src/ParallelCoordinatesInteractors.cpp
      src/ParallelTools.cpp
      src/ParallelCoordsDrawConfigWidget.cpp
      src/ParallelCoordinatesViewQuickAccessbar.cpp
)

QT_ADD_RESOURCES(LIB_RCC_SRCS
      resources/ParallelResource.qrc
)

QT_ADD_LIBRARY(ParallelCoordinatesView-${Tulip_VERSION} SHARED ${LIB_SRCS} ${LIB_RCC_SRCS})

QT_ADD_UI(ParallelCoordinatesView-${Tulip_VERSION} SOURCES
    designer/ParallelCoordsDrawConfigWidget.ui
    designer/AxisSlidersOptions.ui
)

QT_WRAP_CPP(ParallelCoordinatesView-${Tulip_VERSION}
      include/ParallelCoordinatesView.h
      include/AxisConfigDialogs.h
      include/ParallelCoordsDrawConfigWidget.h
      include/ParallelCoordinatesViewQuickAccessbar.h
      include/ParallelCoordinatesInteractors.h
)

TARGET_INCLUDE_DIRECTORIES(ParallelCoordinatesView-${Tulip_VERSION} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
TARGET_LINK_LIBRARIES(ParallelCoordinatesView-${Tulip_VERSION}
      PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(ParallelCoordinatesView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
