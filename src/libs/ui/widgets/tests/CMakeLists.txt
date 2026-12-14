find_package(Qt6 REQUIRED COMPONENTS Test Widgets)

add_executable(searchedit_test searchedit_test.cpp)
target_link_libraries(searchedit_test PRIVATE Widgets Registry Qt6::Test Qt6::Widgets)

zeal_add_test(searchedit_test)
# A platform theme inherited from the environment can bind Ctrl+K to DeleteEndOfLine.
set_tests_properties(searchedit_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_PLATFORMTHEME=")
