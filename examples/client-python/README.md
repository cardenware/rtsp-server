# RTSP Python Client Viewer

Lightweight PySide6 GUI for viewing RTSP streams in real-time.

## Requirements

- UV 0.9.2+
- Python 3.14+

## Installation

```powershell
cd client-python
uv sync
```

## Usage

```powershell
cd src
uv run main.py
```

Enter RTSP URL (e.g., `rtsp://127.0.0.1:554/stream`) and click **Connect**.

## Architecture

- `main.py` - Entry point
- `app.py` - Main GUI window
- `rtsp_client.py` - RTSP stream handler
- `ui/` - Auto-generated PySide6 UI

## Features

- Real-time RTSP streaming
- Live FPS monitoring
- Non-blocking UI (frames read in separate thread)
- Simple interface
