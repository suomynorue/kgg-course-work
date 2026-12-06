cmake_minimum_required(VERSION 3.16)

project(KR VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)

# Общая библиотека практических работ. Папка лежит вне проекта,
# поэтому второй аргумент — куда складывать результаты ее сборки
add_subdirectory(../../glkit ${CMAKE_CURRENT_BINARY_DIR}/glkit)

set(PROJECT_SOURCES
        main.cpp
        krscene.cpp
        krscene.h
        layout.h
        terrain.cpp
        terrain.h
        model.cpp
        model.h
        drone.cpp
        drone.h
        shadowmap.cpp
        shadowmap.h
)

qt_add_executable(KR
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

# Шейдеры, модели и текстуры встраиваются в exe как ресурсы и доступны по путям вида ":/shaders/scene.vert"
qt_add_resources(KR "shaders"
    PREFIX "/"
    FILES
        shaders/scene.vert
        shaders/scene.frag
        shaders/sky.vert
        shaders/sky.frag
        shaders/depth.vert
        shaders/depth.frag
)

# Модели и их материалы
qt_add_resources(KR "models"
    PREFIX "/"
    FILES
        models/barrel.obj
        models/barrel.mtl
        models/bench.obj
        models/bench.mtl
        models/blindage.obj
        models/blindage.mtl
        models/bush1.obj
        models/bush1.mtl
        models/bush2.obj
        models/bush2.mtl
        models/crate.obj
        models/crate.mtl
        models/drone_body.obj
        models/drone_body.mtl
        models/drone_camera.obj
        models/drone_camera.mtl
        models/drone_disc.obj
        models/drone_disc.mtl
        models/drone_prop.obj
        models/drone_prop.mtl
        models/fence.obj
        models/fence.mtl
        models/fence_broken.obj
        models/fence_broken.mtl
        models/fence_frame.obj
        models/fence_frame.mtl
        models/gaspipe.obj
        models/gaspipe.mtl
        models/gate.obj
        models/gate.mtl
        models/hedgehog.obj
        models/hedgehog.mtl
        models/house.obj
        models/house.mtl
        models/kennel.obj
        models/kennel.mtl
        models/pole.obj
        models/pole.mtl
        models/revetment.obj
        models/revetment.mtl
        models/slate_sheet.obj
        models/slate_sheet.mtl
        models/terricon.obj
        models/terricon.mtl
        models/tree_acacia1.obj
        models/tree_acacia1.mtl
        models/tree_acacia2.obj
        models/tree_acacia2.mtl
        models/tree_apricot.obj
        models/tree_apricot.mtl
        models/tree_broken.obj
        models/tree_broken.mtl
        models/tree_poplar1.obj
        models/tree_poplar1.mtl
        models/tree_poplar2.obj
        models/tree_poplar2.mtl
        models/tree_walnut.obj
        models/tree_walnut.mtl
        models/well.obj
        models/well.mtl
        models/woodpile.obj
        models/woodpile.mtl
)

qt_add_resources(KR "textures"
    PREFIX "/"
    FILES
        textures/bark.jpg
        textures/blue_planks.jpg
        textures/brick.jpg
        textures/concrete.jpg
        textures/dark_planks.jpg
        textures/dry_grass.jpg
        textures/grass.jpg
        textures/green_metal.jpg
        textures/planks.jpg
        textures/plaster.jpg
        textures/road.jpg
        textures/rust.jpg
        textures/sack.jpg
        textures/sky.jpg
        textures/slate.jpg
        textures/soil.jpg
        textures/white.png
        textures/yellow_metal.jpg
)

target_link_libraries(KR PRIVATE glkit)

set_target_properties(KR PROPERTIES
    WIN32_EXECUTABLE TRUE
)

qt_finalize_executable(KR)
