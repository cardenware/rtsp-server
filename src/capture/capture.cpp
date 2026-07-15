#include <chrono>
#include <thread>
#include <mutex>
#include <opencv2/opencv.hpp>

#include "capture.h"


CameraCapture::CameraCapture() {}


CameraCapture::~CameraCapture() {}


void CameraCapture::startCapture(StreamContext* ctx) {
    ctx->isRunning = true;
    std::thread t(&CameraCapture::threadCapture, ctx);
    t.detach();
}


void CameraCapture::threadCapture(StreamContext* ctx) {
    const char* videoSrc = std::getenv("VIDEO_SRC");
    if (!videoSrc) {
        std::cerr << "Error: Couldn't get video source" << std::endl;
        ctx->isRunning = false;
        return;
    }
    cv::VideoCapture cap(videoSrc);
    
    if (!cap.isOpened()) {
        std::cerr << "Error: Couldn't open the video." << std::endl;
        ctx->isRunning = false;
        return;
    }

    cv::Mat frame;

    auto prevTime = std::chrono::high_resolution_clock::now();
    int frameCount = 0;

    do {
        cap.read(frame);
        
        if (frame.empty()) {
            cap.set(cv::CAP_PROP_POS_FRAMES, 0);
            if (!cap.read(frame)) continue;
        }

        frameCount++;

        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsedTime = currentTime - prevTime;

        std::lock_guard<std::mutex> lock(ctx->mtx);

        if (ctx->width == 0 || ctx->height == 0) {
            ctx->width = frame.cols;
            ctx->height = frame.rows;
        }
        if (elapsedTime.count() >= 1.0) {
            double calculatedFps = frameCount / elapsedTime.count();
            ctx->fps = std::clamp(static_cast<int>(std::round(calculatedFps)), 1, 60);

            frameCount = 0;
            prevTime = currentTime;
        }

        ctx->lastFrame = frame.clone();

    } while(ctx->isRunning);

    ctx->isRunning = false;
}
