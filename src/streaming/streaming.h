#pragma once

#include "../capture/capture.h"

#include <windows.h>
#include <string>
#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>


class RTSPStreaming {
public:
    RTSPStreaming();
    ~RTSPStreaming();

    int runStreamServer();

private:
    StreamContext m_ctx;
    GMainLoop* m_loop = nullptr;

    static void needDataCallback(GstElement* appsrc, guint, gpointer user_data);
    static void mediaConfigureCallback(GstRTSPMediaFactory* factory, GstRTSPMedia* media, gpointer user_data);
};
