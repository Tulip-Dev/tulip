SET(LIB_SRCS
    MatrixView.cpp
    PropertyValuesDispatcher.cpp
    MatrixViewConfigurationWidget.cpp
    GlMatrixBackgroundGrid.cpp
    MatrixViewQuickAccessBar.cpp
)

QT_ADD_LIBRARY(MatrixView-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_RESOURCES(MatrixView-${Tulip_VERSION} "icons"
FILES adjacency_matrix_view.png
)

QT_ADD_UI(MatrixView-${Tulip_VERSION} SOURCES
    MatrixViewConfigurationWidget.ui
)

QT_WRAP_CPP(MatrixView-${Tulip_VERSION}
    MatrixView.h
    MatrixViewConfigurationWidget.h
    MatrixViewQuickAccessBar.h
)

TARGET_LINK_LIBRARIES(MatrixView-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(MatrixView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
