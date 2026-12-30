project("FFmpegSynth")

# 使用带视频编码器的完整 FFmpeg 构建（BLPlayer 的视频渲染需要 libx264/libx265/swscale）
set(FFMPEG_DIR "${REFERENCE_DIR}/ffmpeg-8.0.1-full_build-shared")
# HPVMApp 静态链接用的 FFmpeg 9.x（avcodec-63 / avformat-63 / avutil-61），音频 SDK。
set(FFMPEG63_DIR "${REFERENCE_DIR}/ffmpeg/ffmpeg-audio-sdk")

file(GLOB_RECURSE SRC_DIR_LIST "*.h" "*.hpp" "*.cpp")

add_library(${PROJECT_NAME} SHARED ${SRC_DIR_LIST})

target_include_directories(${PROJECT_NAME} PRIVATE
"${CMAKE_SOURCE_DIR}/yzrutil/main"
"${CMAKE_SOURCE_DIR}/SimpleDSP/main"
"${CMAKE_SOURCE_DIR}/SimpleSynth/main"
"${FFMPEG_DIR}/include"
${PROJECT_SOURCE_DIR}
)

target_link_directories(${PROJECT_NAME} PRIVATE "${FFMPEG_DIR}/lib")

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "${PROJECT_NAME}")
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

target_link_libraries(${PROJECT_NAME} PRIVATE yzrutil SimpleDSP SimpleSynth avcodec avformat avutil)

# 把 FFmpeg 运行时 DLL 拷到输出目录，避免启动时找不到 DLL
file(GLOB FFMPEG_RUNTIME_DLLS "${FFMPEG_DIR}/bin/*.dll")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${FFMPEG_RUNTIME_DLLS} $<TARGET_FILE_DIR:${PROJECT_NAME}>
)

# Static variant used by HPVMApp; keep the SHARED target above for other consumers.
# FFmpeg itself is still used through its import libraries (shared ffmpeg build).
add_library(${PROJECT_NAME}_static STATIC ${SRC_DIR_LIST})
target_include_directories(${PROJECT_NAME}_static PRIVATE
"${CMAKE_SOURCE_DIR}/yzrutil/main"
"${CMAKE_SOURCE_DIR}/SimpleDSP/main"
"${CMAKE_SOURCE_DIR}/SimpleSynth/main"
"${FFMPEG63_DIR}/include"
${PROJECT_SOURCE_DIR}
)
# PUBLIC so the FFmpeg import-library search path propagates to HPVMApp at final link.
target_link_directories(${PROJECT_NAME}_static PUBLIC "${FFMPEG63_DIR}/lib")
set_target_properties(${PROJECT_NAME}_static PROPERTIES OUTPUT_NAME "${PROJECT_NAME}_static")
target_link_libraries(${PROJECT_NAME}_static PRIVATE yzrutil_static SimpleDSP_static SimpleSynth_static avcodec avformat avutil)
# Copy the FFmpeg 9.x runtime DLLs (avcodec-63 / avformat-63 / avutil-61) next to HPVMApp.
file(GLOB FFMPEG63_RUNTIME_DLLS "${FFMPEG63_DIR}/bin/*.dll")
add_custom_command(TARGET ${PROJECT_NAME}_static POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${FFMPEG63_RUNTIME_DLLS} "${CMAKE_BINARY_DIR}/bin"
)

