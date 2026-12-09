cmake_minimum_required(VERSION 3.20)

project(ProjectileLabBackend)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Crow CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

# Main backend server
add_executable(ProjectileLabBackend
    src/main.cpp
    src/physics.cpp
    src/solution.cpp
    src/database.cpp
)

target_include_directories(ProjectileLabBackend PRIVATE include)

target_link_libraries(ProjectileLabBackend
    PRIVATE Crow::Crow unofficial::sqlite3::sqlite3
)

# Silences the Asio "_WIN32_WINNT" warning (targets Windows 10 and later)
if(WIN32)
    target_compile_definitions(ProjectileLabBackend PRIVATE _WIN32_WINNT=0x0A00)
endif()

# Physics unit tests (no Crow needed)
add_executable(PhysicsTests
    tests/test_physics.cpp
    src/physics.cpp
    src/solution.cpp
    src/database.cpp
)

target_include_directories(PhysicsTests PRIVATE include)
target_link_libraries(PhysicsTests PRIVATE unofficial::sqlite3::sqlite3)