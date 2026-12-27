SET(LibTulipPythonName "tulip-python")

SET(${LibTulipPythonName}_LIB_SRCS
    ConsoleUtilsModule.cpp
    PythonCodeEditor.cpp
    PythonCodeHighlighter.cpp
    ParenMatcherHighlighter.cpp
    PythonInterpreter.cpp
    PythonShellWidget.cpp
    TulipUtilsModule.cpp
    APIDataBase.cpp
    AutoCompletionDataBase.cpp
    ConsoleHandlers.h
    PythonEditorsTabWidget.cpp
    PythonCppTypesConverter.cpp
    PythonIDE.cpp
    PythonPanel.cpp
    PythonPluginCreationDialog.cpp
)

QT_ADD_LIBRARY(${LibTulipPythonName}-${Tulip_VERSION} SHARED ${${LibTulipPythonName}_LIB_SRCS})
TARGET_INCLUDE_DIRECTORIES(${LibTulipPythonName}-${Tulip_VERSION}
    PUBLIC ${Python_INCLUDE_DIRS} ${TulipPythonInclude}
)

QT_ADD_UI(${LibTulipPythonName}-${Tulip_VERSION} SOURCES
    ../designer/FindReplaceDialog.ui
    ../designer/PythonPluginCreationDialog.ui
    ../designer/PythonIDE.ui
    ../designer/PythonIDEWarningDialog.ui
    ../designer/PythonPanel.ui
)

QT_WRAP_CPP(${LibTulipPythonName}-${Tulip_VERSION}
    ConsoleHandlers.h
    ../include/tulip/PythonShellWidget.h
    ../include/tulip/PythonCodeEditor.h
    ../include/tulip/PythonEditorsTabWidget.h
    ../include/tulip/PythonInterpreter.h
    ../include/tulip/PythonIDE.h
    ../include/tulip/PythonPanel.h
    ../include/tulip/PythonPluginCreationDialog.h
)

IF(WIN32)
  TARGET_COMPILE_DEFINITIONS(${LibTulipPythonName}-${Tulip_VERSION} PUBLIC "DLL_TULIP_PYTHON")
ENDIF(WIN32)
TARGET_LINK_LIBRARIES(${LibTulipPythonName}-${Tulip_VERSION} ${LibTulipGUIName} ${Python_LIBRARIES} SIP::SIP)

TULIP_INSTALL_PLUGIN(${LibTulipPythonName}-${Tulip_VERSION} ${TulipPluginsInstallDir})
