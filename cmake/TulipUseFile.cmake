include_guard(GLOBAL)

# Copy a compiled library/plugin target to a destination directory after build
function(tulip_copy_target_library_post_build target_name destination)
  string(MD5 _dest_hash "${destination}")
  set(_copy_target "copy-${target_name}-${_dest_hash}")

  add_custom_target(${_copy_target} ALL
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${destination}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "$<TARGET_FILE:${target_name}>"
    "${destination}/$<TARGET_FILE_NAME:${target_name}>"
    DEPENDS ${target_name}
    VERBATIM
  )

  foreach(_dep_target IN LISTS ARGN)
    add_dependencies(${_dep_target} ${_copy_target})
  endforeach()
endfunction()

# Internal cache variable to hold the names of the Tulip plugin targets
set(TULIP_PLUGIN_TARGETS "" CACHE INTERNAL "")

# Install a Tulip plugin (intentionally omits ARCHIVE DESTINATION to skip MinGW .dll.a import libraries)
function(tulip_install_plugin plugin_target destination)
  string(REPLACE "-${Tulip_VERSION}" "" _component_name "${plugin_target}")

  install(TARGETS ${plugin_target}
    RUNTIME DESTINATION "${destination}"
    LIBRARY DESTINATION "${destination}"
    COMPONENT "${_component_name}"
  )

  # Append the plugin target cleanly without leading semicolons or duplicates
  set(_targets "${TULIP_PLUGIN_TARGETS}")
  list(APPEND _targets "${plugin_target}")
  list(REMOVE_DUPLICATES _targets)
  set(TULIP_PLUGIN_TARGETS "${_targets}" CACHE INTERNAL "")

  # Copy Tulip plugins into the Python wheel staging folder when building wheels
  if(TULIP_ACTIVATE_PYTHON_WHEEL_TARGET)
    set(_wheel_plugins_dir "${TULIP_PYTHON_NATIVE_FOLDER}/plugins")
    tulip_copy_target_library_post_build(${plugin_target} "${_wheel_plugins_dir}" wheel)
  endif()
endfunction()

function(tulip_install_python_files install_suffix)
  set(_dest_dir "${TulipPythonModulesInstallDir}/${install_suffix}")

  foreach(_item IN LISTS ARGN)
    if(TARGET "${_item}")
      install(TARGETS "${_item}"
        RUNTIME DESTINATION "${_dest_dir}" COMPONENT tulip_python
        LIBRARY DESTINATION "${_dest_dir}" COMPONENT tulip_python
      )
    elseif(IS_DIRECTORY "${_item}")
      install(DIRECTORY "${_item}"
        DESTINATION "${_dest_dir}" COMPONENT tulip_python
      )
    else()
      install(FILES "${_item}"
        DESTINATION "${_dest_dir}" COMPONENT tulip_python
      )
    endif()
  endforeach()
endfunction()
