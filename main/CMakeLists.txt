project("SimpleSynth")

file(GLOB_RECURSE SRC_DIR_LIST "*.h" "*.hpp" "*.cpp")

add_library(${PROJECT_NAME} SHARED ${SRC_DIR_LIST})

target_include_directories(${PROJECT_NAME} PRIVATE
"${CMAKE_SOURCE_DIR}/yzrutil/main"
"${CMAKE_SOURCE_DIR}/SimpleDSP/main"
${PROJECT_SOURCE_DIR}
)
target_precompile_headers(${PROJECT_NAME} PRIVATE SimpleSynth.h)

if(MSVC)
   target_compile_options(${PROJECT_NAME} PRIVATE /MD)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        
    else()
        target_compile_options(${PROJECT_NAME} PRIVATE /O2 /Ob2 /Oi /Ot /GL)
        target_link_options(${PROJECT_NAME} PRIVATE /LTCG)
    endif()
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -O3 -flto)
    target_link_options(${PROJECT_NAME} PRIVATE -flto)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "${PROJECT_NAME}")
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

target_link_libraries(${PROJECT_NAME} PRIVATE yzrutil SimpleDSP)

# Static variant used by HPVMApp; keep the SHARED target above for other consumers.
add_library(${PROJECT_NAME}_static STATIC ${SRC_DIR_LIST})
target_include_directories(${PROJECT_NAME}_static PRIVATE
"${CMAKE_SOURCE_DIR}/yzrutil/main"
"${CMAKE_SOURCE_DIR}/SimpleDSP/main"
${PROJECT_SOURCE_DIR}
)
target_precompile_headers(${PROJECT_NAME}_static PRIVATE SimpleSynth.h)
if(MSVC)
   target_compile_options(${PROJECT_NAME}_static PRIVATE /MD)
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(${PROJECT_NAME}_static PRIVATE /O2 /Ob2 /Oi /Ot /GL)
        target_link_options(${PROJECT_NAME}_static PRIVATE /LTCG)
    endif()
else()
    target_compile_options(${PROJECT_NAME}_static PRIVATE -O3 -flto)
    target_link_options(${PROJECT_NAME}_static PRIVATE -flto)
endif()
set_target_properties(${PROJECT_NAME}_static PROPERTIES OUTPUT_NAME "${PROJECT_NAME}_static")
target_link_libraries(${PROJECT_NAME}_static PRIVATE yzrutil_static SimpleDSP_static)

