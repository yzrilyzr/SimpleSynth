project(LuaSynth)

set(LUA_DIR "${REFERENCE_DIR}/lua-5.4.8")

file(GLOB_RECURSE SRC_DIR_LIST "*.h" "*.hpp" "*.cpp")

file(GLOB_RECURSE LUA_SOURCES "${LUA_DIR}/src/*.c")
list(REMOVE_ITEM LUA_SOURCES "${LUA_DIR}/src/lua.c")

add_library(${PROJECT_NAME} SHARED ${SRC_DIR_LIST} ${LUA_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
"${CMAKE_SOURCE_DIR}/yzrutil/main"
"${CMAKE_SOURCE_DIR}/SimpleDSP/main"
"${CMAKE_SOURCE_DIR}/SimpleSynth/main"
"${LUA_DIR}/src"
${PROJECT_SOURCE_DIR}
)

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "${PROJECT_NAME}")
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

target_link_libraries(${PROJECT_NAME} PRIVATE yzrutil SimpleDSP SimpleSynth)