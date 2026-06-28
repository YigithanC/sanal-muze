cmake_minimum_required(VERSION 3.20)
project(SanalMuze VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# MSYS2 UCRT64 paketlerini bulmak için prefix ekle
if(WIN32 AND EXISTS "C:/msys64/ucrt64")
    list(PREPEND CMAKE_PREFIX_PATH "C:/msys64/ucrt64")
endif()

# --- Bağımlılıklar ---
find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(glm REQUIRED)

# GLEW (OpenGL extension loader)
find_package(GLEW REQUIRED)

# STB Image — stb/stb_image.h olarak kurulu
add_library(stb_image STATIC src/stb_image_impl.cpp src/stb_truetype_impl.cpp)
find_path(STB_INCLUDE_DIR stb/stb_image.h)
if(STB_INCLUDE_DIR)
    target_include_directories(stb_image PUBLIC "${STB_INCLUDE_DIR}")
    message(STATUS "STB: ${STB_INCLUDE_DIR}/stb/stb_image.h")
else()
    target_include_directories(stb_image PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/external")
    message(STATUS "STB: external/ klasörü kullanılıyor")
endif()

# --- Çalıştırılabilir ---
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/Shader.cpp
    src/Camera.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    OpenGL::GL
    glfw
    glm::glm
    GLEW::GLEW
    stb_image
)

# Shader dosyalarını derleme klasörüne kopyala
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMENT "Shaderlar kopyalanıyor..."
)

# Resim dosyalarını derleme klasörüne kopyala
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/image"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/image"
    COMMENT "Resimler kopyalanıyor..."
)
