cmake_minimum_required(VERSION 3.16)
project(t265_nt_bridge CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RS_ROOT "" CACHE PATH "librealsense install prefix")
set(WPILIB_ROOT "" CACHE PATH "Folder with unpacked ntcore/wpinet/wpiutil headers + libs")

add_executable(t265-bridge
  src/main.cpp
  src/PoseOrigin.cpp
  src/T265PoseSource.cpp
  src/MountIndependentHeading.cpp
  src/NetworkTablesPosePublisher.cpp)

target_include_directories(t265-bridge PRIVATE
  ${RS_ROOT}/include
  ${WPILIB_ROOT}/ntcore-cpp-headers
  ${WPILIB_ROOT}/wpinet-cpp-headers
  ${WPILIB_ROOT}/wpiutil-cpp-headers)

target_link_libraries(t265-bridge PRIVATE
  ${RS_ROOT}/lib/librealsense2.so
  ${WPILIB_ROOT}/ntcore-cpp-linuxathena/linux/athena/shared/libntcore.so
  ${WPILIB_ROOT}/wpinet-cpp-linuxathena/linux/athena/shared/libwpinet.so
  ${WPILIB_ROOT}/wpiutil-cpp-linuxathena/linux/athena/shared/libwpiutil.so
  pthread)

set_target_properties(t265-bridge PROPERTIES
  BUILD_RPATH "$ORIGIN/lib"
  INSTALL_RPATH "$ORIGIN/lib")
