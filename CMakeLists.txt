cmake_minimum_required(VERSION 3.16)
project(ActivityNetworkSwitcher VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(Qt5 REQUIRED COMPONENTS Core DBus)

# Enable Qt5 automatic MOC, UIC, and RCC processing
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)

# Source files
set(SOURCES
    src/main.cpp
    src/ActivityMonitor.cpp
    src/NetworkManager.cpp
    src/ConfigManager.cpp
)

set(HEADERS
    src/ActivityMonitor.h
    src/NetworkManager.h
    src/ConfigManager.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(${PROJECT_NAME}
    Qt5::Core
    Qt5::DBus
)

# Install
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(FILES config/config.json DESTINATION /usr/local/etc/activity-network-switcher/)
