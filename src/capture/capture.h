#pragma once

#include <mutex>
#include <atomic>

#include <opencv2/opencv.hpp>
#include <gst/gst.h>


typedef struct streamContext {
    std::mutex mtx;
    cv::Mat lastFrame;
    int width = 0, height = 0;
    int fps = 0;
    guint64 frameCount = 0;
    std::atomic<bool> isRunning = false;
} StreamContext;


class CameraCapture {
    public:
        CameraCapture();
        ~CameraCapture();

        void startCapture(StreamContext* ctx);
    private:
        static void threadCapture(StreamContext* ctx);
};
