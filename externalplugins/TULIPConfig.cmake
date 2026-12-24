# TULIPConfig.cmake pour la compilation d'un plugin externe directement dans l'arbre de build de Tulip

set(TULIP_FOUND TRUE)
set(TULIP_VERSION "${Tulip_VERSION}")
set(TULIP_MM_VERSION "${Tulip_MM_VERSION}")
set(TULIP_MAJOR_VERSION "${Tulip_MAJOR_VERSION}")
set(TULIP_MINOR_VERSION "${Tulip_MINOR_VERSION}")
set(TULIP_PATCH_VERSION "${Tulip_PATCH_VERSION}")

set(TULIP_INCLUDE_DIR "${PROJECT_SOURCE_DIR}/library/tulip-core/include" "${PROJECT_BINARY_DIR}/library/tulip-core/include")
set(TULIP_PLUGINS_DIR "${TulipPluginsInstallDir}")
set(TULIP_GLYPH_PLUGINS_DIR "${TulipGlyphPluginsInstallDir}")
set(TULIP_INTERACTOR_PLUGINS_DIR "${TulipInteractorPluginsInstallDir}")
set(TULIP_VIEW_PLUGINS_DIR "${TulipViewPluginsInstallDir}")
set(TULIP_PERSPECTIVE_PLUGINS_DIR "${TulipPerspectivePluginsInstallDir}")
set(TULIP_SHARE_DIR "${TulipShareInstallDir}")

# Crée les alias TULIP::* pointant directement vers les cibles de build de Tulip
if(TARGET ${LibTulipCoreName} AND NOT TARGET TULIP::Core)
  add_library(TULIP::Core ALIAS ${LibTulipCoreName})
endif()
if(TARGET ${LibTulipOGLName} AND NOT TARGET TULIP::OGL)
  add_library(TULIP::OGL ALIAS ${LibTulipOGLName})
endif()
if(TARGET ${LibTulipGUIName} AND NOT TARGET TULIP::GUI)
  add_library(TULIP::GUI ALIAS ${LibTulipGUIName})
endif()
if(TARGET ${LibTulipPythonName} AND NOT TARGET TULIP::Python)
  add_library(TULIP::Python ALIAS ${LibTulipPythonName})
endif()

# Compatibilité avec les variables historiques
set(TULIP_CORE_LIBRARY TULIP::Core)
set(TULIP_OGL_LIBRARY TULIP::OGL)
set(TULIP_GUI_LIBRARY TULIP::GUI)
set(TULIP_PYTHON_LIBRARY TULIP::Python)
set(TULIP_LIBRARIES TULIP::Core TULIP::OGL TULIP::GUI)
