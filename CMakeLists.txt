cmake_minimum_required(VERSION 3.21)
project(DijkstraQt LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
add_executable(DijkstraQt WIN32 main.cpp)
target_link_libraries(DijkstraQt PRIVATE Qt6::Widgets)
# copy the Qt DLLs next to the .exe
if(WIN32 AND TARGET Qt6::windeployqt)
  add_custom_command(TARGET DijkstraQt POST_BUILD
    COMMAND Qt6::windeployqt $<TARGET_FILE:DijkstraQt>)
endif()
