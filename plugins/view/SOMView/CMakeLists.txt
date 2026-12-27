ADD_SUBDIRECTORY(SOMLIB)

SET(LIB_SRCS
    ColorScalePreview.cpp
    ComputeSOMWidget.cpp
    EditColorScaleInteractor.cpp
    GlLabelledColorScale.cpp
    GradientManager.cpp
    ThresholdInteractor.cpp
    SOMMapElement.cpp
    SOMPreviewComposite.cpp
    SOMPropertiesWidget.cpp
    SOMView.cpp
    SOMWidget.cpp
    SOMViewInteractor.cpp
    ZoomUtils.cpp
)

QT_ADD_LIBRARY(SOMView-${Tulip_VERSION} SHARED ${LIB_SRCS})

QT_ADD_UI(SOMView-${Tulip_VERSION} SOURCES
    ComputeSOMWidget.ui
    SOMPropertiesWidget.ui
    SOMWidget.ui
)

QT_ADD_RESOURCES(SOMView-${Tulip_VERSION} "icons"
    FILES arrow-up.png i_slider.png sliderTexture.png som_view.png
)

QT_WRAP_CPP(SOMView-${Tulip_VERSION}
    ColorScalePreview.h
    ComputeSOMWidget.h
    SOMPropertiesWidget.h
    SOMWidget.h
    SOMView.h
)

TARGET_LINK_LIBRARIES(SOMView-${Tulip_VERSION}
    PRIVATE som ${LibTulipOGLName} ${LibTulipGUIName} tulip_plugins_utils)

TULIP_INSTALL_PLUGIN(SOMView-${Tulip_VERSION} ${TulipViewPluginsInstallDir})
