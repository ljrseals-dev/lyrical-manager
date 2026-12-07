cmake_minimum_required(VERSION 3.20)
project(lyrical_manager VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(LYRICAL_MANAGER_BUILD_TESTS "Build unit tests" ON)

# Library
add_library(lyrical_manager
  src/config.cpp
  src/metrics/diversity.cpp
  src/metrics/delivery.cpp
  src/metrics/repetition.cpp
  src/metrics/keyness.cpp
  src/metrics/lds.cpp
  src/metrics/syllables.cpp
  src/pipeline/stages.cpp
  src/pipeline/runner.cpp
  src/viz/dashboard.cpp
  src/models/report.cpp
)

target_include_directories(lyrical_manager
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/third_party>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(lyrical_manager PUBLIC cxx_std_23)

if(MSVC)
  target_compile_options(lyrical_manager PRIVATE /W4)
else()
  target_compile_options(lyrical_manager PRIVATE -Wall -Wextra -Wpedantic)
endif()

# CLI executable
add_executable(lyrical-manager-cli src/cli.cpp)
target_link_libraries(lyrical-manager-cli PRIVATE lyrical_manager)
set_target_properties(lyrical-manager-cli PROPERTIES OUTPUT_NAME lyrical-manager)

# Tests
if(LYRICAL_MANAGER_BUILD_TESTS)
  enable_testing()
  add_executable(test_schema tests/test_schema.cpp)
  target_link_libraries(test_schema PRIVATE lyrical_manager)
  add_test(NAME schema COMMAND test_schema)

  add_executable(test_metrics tests/test_metrics.cpp)
  target_link_libraries(test_metrics PRIVATE lyrical_manager)
  add_test(NAME metrics COMMAND test_metrics)
endif()

install(TARGETS lyrical_manager lyrical-manager-cli
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION bin
)
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY docs/ DESTINATION share/lyrical-manager/docs)
