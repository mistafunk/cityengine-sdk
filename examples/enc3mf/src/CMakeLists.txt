cmake_minimum_required(VERSION 3.27)

get_property(ENC3MF_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT ENC3MF_MULTI_CONFIG AND NOT DEFINED CMAKE_BUILD_TYPE AND "$ENV{CMAKE_BUILD_TYPE}" STREQUAL "")
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type")
endif()

project(prt_enc3mf VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)

if(NOT prt_DIR AND NOT DEFINED ENV{prt_DIR})
    find_package(prt CONFIG QUIET)
    if(NOT prt_FOUND)
        if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
            set(PRT_PLATFORM win10-vc1444)
        elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
            set(PRT_PLATFORM rhel8-gcc142)
        else()
            message(FATAL_ERROR "The automatic PRT download supports Windows and Linux only. Set prt_DIR to your SDK's cmake directory.")
        endif()

        set(PRT_RELEASE 3.5.12540)
        FetchContent_Declare(prt
            URL "https://github.com/esri/cityengine-sdk/releases/download/${PRT_RELEASE}/esri_ce_sdk-${PRT_RELEASE}-${PRT_PLATFORM}-x86_64-rel-opt.zip"
            TLS_VERIFY ON
        )
        FetchContent_MakeAvailable(prt)
        set(prt_DIR "${prt_SOURCE_DIR}/cmake")
    endif()
endif()

if(NOT prt_FOUND)
    find_package(prt CONFIG REQUIRED)
endif()
message(STATUS "Using PRT ${PRT_VERSION_MAJOR}.${PRT_VERSION_MINOR}.${PRT_VERSION_MICRO} from ${prt_DIR}")

block(SCOPE_FOR VARIABLES PROPAGATE lib3mf_SOURCE_DIR)
    # A static lib3mf keeps the CityEngine plug-in a single shared library.
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(LIB3MF_BUILD_SHARED OFF)
    set(LIB3MF_TESTS OFF)
    FetchContent_Declare(lib3mf
        GIT_REPOSITORY https://github.com/3MFConsortium/lib3mf.git
        GIT_TAG v2.5.0
        GIT_SHALLOW TRUE
        GIT_SUBMODULES submodules/fast_float submodules/libzip submodules/zlib
    )
    FetchContent_MakeAvailable(lib3mf)
    # Keep upstream install rules out of the encoder package on CMake 3.27 too.
    set_property(DIRECTORY "${lib3mf_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)
endblock()

add_library(${PROJECT_NAME} SHARED main.cpp ThreeMFEncoder.cpp)
set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PRT_VERSION_MAJOR=${PRT_VERSION_MAJOR}
    PRT_VERSION_MINOR=${PRT_VERSION_MINOR}
)
target_include_directories(${PROJECT_NAME} PRIVATE ${PRT_INCLUDE_PATH})
target_link_libraries(${PROJECT_NAME} PRIVATE ${PRT_CORE_LIBRARY} lib3mf)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /bigobj /GR /EHsc)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_options(${PROJECT_NAME} PRIVATE -march=nocona -Wall -Wextra)
    target_link_options(${PROJECT_NAME} PRIVATE "LINKER:--exclude-libs,ALL")
    set_target_properties(${PROJECT_NAME} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        INSTALL_RPATH "$ORIGIN"
    )
endif()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/../install" CACHE PATH "Install prefix" FORCE)
endif()
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION lib LIBRARY DESTINATION lib)
install(FILES ../README.md ../../../LICENSE DESTINATION .)
install(FILES "${lib3mf_SOURCE_DIR}/LICENSE" DESTINATION licenses/lib3mf)
install(FILES "${lib3mf_SOURCE_DIR}/SDK/Credits.txt" DESTINATION licenses/lib3mf)

if(WIN32)
    set(CITYENGINE_ROOT "C:/Program Files/ArcGIS/CityEngine2026.1"
        CACHE PATH "CityEngine installation root for the install_into_cityengine target")
    add_custom_target(install_into_cityengine
        COMMAND "${CMAKE_COMMAND}"
            "-DCITYENGINE_ROOT=${CITYENGINE_ROOT}"
            "-DENCODER_FILE=$<TARGET_FILE:${PROJECT_NAME}>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/InstallCityEngine.cmake"
        DEPENDS ${PROJECT_NAME}
        VERBATIM
    )
endif()

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME esri_enc3mf)
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "3MF encoder for CityEngine SDK")
include(CPack)
