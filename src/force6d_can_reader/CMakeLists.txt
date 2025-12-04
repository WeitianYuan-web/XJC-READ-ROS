cmake_minimum_required(VERSION 3.0.2)
project(force6d_can_reader)

## Find catkin macros and libraries
find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  message_generation
)

## System dependencies
## SocketCAN is part of Linux kernel, no external library needed

## Generate messages
add_message_files(
  FILES
  ForceTorque.msg
)

generate_messages(
  DEPENDENCIES
  std_msgs
)

catkin_package(
  CATKIN_DEPENDS roscpp rospy std_msgs message_runtime
  INCLUDE_DIRS include
  LIBRARIES force6d_can_reader
)

###########
## Build ##
###########

include_directories(
  include
  ${catkin_INCLUDE_DIRS}
)

## Declare a C++ library
add_library(force6d_can_reader
  src/force6d_can_reader.cpp
)

add_dependencies(force6d_can_reader ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

target_link_libraries(force6d_can_reader
  ${catkin_LIBRARIES}
)

target_include_directories(force6d_can_reader PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

## Declare a C++ executable
add_executable(force6d_can_reader_node src/force6d_can_reader_node.cpp)

add_dependencies(force6d_can_reader_node ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

target_link_libraries(force6d_can_reader_node
  ${catkin_LIBRARIES}
  force6d_can_reader
)

target_include_directories(force6d_can_reader_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

###########
## Install ##
###########

install(TARGETS force6d_can_reader force6d_can_reader_node
  ARCHIVE DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION}
  FILES_MATCHING PATTERN "*.h"
)

install(DIRECTORY launch/
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}/launch
  FILES_MATCHING PATTERN "*.launch"
)

###########
## Testing ##
###########

