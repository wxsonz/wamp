# tests/CMakeLists.txt: a test is tests/<folder path>/B<n>_<name>: a .c
# program linked with core, or a .sh script that gets the built command
# as $1. Exit 0 = pass, 77 = skipped, else fail.
file(GLOB c_tests CONFIGURE_DEPENDS core/*/B*.c)
foreach(src ${c_tests})
	cmake_path(RELATIVE_PATH src BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		OUTPUT_VARIABLE rel)
	cmake_path(REMOVE_EXTENSION rel OUTPUT_VARIABLE name)
	string(REPLACE "/" "_" target test_${name})
	add_executable(${target} ${src})
	target_link_libraries(${target} PRIVATE wt_core)
	add_test(NAME ${name} COMMAND ${target})
endforeach()

file(GLOB sh_tests CONFIGURE_DEPENDS cli/B*.sh smoke/B*.sh shell/B*.sh)
foreach(src ${sh_tests})
	cmake_path(RELATIVE_PATH src BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		OUTPUT_VARIABLE rel)
	cmake_path(REMOVE_EXTENSION rel OUTPUT_VARIABLE name)
	add_test(NAME ${name} COMMAND ${src} $<TARGET_FILE:wamp>)
	set_tests_properties(${name} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 40)
endforeach()
