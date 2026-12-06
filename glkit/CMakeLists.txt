cmake_minimum_required(VERSION 3.16)

project(glkit LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)   # GLView содержит Q_OBJECT, нужен moc

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)

add_library(glkit STATIC
    glview.cpp
    glview.h
    scene.h
    shaderprogram.cpp
    shaderprogram.h
    mesh.cpp
    mesh.h
    geometry.cpp
    geometry.h
    objmodel.cpp
    objmodel.h
    texture.cpp
    texture.h
    camera.cpp
    camera.h
)

# PUBLIC: проект, который подключает glkit, тоже видит эти заголовки и библиотеки Qt
target_include_directories(glkit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(glkit PUBLIC Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets)
