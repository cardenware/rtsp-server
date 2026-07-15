#include <iostream>
#include <filesystem>
#include <thread>
#include <gst/app/gstappsrc.h>
#include <gst/rtsp-server/rtsp-server.h>

#include "streaming.h"


RTSPStreaming::RTSPStreaming() {
    m_ctx.fps = 60;
    m_ctx.width = 0;
    m_ctx.height = 0;
}


RTSPStreaming::~RTSPStreaming() {
    m_ctx.isRunning = false;
    if (m_loop) {
        g_main_loop_quit(m_loop);
    }
}


void RTSPStreaming::needDataCallback(GstElement* appsrc, guint, gpointer user_data) {
    auto* ctx = static_cast<StreamContext*>(user_data);

    cv::Mat frame;
    {
        std::lock_guard<std::mutex> lock(ctx->mtx);
        
        if (ctx->lastFrame.empty()) {
            return;
        }

        frame = ctx->lastFrame.clone();
    }

    if (frame.empty()) {
        return;
    }

    const int size = frame.total() * frame.elemSize();
    GstBuffer* buffer = gst_buffer_new_allocate(nullptr, size, nullptr);
    GstMapInfo map;

    gst_buffer_map(buffer, &map, GST_MAP_WRITE);
    memcpy(map.data, frame.data, size);
    gst_buffer_unmap(buffer, &map);

    GST_BUFFER_PTS(buffer) = gst_util_uint64_scale(ctx->frameCount, GST_SECOND, ctx->fps);
    GST_BUFFER_DURATION(buffer) = gst_util_uint64_scale(1, GST_SECOND, ctx->fps);
    ctx->frameCount++;

    GstFlowReturn ret;
    g_signal_emit_by_name(appsrc, "push-buffer", buffer, &ret);
    gst_buffer_unref(buffer);
}


void RTSPStreaming::mediaConfigureCallback(GstRTSPMediaFactory* , GstRTSPMedia* media, gpointer user_data) {
    std::cout
        << "========== media_configure =========="
        << std::endl;

    auto* ctx = static_cast<StreamContext*>(user_data);
    
    ctx->frameCount = 0;

    std::cout
        << "Context:" << std::endl
        << "  width  = " << ctx->width << std::endl
        << "  height = " << ctx->height << std::endl
        << "  fps    = " << ctx->fps << std::endl;

    GstElement* element =
        gst_rtsp_media_get_element(media);

    if (!element) {

        std::cout
            << "ERROR: gst_rtsp_media_get_element returned nullptr"
            << std::endl;

        return;
    }

    std::cout
        << "Pipeline element obtained successfully"
        << std::endl;

    GstElement* appsrc =
        gst_bin_get_by_name(
            GST_BIN(element),
            "videosrc"
        );

    if (!appsrc) {

        std::cout
            << "ERROR: Could not find appsrc 'videosrc'"
            << std::endl;

        std::cout
            << "Pipeline dump:"
            << std::endl;

        GstIterator* it =
            gst_bin_iterate_elements(
                GST_BIN(element)
            );

        GValue item = G_VALUE_INIT;

        gboolean done = FALSE;

        do {

            switch (gst_iterator_next(it, &item)) {

            case GST_ITERATOR_OK:
            {
                GstElement* elem =
                    GST_ELEMENT(
                        g_value_get_object(&item)
                    );

                std::cout
                    << "  element: "
                    << GST_ELEMENT_NAME(elem)
                    << std::endl;

                g_value_reset(&item);

                break;
            }

            case GST_ITERATOR_RESYNC:
                gst_iterator_resync(it);
                break;

            case GST_ITERATOR_ERROR:
            case GST_ITERATOR_DONE:
                done = TRUE;
                break;
            }
        } while (!done);

        gst_iterator_free(it);

        gst_object_unref(element);

        return;
    }

    std::cout
        << "Found appsrc 'videosrc'"
        << std::endl;

    GstCaps* caps = gst_caps_new_simple(
        "video/x-raw",
        "format", G_TYPE_STRING, "BGR",
        "width", G_TYPE_INT, ctx->width,
        "height", G_TYPE_INT, ctx->height,
        "framerate", GST_TYPE_FRACTION, ctx->fps, 1,
        nullptr
    );

    gchar* capsStr =
        gst_caps_to_string(caps);

    std::cout
        << "Setting caps:" << std::endl
        << "  " << capsStr
        << std::endl;

    g_free(capsStr);

    g_object_set(
        G_OBJECT(appsrc),
        "caps", caps,
        "stream-type", GST_APP_STREAM_TYPE_STREAM,
        "format", GST_FORMAT_TIME,
        "is-live", TRUE,
        "block", FALSE,
        "do-timestamp", FALSE,
        nullptr
    );

    std::cout
        << "Configured appsrc properties successfully"
        << std::endl;

    gst_caps_unref(caps);

    g_signal_connect(
        appsrc,
        "need-data",
        G_CALLBACK(needDataCallback),
        ctx
    );

    std::cout
        << "Connected need-data callback"
        << std::endl;

    GstState state;
    GstState pending;

    gst_element_get_state(
        element,
        &state,
        &pending,
        0
    );

    std::cout
        << "Pipeline state:" << std::endl
        << "  current = "
        << gst_element_state_get_name(state)
        << std::endl
        << "  pending = "
        << gst_element_state_get_name(pending)
        << std::endl;

    std::cout
        << "========== media_configure done =========="
        << std::endl;

    gst_object_unref(appsrc);
    gst_object_unref(element);
}


