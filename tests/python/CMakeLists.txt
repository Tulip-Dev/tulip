add_dependencies(runTests
    ${LibTulipCorePythonBindingsName}
    copyTulipPythonPlugins
)

if(TARGET ${LibTulipGUIPythonBindingsName})
    add_dependencies(runTests ${LibTulipGUIPythonBindingsName})
endif()

unit_test(PythonGraphStructureTest test_graph_structure)
unit_test(PythonGraphPropertiesTest test_graph_properties)
unit_test(PythonPluginParametersTest test_plugin_registration_and_parameters)
