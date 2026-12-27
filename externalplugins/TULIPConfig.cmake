#stub for building in externalplugins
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

function(_tulip_export_in_tree_target alias_name real_target)
  if(real_target AND TARGET "${real_target}" AND NOT TARGET "${alias_name}")
    add_library("${alias_name}" INTERFACE IMPORTED)
    set_target_properties("${alias_name}" PROPERTIES INTERFACE_LINK_LIBRARIES "${real_target}")
  endif()
endfunction()

_tulip_export_in_tree_target(TULIP::Core   "${LibTulipCoreName}")
_tulip_export_in_tree_target(TULIP::OGL    "${LibTulipOGLName}")
_tulip_export_in_tree_target(TULIP::GUI    "${LibTulipGUIName}")
_tulip_export_in_tree_target(TULIP::Python "${LibTulipPythonName}")

# Compatibility with old stuff
set(TULIP_CORE_LIBRARY TULIP::Core)
set(TULIP_OGL_LIBRARY TULIP::OGL)
set(TULIP_GUI_LIBRARY TULIP::GUI)
set(TULIP_PYTHON_LIBRARY TULIP::Python)
set(TULIP_LIBRARIES TULIP::Core TULIP::OGL TULIP::GUI)
