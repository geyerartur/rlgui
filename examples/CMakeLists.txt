include(FetchContent)

# Only build the dependency itself; the rlgui examples are defined below.
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
	raylib
	GIT_REPOSITORY https://github.com/raysan5/raylib.git
	GIT_TAG 5.5
	GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(basic_example_no_layout basic_example_no_layout.c)
target_link_libraries(basic_example_no_layout PRIVATE rlgui::rlgui raylib)

if(RLGUI_AMALGAMATE_MODE STREQUAL "single")
	target_compile_definitions(basic_example_no_layout PRIVATE RLGUI_IMPLEMENTATION)
endif()