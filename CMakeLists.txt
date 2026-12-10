# CMakeLists.txt: the whole build (APP-1). core/ is built as strict C17
# with no POSIX names, so most file and process calls in it don't compile;
# tests/lib/core_pure catches the rest.
cmake_minimum_required(VERSION 3.25)
project(wamp VERSION 0.1.0 LANGUAGES C)

option(WT_ASAN "build with -fsanitize=address,undefined" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Werror -Wshadow -Wvla)
if(WT_ASAN)
	add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer
		-fno-sanitize-recover=all)
	add_link_options(-fsanitize=address,undefined)
endif()
include_directories(${PROJECT_SOURCE_DIR})
# build/compile_commands.json, so clangd finds the include root
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# one library per layer; a folder's every .c is picked up, so adding a
# file needs no change here
file(GLOB core_srcs CONFIGURE_DEPENDS core/*/*.c)
add_library(wt_core STATIC ${core_srcs})
target_link_libraries(wt_core PUBLIC m)

file(GLOB sys_srcs CONFIGURE_DEPENDS sys/*/*.c)
add_library(wt_sys STATIC ${sys_srcs})
target_compile_definitions(wt_sys PUBLIC _GNU_SOURCE)
target_link_libraries(wt_sys PUBLIC wt_core)

file(GLOB cli_srcs CONFIGURE_DEPENDS cli/*.c)
add_executable(wamp ${cli_srcs})
target_link_libraries(wamp PRIVATE wt_sys)
install(TARGETS wamp RUNTIME DESTINATION bin)
install(FILES shell/wamp.bash DESTINATION share/wamp)

enable_testing()
add_subdirectory(tests)
