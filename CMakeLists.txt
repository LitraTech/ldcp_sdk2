cmake_minimum_required(VERSION 3.5)

project(ldcp_sdk2)

option(BUILD_DEVICE_MANAGER "Build device manager" OFF)

set(CMAKE_CXX_STANDARD 11)

set(SDK_SRC
  "src/litra/device/c1/data_types.cc"
  "src/litra/device/c1/device.cc"
  "src/litra/device/device_base.cc"
  "src/litra/ldcp/common.cc"
  "src/litra/ldcp/control/session.cc"
  "src/litra/ldcp/control/transport.cc"
  "src/litra/ldcp/data/session.cc"
  "src/litra/ldcp/data/transport.cc"
)
if(BUILD_DEVICE_MANAGER)
  set(SDK_SRC ${SDK_SRC}
    "src/litra/device/device_manager.cc"
    "src/litra/device/device_notifier.cc"
  )
endif()

set(ASIO_DIR "third_party/Asio/asio-1.18.0")
set(RAPIDJSON_DIR "third_party/RapidJSON/rapidjson-1.1.0")

add_library(${PROJECT_NAME}
  STATIC
    ${SDK_SRC}
)

set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "")

target_include_directories(${PROJECT_NAME}
  PUBLIC
    "include"
  PRIVATE
    "src"
    "${ASIO_DIR}/include"
    "${RAPIDJSON_DIR}/include"
)

add_definitions(-DASIO_DISABLE_VISIBILITY)

if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  set(SDK_LIB_DEPS pthread)
  if(BUILD_DEVICE_MANAGER)
    set(SDK_LIB_DEPS ${SDK_LIB_DEPS} avahi-common avahi-client)
  endif()
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  add_definitions(-D_WIN32_WINNT=0x0601)
  set(SDK_LIB_DEPS WS2_32.Lib)
  if(BUILD_DEVICE_MANAGER)
    set(BONJOUR_SDK_DIR "C:/Program Files/Bonjour SDK" CACHE STRING "Directory of Bonjour SDK")
    target_include_directories(${PROJECT_NAME} PRIVATE "${BONJOUR_SDK_DIR}/Include")
    if(${CMAKE_SIZEOF_VOID_P} EQUAL 8)
      set(SDK_LIB_DEPS ${SDK_LIB_DEPS} "${BONJOUR_SDK_DIR}/Lib/x64/dnssd.lib")
    else()
      set(SDK_LIB_DEPS ${SDK_LIB_DEPS} "${BONJOUR_SDK_DIR}/Lib/Win32/dnssd.lib")
    endif()
  endif()
endif()

target_link_libraries(${PROJECT_NAME} INTERFACE ${SDK_LIB_DEPS})
