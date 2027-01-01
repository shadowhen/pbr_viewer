cmake_minimum_required(VERSION 3.22)
project(pbr_viewer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch dependencies using git
include(FetchContent)
FetchContent_Declare(
	glfw
	GIT_REPOSITORY https://github.com/glfw/glfw.git
	GIT_TAG 3.5.1
)
FetchContent_Declare(
	glm
	GIT_REPOSITORY https://github.com/g-truc/glm.git
	GIT_TAG 1.0.3
)
FetchContent_Declare(
	fastgltf
	GIT_REPOSITORY https://github.com/spnda/fastgltf.git
	GIT_TAG v0.9.1
)
FetchContent_Declare(
	nfd
	GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
	GIT_TAG v1.4.1
)
FetchContent_MakeAvailable(glfw glm fastgltf nfd)

add_subdirectory(thirdparty/glad)
add_subdirectory(thirdparty/imgui)

add_executable(${PROJECT_NAME} 
	src/main.cpp
	src/shader.cpp
	src/model.cpp
	src/model_system.cpp
	src/pbr_viewer.cpp
    src/camera.cpp
	src/renderer.cpp
	src/framebuffer.cpp	
)
target_link_libraries(${PROJECT_NAME} PUBLIC 
	glad 
	glfw 
	glm 
	fastgltf 
	imgui 
	nfd
)

# Copy assets to binary output folder
add_custom_target(copy_assets ALL
	COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_LIST_DIR}/copy_assets.cmake)
add_dependencies(${PROJECT_NAME} copy_assets)
