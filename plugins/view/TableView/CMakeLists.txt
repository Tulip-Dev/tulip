SET(LIB_SRCS
TableView.cpp
PropertiesEditor.cpp
navigabletableview.cpp
)

QT_ADD_LIBRARY(TableView-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_UI(TableView-${Tulip_VERSION} SOURCES
TableView.ui
PropertiesEditor.ui
)

QT_WRAP_CPP(TableView-${Tulip_VERSION}
TableView.h
PropertiesEditor.h
navigabletableview.h
)

QT_ADD_RESOURCES(TableView-${Tulip_VERSION} "icons"
    FILES spreadsheet_view.png)

TARGET_LINK_LIBRARIES(TableView-${Tulip_VERSION} PRIVATE ${LibTulipOGLName} ${LibTulipGUIName})
target_include_directories(TableView-${Tulip_VERSION} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
TULIP_INSTALL_PLUGIN(TableView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})

