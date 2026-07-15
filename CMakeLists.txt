cmake_minimum_required(VERSION 4.1.0)

project(rtsp_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "src/*.h")

add_executable(rtsp_server ${SOURCES} ${HEADERS})

find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

set(OPENCV_BIN_DIR "${OpenCV_DIR}/x64/vc16/bin")
set(GSTREAMER_DIR "" CACHE PATH "GStreamer installation")

target_include_directories(rtsp_server PRIVATE
    src/
    "${GSTREAMER_DIR}/include/gstreamer-1.0"
    "${GSTREAMER_DIR}/include/glib-2.0"
    "${GSTREAMER_DIR}/lib/glib-2.0/include"
)

target_link_directories(rtsp_server PRIVATE
    "${GSTREAMER_DIR}/lib"
)

target_link_libraries(rtsp_server PRIVATE
    ${OpenCV_LIBS}
    gstreamer-1.0
    gstrtspserver-1.0
    gobject-2.0
    glib-2.0
)

function(copy_runtimes TARGET)

    set(GST_BIN "${GSTREAMER_DIR}/bin")
    set(GST_PLUGINS "${GSTREAMER_DIR}/lib/gstreamer-1.0")

    # GStreamer Runtime DLLs
    set(GST_RUNTIME_DLLS
        gstreamer-1.0-0.dll
        gstbase-1.0-0.dll
        gstapp-1.0-0.dll
        gstvideo-1.0-0.dll
        gstnet-1.0-0.dll
        gstpbutils-1.0-0.dll
        gstcodecparsers-1.0-0.dll
        gstallocators-1.0-0.dll
        gstaudio-1.0-0.dll
        gsttag-1.0-0.dll

        gstrtspserver-1.0-0.dll
        gstrtsp-1.0-0.dll
        gstrtp-1.0-0.dll
        gstsdp-1.0-0.dll

        glib-2.0-0.dll
        gobject-2.0-0.dll
        gio-2.0-0.dll
        gmodule-2.0-0.dll

        intl-8.dll
        orc-0.4-0.dll
        ffi-7.dll
        pcre2-8-0.dll
        z-1.dll

        # Encoder x264
        x264-164.dll
    )

    foreach(DLL ${GST_RUNTIME_DLLS})
        add_custom_command(TARGET ${TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${GST_BIN}/${DLL}"
                "$<TARGET_FILE_DIR:${TARGET}>"
            VERBATIM
        )
    endforeach()

    # Plugins required by the pipeline
    set(GST_PLUGIN_DLLS
        gstapp.dll
        gstcoreelements.dll
        gstvideoconvertscale.dll
        gstvideoparsersbad.dll
        gstx264.dll
        gstrtp.dll
        gstrtpmanager.dll
    )

    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${TARGET}>/gstreamer-1.0"
        VERBATIM
    )

    foreach(PLUGIN ${GST_PLUGIN_DLLS})
        add_custom_command(TARGET ${TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${GST_PLUGINS}/${PLUGIN}"
                "$<TARGET_FILE_DIR:${TARGET}>/gstreamer-1.0"
            VERBATIM
        )
    endforeach()

    # OpenCV bins
    add_custom_command(TARGET ${TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${OPENCV_BIN_DIR}"
            "$<TARGET_FILE_DIR:${TARGET}>"
        VERBATIM
    )

endfunction()

copy_runtimes(rtsp_server)
