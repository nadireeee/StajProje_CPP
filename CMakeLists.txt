cmake_minimum_required(VERSION 3.16)
project(StajProje_CPP)

# VCPKG TOOLCHAIN
set(CMAKE_TOOLCHAIN_FILE "C:/Users/Stajyer/CLionProjects/StajProje_CPP/vcpkg/scripts/buildsystems/vcpkg.cmake")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(Qt5_DIR "D:/Qt/5.15.19/msvc2019_64/lib/cmake/Qt5")

find_package(Qt5 REQUIRED COMPONENTS Core Widgets Gui OpenGL)

# OpenGL
find_package(OpenGL REQUIRED)

# Assimp
find_package(assimp CONFIG REQUIRED)
set(SOURCES
        main.cpp
        core/use_cases.cpp
        core/section_service.cpp
        adapters/opengl_viewer.cpp
        adapters/model_loader.cpp
        adapters/main_window.cpp
        adapters/csv_exporter.cpp
        resources.qrc

)
set(HEADERS
        core/ports.h
        core/use_cases.h
        core/section_service.h
        adapters/opengl_viewer.h
        adapters/model_loader.h
        adapters/main_window.h
        adapters/csv_exporter.h
)
add_executable(${PROJECT_NAME}
        ${SOURCES}
        ${HEADERS}
)
target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_SOURCE_DIR}
)
target_link_libraries(${PROJECT_NAME}
        Qt5::Core
        Qt5::Widgets
        Qt5::Gui
        Qt5::OpenGL
        OpenGL::GL
        OpenGL::GLU
        assimp::assimp
)
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
