SET(LIB_SRCS
    GeographicView.cpp
    GeographicViewConfigWidget.cpp
    GeolocalisationConfigWidget.cpp
    GeographicViewInteractors.cpp
    AddressSelectionDialog.cpp
    GeoMapWidget.cpp
    GeographicViewGraphicsView.cpp
    GeographicViewShowElementInfo.cpp
    NominatimGeocoder.cpp)

QT_ADD_RESOURCES(GeographicView-QRC
    GeographicViewResource.qrc)

qt_ADD_LIBRARY(GeographicView-${Tulip_VERSION} SHARED ${LIB_SRCS} ${GeographicView-QRC})

QT_ADD_UI(GeographicView-${Tulip_VERSION} SOURCES
            GeolocalisationConfigWidget.ui
            GeographicViewConfigWidget.ui
            AddressSelectionDialog.ui
            "${PROJECT_SOURCE_DIR}/library/tulip-gui/designer/ElementInformationWidget.ui")


QT_WRAP_CPP(GeographicView-${Tulip_VERSION}
             GeographicView.h
             GeographicViewGraphicsView.h
             GeographicViewConfigWidget.h
             GeographicViewShowElementInfo.h
             GeolocalisationConfigWidget.h
             GeoMapWidget.h)

TARGET_LINK_LIBRARIES(GeographicView-${Tulip_VERSION}
    PRIVATE ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(GeographicView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
