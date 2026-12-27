SET(LIB_SRCS
    ScatterPlot2DView.cpp
    ScatterPlot2D.cpp
    ScatterPlot2DViewNavigator.cpp
    ScatterPlotTrendLine.cpp
    ScatterPlot2DOptionsWidget.cpp
    ScatterPlot2DInteractors.cpp
    ScatterPlotCorrelCoeffSelector.cpp
    ScatterPlotCorrelCoeffSelectorOptionsWidget.cpp
    ScatterPlotQuickAccessBar.cpp
)

QT_ADD_LIBRARY(ScatterPlot2DView-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_UI(ScatterPlot2DView-${Tulip_VERSION} SOURCES
    ScatterPlot2DOptionsWidget.ui
    ScatterPlotCorrelCoeffSelectorOptionsWidget.ui
)

QT_ADD_RESOURCES(ScatterPlot2DView-${Tulip_VERSION} "icons"
    FILES background_texture.png i_scatter_trendline.png scatter_plot2d_view.png
)

QT_WRAP_CPP(ScatterPlot2DView-${Tulip_VERSION}
    ScatterPlot2DView.h
    ScatterPlot2DOptionsWidget.h
    ScatterPlotCorrelCoeffSelectorOptionsWidget.h
    ScatterPlotQuickAccessBar.h
)

TARGET_LINK_LIBRARIES(ScatterPlot2DView-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(ScatterPlot2DView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
