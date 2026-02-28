# This is the top level CMakeLists.txt file.

cmake_minimum_required(VERSION 2.8)

# The command project(<PROJECT-NAME>) sets following variables:
# PROJECT_SOURCE_DIR
# PROJECT_BINARY_DIR
# <PROJECT-NAME>_SOURCE_DIR
# <PROJECT-NAME>_SOURCE_DIR
project(GT)
set(BUILD_SHARED_LIBS ON)

# In order to set to debug, cmake -DCMAKE_BUILD_TYPE=Debug
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

# Load some macros.
set(CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};/usr/share/root/cmake/")
find_package(ROOT)
find_package(Boost COMPONENTS thread filesystem)

# Machine depenent settings.
if("$ENV{HOSTNAME}" STREQUAL "smrc-chi22.ronin.roncap.com")
  set(CMAKE_INSTALL_PREFIX /home/mercator1/paramjobs/gtapp)
  set(OPTIONLIBS_INCLUDE_DIR "/home/mercator1/download/OptionLibs/include")
  link_directories("/home/mercator1/download/lib64")
elseif("$ENV{HOSTNAME}" STREQUAL "wron-mrct06.ronin.roncap.com")
  set(CMAKE_INSTALL_PREFIX /home/jelee/gtapp)
  set(OPTIONLIBS_INCLUDE_DIR "${HOME}/gtdev/OptionLibs/include")
  link_directories("/usr/local/lib64")
endif()

# Include directories.
set(ROOT_INCLUDE_DIR "/usr/include/root/")
include_directories(${OPTIONLIBS_INCLUDE_DIR})
include_directories(${ROOT_INCLUDE_DIR})
include_directories(${PROJECT_SOURCE_DIR}/source/include)
include_directories(${PROJECT_SOURCE_DIR}/source/include/gtlib_gui) # Needed for dict generation.


# Single directory for all the libraries and executables.
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib64)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)

# This is to avoid having to set LD_LIBRARY_PATH.
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_RPATH}:$ORIGIN/../lib64/")


# -w inhibits all warnings.
set(CMAKE_CXX_FLAGS "-w -std=c++11")


add_subdirectory(source/src)
add_subdirectory(source/bin)
