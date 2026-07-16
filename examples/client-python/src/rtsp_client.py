import time

import threading

import numpy as np
import cv2

from PySide6.QtCore import QObject, Signal


class RTSPClient(QObject):
    """RTSP stream client for frame capture and emission.
    
    Handles connection to RTSP streams and emits frames via PySide6 signals.
    Frame reading is performed in a separate thread to prevent UI blocking.
    """
    
    frame_ready = Signal(np.ndarray)
    fps_changed = Signal(int)

    def __init__(self) -> None:
        """Initialize the RTSP client.
        
        Calls parent QObject constructor and initializes instance variables.
        """
        super().__init__()

        self.__is_running = False
        self.__producer_thread = None
        self.__video_capture = None

        self.__last_fps = 0

        self.__video_shape = (0, 0)

    def clear_queue(self) -> None:
        """Clear the frame queue.
        
        Discards all pending frames in the queue to avoid processing
        stale frames after disconnection.
        """
        while not self.__frame_queue.empty:
            self.__frame_queue.get()

    def start(self, url: str) -> None:
        """Start connection to an RTSP stream.
        
        Validates the URL, establishes the OpenCV connection, and launches
        the producer thread for frame reading. Non-blocking; connection
        occurs in the background.
        
        :param url: RTSP stream URL (e.g., rtsp://localhost:8554/stream)
        :type url: str
        """
        if not url.startswith("rtsp://"):
            print("Invalid RTSP url")
            return
     
        self.__video_capture = cv2.VideoCapture(
            url,
            cv2.CAP_FFMPEG,
            [cv2.CAP_PROP_OPEN_TIMEOUT_MSEC, 1000]
        )

        if not self.__video_capture.isOpened():
            print(f"Failed to load the video from source: {url}")
            return
        
        self.__video_shape = (
            int(self.__video_capture.get(
                cv2.CAP_PROP_FRAME_HEIGHT
            )),
            int(self.__video_capture.get(
                cv2.CAP_PROP_FRAME_WIDTH
            )),
            3
        )
        self.__is_running = True

        self.__producer_thread = threading.Thread(target=self.__producer, daemon=True)
        self.__producer_thread.start()
        
    def __producer(self) -> None:
        """Producer thread: reads frames and emits signals.
        
        Executed in a separate thread. Continuously reads frames from the RTSP
        stream, calculates FPS every second, and emits corresponding signals
        to notify the UI. Reading stops if capture fails or __is_running is False.
        """
        frame_count = 0
        prev_time = time.time()

        while self.__is_running:
            if not self.__video_capture.isOpened():
                self.__is_running = False
                return
            
            ret, frame = self.__video_capture.read()
            
            if not ret:
                self.frame_ready.emit(
                    np.zeros(shape=self.__video_shape, dtype=np.uint8)
                )
                self.fps_changed.emit(0)
                self.__is_running = False
                return
            
            frame_count += 1
            current_time = time.time()

            if current_time - prev_time >= 1:
                if frame_count != self.__last_fps:
                    self.fps_changed.emit(frame_count)
                    self.__last_fps = frame_count
                prev_time = current_time
                frame_count = 0

            self.frame_ready.emit(frame)
