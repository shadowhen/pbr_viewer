include(FetchContent)

# Required for imgui
FetchContent_Declare(
	imgui
	GIT_REPOSITORY https://github.com/ocornut/imgui.git
	GIT_TAG v1.93.0
	GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# Define specific source files from imgui
set(imgui_SOURCES
	imgui.cpp
	imgui_demo.cpp
	imgui_draw.cpp
	imgui_tables.cpp
	imgui_widgets.cpp
	backends/imgui_impl_glfw.cpp
	backends/imgui_impl_opengl3.cpp
	misc/cpp/imgui_stdlib.cpp
)
list(TRANSFORM imgui_SOURCES PREPEND ${imgui_SOURCE_DIR}/)

add_library(imgui STATIC ${imgui_SOURCES})
target_include_directories(imgui PUBLIC 
	${imgui_SOURCE_DIR} 
	${imgui_SOURCE_DIR}/backends 
	${imgui_SOURCE_DIR}/misc/cpp
)
target_link_libraries(imgui PUBLIC glfw)