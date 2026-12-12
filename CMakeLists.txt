cmake_minimum_required(VERSION 3.18)

project(libsem VERSION 1.1 LANGUAGES CXX)

# includes
set(INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/Include/libsem/semaphore.hpp")

# sources
set(SOURCES "")

# platform macros
set(PLATFORM_DEFINES "")

if(WIN32)

    list(APPEND PLATFORM_DEFINES LIB_WIN)
    list(APPEND SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Source/semaphore_win32.cpp)

elseif(UNIX)
    
    if(APPLE)

        list(APPEND PLATFORM_DEFINES LIB_APPLE)
        list(APPEND SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Source/semaphore_apple.cpp)

    else()

        list(APPEND PLATFORM_DEFINES LIB_UNIX)
        list(APPEND SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Source/semaphore_unix.cpp)

    endif()

endif()

# decl lib
add_library(${PROJECT_NAME} STATIC ${SOURCES} ${INCLUDES})


# props
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SOURCES} ${INCLUDES})
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_target_properties(${PROJECT_NAME} PROPERTIES
    DEBUG_POSTFIX "-dbg"
    PREFIX ""
    IMPORT_PREFIX ""
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/Bin"
)

# includes
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)

# macros
target_compile_definitions(${PROJECT_NAME} PUBLIC ${PLATFORM_DEFINES})
