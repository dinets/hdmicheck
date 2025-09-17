cmake_minimum_required(VERSION 3.16)

project(hdmicheck LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(X11 REQUIRED)

add_executable(hdmicheck main.cpp)
target_link_libraries(hdmicheck PRIVATE X11::X11)
target_link_libraries(hdmicheck PRIVATE Xrandr)

# Link Xrandr if available (for RANDR events and outputs enumeration)


include(GNUInstallDirs)
install(TARGETS hdmicheck
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