int RTSPStreaming::runStreamServer() {
    try {
        char exePath[MAX_PATH];
        GetModuleFileNameA(nullptr, exePath, MAX_PATH);

        std::filesystem::path exeDir =
            std::filesystem::path(exePath).parent_path();

        std::string gst_bin =
            exeDir.string();

        std::string gst_plugins =
            (exeDir / "gstreamer-1.0").string();

        DWORD size = GetEnvironmentVariableA("PATH", nullptr, 0);
        std::string current_path;

        if (size > 0) {
            current_path.resize(size);
            GetEnvironmentVariableA("PATH", current_path.data(), size);

            if (!current_path.empty() && current_path.back() == '\0') {
                current_path.pop_back();
            }
        }

        std::string new_path =
            gst_bin + ";" + current_path;

        SetEnvironmentVariableA("PATH", new_path.c_str());
        SetEnvironmentVariableA("GST_PLUGIN_PATH", gst_plugins.c_str());
        SetEnvironmentVariableA("GST_PLUGIN_SYSTEM_PATH", gst_plugins.c_str());
        SetEnvironmentVariableA("GST_DEBUG", "*:0");
        SetEnvironmentVariableA("GST_TRACERS", "");
            
        gst_init(nullptr, nullptr);
        std::cout << "GStreamer initialized" << std::endl;

        gst_debug_set_active(FALSE);
        gst_debug_remove_log_function(gst_debug_log_default);

        CameraCapture capture;
        capture.startCapture(&m_ctx);

        int retryCount = 0, maxRetry = 10;
        std::cout << "Waiting for video frame size..." << std::endl;
        do {
            if (!m_ctx.isRunning) {
                std::cerr << "Capture terminated unexpectedly" << std::endl;
                return 3;
            }

            if (m_ctx.width > 0 && m_ctx.height > 0) {
                std::cout
                    << "Frame size: width=" 
                    << m_ctx.width 
                    << ";" 
                    << " height=" 
                    << m_ctx.height 
                    << std::endl;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            retryCount++;
        } while (retryCount <= maxRetry);

        GstRTSPServer* server = gst_rtsp_server_new();
        if (!server) {
            std::cerr << "gst_rtsp_server_new() returned nullptr" << std::endl;
            m_ctx.isRunning = false;
            return 4;
        }

        gst_rtsp_server_set_service(server, "554");
        
        GstRTSPMountPoints* mounts = gst_rtsp_server_get_mount_points(server);
        if (!mounts) {
            std::cerr << "gst_rtsp_server_get_mount_points() returned nullptr" << std::endl;
            g_object_unref(server);
            m_ctx.isRunning = false;
            return 5;
        }

        GstRTSPMediaFactory* factory = gst_rtsp_media_factory_new();
        if (!factory) {
            std::cerr << "gst_rtsp_media_factory_new() returned nullptr" << std::endl;
            g_object_unref(mounts);
            g_object_unref(server);
            m_ctx.isRunning = false;
            return 6;
        }

        std::string launch =
            "( appsrc name=videosrc is-live=true format=time block=true "
            "! queue max-size-buffers=5 max-size-bytes=0 max-size-time=0 "
            "! video/x-raw,format=BGR,width=" +
            std::to_string(m_ctx.width) +
            ",height=" +
            std::to_string(m_ctx.height) +
            ",framerate=" +
            std::to_string(m_ctx.fps) +
            "/1 "
            "! videoconvert "
            "! queue max-size-buffers=5 max-size-bytes=0 max-size-time=0 "
            "! video/x-raw,format=I420 "
            "! x264enc tune=zerolatency speed-preset=ultrafast bitrate=2000 key-int-max=15 "
            "! h264parse "
            "! queue "
            "! rtph264pay name=pay0 pt=96 config-interval=1 )";

        std::cout << "Pipeline RTSP: " << launch << std::endl;

        gst_rtsp_media_factory_set_launch(factory, launch.c_str());
        gst_rtsp_media_factory_set_shared(factory, TRUE);

        g_signal_connect(factory, "media-configure", G_CALLBACK(mediaConfigureCallback), &m_ctx);

        gst_rtsp_mount_points_add_factory(mounts, "/video", factory);
        g_object_unref(mounts);

        guint attachId = gst_rtsp_server_attach(server, nullptr);
        if (attachId == 0) {
            std::cerr << "Failed to attach server." << std::endl;
            g_object_unref(server);
            m_ctx.isRunning = false;
            return 7;
        }

        std::cout << "RTSP server attach OK, source id = " << attachId << std::endl;
        std::cout << "RTSP stream isRunning on rtsp://127.0.0.1:554/video (Press CTRL+C to quit)" << std::endl;

        m_loop = g_main_loop_new(nullptr, FALSE);
        if (!m_loop) {
            std::cerr << "g_main_loop_new() returned nullptr" << std::endl;
            g_object_unref(server);
            m_ctx.isRunning = false;
            return 8;
        }

        g_main_loop_run(m_loop);

        m_ctx.isRunning = false;

        g_main_loop_unref(m_loop);
        m_loop = nullptr;
        g_object_unref(server);

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Failed to run the stream server: " << e.what() << std::endl;
        return -1;
    }
}
