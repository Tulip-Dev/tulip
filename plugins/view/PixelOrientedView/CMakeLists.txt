SET(LIB_SRCS
    PixelOrientedView.cpp
    PixelOrientedOverview.cpp
    PixelOrientedViewNavigator.cpp
    PixelOrientedInteractors.cpp
    PixelOrientedOptionsWidget.cpp
    PixelOrientedViewQuickAccessBar.cpp
    POLIB/FishEyesScreen.cpp
    POLIB/FishEyesScreenFurnas.cpp
    POLIB/HilbertLayout.cpp
    POLIB/HSIColorMapping.cpp
    POLIB/HSIColorSpace.cpp
    POLIB/LinearMappingColor.cpp
    POLIB/LogarithmicMappingColor.cpp
    POLIB/PixelOrientedMediator.cpp
    POLIB/SpiralLayout.cpp
    POLIB/SquareLayout.cpp
    POLIB/TulipGraphDimension.cpp
    POLIB/TulipNodeColorMapping.cpp
    POLIB/TulipNodeMetricSorter.cpp
    POLIB/UniformDeformationScreen.cpp
    POLIB/ZOrderLayout.cpp
)

QT_ADD_LIBRARY(PixelOrientedView-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_RESOURCES(PixelOrientedView-${Tulip_VERSION} "icons"
    FILES pixel_oriented_view.png)

QT_ADD_UI(PixelOrientedView-${Tulip_VERSION} SOURCES
    PixelOrientedOptionsWidget.ui
)

QT_WRAP_CPP(PixelOrientedView-${Tulip_VERSION}
    PixelOrientedView.h
    PixelOrientedOptionsWidget.h
    PixelOrientedViewQuickAccessBar.h
)

TARGET_LINK_LIBRARIES(PixelOrientedView-${Tulip_VERSION}
        PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(PixelOrientedView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
