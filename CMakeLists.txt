cmake_minimum_required(VERSION 3.8)
project(test_gui)

add_compile_options(-std=c++17)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_LIST_DIR}/cmake")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "Choose the type of build." FORCE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# find dependencies
find_package(ament_cmake_auto REQUIRED)
ament_auto_find_build_dependencies()


find_package(Iridescence REQUIRED)
find_package(Boost REQUIRED serialization)
find_package(Eigen3 REQUIRED)
find_package(spdlog REQUIRED)
find_package(PCL REQUIRED COMPONENTS common io visualization)

include_directories(
  include
  ${PCL_INCLUDE_DIRS}
)
add_definitions(${PCL_DEFINITIONS})
ament_auto_add_executable(test_gui src/main.cpp)
target_include_directories(test_gui PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include/test_gui>
)
target_link_libraries(test_gui 
  Boost::boost
  Boost::serialization
  Eigen3::Eigen
  spdlog::spdlog
  ${PCL_LIBRARIES}
  $<TARGET_NAME_IF_EXISTS:Iridescence::Iridescence>
)

ament_auto_package()