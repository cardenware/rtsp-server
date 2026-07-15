# RTSP Server

A Windows-based RTSP (Real Time Streaming Protocol) server that captures video frames and streams them via H.264 encoding using GStreamer.

## Features

- Real-time video streaming via RTSP protocol
- H.264 video encoding with x264
- OpenCV-based video capture (camera or file)
- Configurable frame rate (up to 60 FPS)
- Windows service support
- Runs as console application or service

## Requirements

### Libraries

1. **OpenCV** (4.5+)
   - Download: https://opencv.org/releases/
   - Used for: Video capture and frame processing
   
2. **GStreamer** (1.18+)
   - Download: https://gstreamer.freedesktop.org/download/
   - Used for: RTSP streaming, video encoding, pipeline management
   - Make sure to install the full development version with plugins

3. **CMake** (4.0+)
   - Download: https://cmake.org/download/
   - Used for: Build system

4. **Visual Studio 2019+** or **Visual Studio Build Tools**
   - Required for: C++ compilation on Windows

## Installation

### 1. Install Dependencies

#### OpenCV
1. Download from https://opencv.org/releases/
2. Extract to a known location (e.g., `C:\OpenCV`)
3. CMake will find it automatically if in PATH, or specify during build

#### GStreamer
1. Download from https://gstreamer.freedesktop.org/download/
2. Install to a known location (e.g., `C:\gstreamer`)
3. Use the installer with "Complete" installation option

#### CMake
1. Download and install from https://cmake.org/download/
2. Add to PATH during installation

### 2. Clone Repository

```bash
git clone https://github.com/yourusername/rtsp-server.git
cd rtsp-server
```

## Building

### 1. Create Build Directory

```powershell
mkdir build
cd build
```

### 2. Configure with CMake

**PowerShell:**
```powershell
cmake -B build -DGSTREAMER_DIR=C:\gstreamer ..
```

> Replace `C:\gstreamer` with your GStreamer installation path. You can add a custom OpenCV path also by configuring `OpenCV_DIR` path

### 3. Build

```powershell
cd .\build\
cmake --build .
```

## Running

### 1. Set Video Source (Required)

The application requires a video source specified via the `VIDEO_SRC` environment variable.

**PowerShell:**
```powershell
$env:VIDEO_SRC="C:\path\to\your\video.mp4"
.\Debug\rtsp_server.exe
```

Or use a webcam (OpenCV device index):
```powershell
$env:VIDEO_SRC="0"
.\Debug\rtsp_server.exe
```

### 2. Access Stream

Once running, access the stream at:
```
rtsp://127.0.0.1:554/video
```

**Test with FFmpeg:**

FFmpeg:
```bash
ffplay -rtsp_transport tcp rtsp://127.0.0.1:554/video
```

**Output:**
```
GStreamer initialized
Waiting for video frame size...
Frame size: width=1920; height=1920
RTSP server attach OK, source id = 1
RTSP stream isRunning on rtsp://127.0.0.1:554/video (Press CTRL+C to quit)
```

## Troubleshooting

### "Couldn't get video source"
- Ensure `VIDEO_SRC` environment variable is set
- Verify the video file path exists and is readable

### "Couldn't open the video"
- Check if the video file format is supported (MP4, WebM, AVI, etc.)
- For webcam, try: `set VIDEO_SRC=0` (or check device index)

### GStreamer plugins not found
- Verify GStreamer installation includes all required plugins
- Check `GST_PLUGIN_PATH` environment variable points to plugin directory
- Reinstall GStreamer with "Complete" option

### Port 554 already in use
- RTSP uses port 554. If in use, edit [src/streaming.cpp](src/streaming.cpp) line ~360 and change port number

## License

MIT License - See LICENSE file for details
