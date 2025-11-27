cmake_minimum_required (VERSION 2.8)
project(tinyraytracer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP)
if(OPENMP_FOUND)
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
endif()

# 查找jsoncpp依赖
find_package(PkgConfig)
pkg_check_modules(JSONCPP jsoncpp)
if(JSONCPP_FOUND)
  include_directories(${JSONCPP_INCLUDE_DIRS})
  link_directories(${JSONCPP_LIBRARY_DIRS})
  add_definitions(${JSONCPP_CFLAGS_OTHER})
else()
  # 如果没有找到系统安装的jsoncpp，尝试使用本地版本
  include_directories(thirdparty/jsoncpp/include)
  add_subdirectory(thirdparty/jsoncpp)
  set(JSONCPP_LIBRARIES jsoncpp_lib)
endif()

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB SOURCES *.h *.cpp)
add_executable(${PROJECT_NAME} ${SOURCES})

# 链接jsoncpp库
target_link_libraries(${PROJECT_NAME} ${JSONCPP_LIBRARIES})

