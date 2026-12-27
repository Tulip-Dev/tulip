SET(LIB_SRCS
    HistogramView.cpp
    HistoStatsConfigWidget.cpp
    HistogramMetricMapping.cpp
    HistogramStatistics.cpp    
    Histogram.cpp
    HistogramViewNavigator.cpp
    HistogramInteractors.cpp
    HistoOptionsWidget.cpp
    SizeScaleConfigDialog.cpp
    GlyphScaleConfigDialog.cpp
)

QT_ADD_RESOURCES(LIB_RCC_SRCS
    HistogramResource.qrc
)

QT_ADD_LIBRARY(HistogramView-${Tulip_VERSION} SHARED ${LIB_SRCS} ${LIB_RCC_SRCS})

QT_ADD_UI(HistogramView-${Tulip_VERSION} SOURCES
	HistoStatsConfigWidget.ui
	HistoOptionsWidget.ui
	SizeScaleConfigDialog.ui
	GlyphScaleConfigDialog.ui
)

QT_WRAP_CPP(HistogramView-${Tulip_VERSION}
      HistogramView.h
      HistogramStatistics.h
      HistoOptionsWidget.h
      SizeScaleConfigDialog.h
      GlyphScaleConfigDialog.h
      HistoStatsConfigWidget.h
)

TARGET_LINK_LIBRARIES(HistogramView-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(HistogramView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
