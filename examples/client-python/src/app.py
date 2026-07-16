import numpy as np
import cv2

from PySide6.QtCore import Qt, Slot
from PySide6.QtGui import QImage, QPixmap
from PySide6.QtWidgets import QMainWindow, QLabel
from ui.app import Ui_MainWindow

from rtsp_client import RTSPClient


class Client(QMainWindow):
    """Main application window for RTSP stream viewer.
    
    Manages the user interface and coordinates the display of frames
    from RTSP streams. Communicates with RTSPClient using PySide6 signals.
    """
    
    def __init__(self) -> None:
        """Initialize the main application window.
        
        Sets up the user interface, creates an RTSPClient instance,
        and connects signals for frame updates and FPS changes.
        """
        super().__init__()

        self.__ui = Ui_MainWindow()
        self.__ui.setupUi(self)

        self.__lbl_fps = QLabel("FPS: 0")
        self.__ui.statusbar.addWidget(self.__lbl_fps)

        self.__ui.btn_connect.clicked.connect(self.__on_btn_connect_clicked)

        self.__rtsp_client = RTSPClient()
        self.__rtsp_client.frame_ready.connect(self.__on_rtsp_client_frame_ready)
        self.__rtsp_client.fps_changed.connect(self.__on_rtsp_client_fps_changed)

    @Slot()
    def __on_btn_connect_clicked(self) -> None:
        """Handle connect button click event.
        
        Retrieves the RTSP URL from the input field and starts
        the connection to the remote stream.
        """
        self.__rtsp_client.start(self.__ui.line_edit_video_src.text())

    @Slot(np.ndarray)
    def __on_rtsp_client_frame_ready(self, frame: np.ndarray) -> None:
        """Update video display with a new frame.
        
        Converts BGR frame to RGB, resizes while maintaining aspect ratio,
        and displays it in the video label.
        
        :param frame: Video frame in BGR format (H x W x 3)
        :type frame: np.ndarray
        """
        frame_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        h, w, ch = frame_rgb.shape
        qimg = QImage(frame_rgb.data, w, h, ch * w, QImage.Format.Format_RGB888)

        pixmap = QPixmap.fromImage(qimg)
        pixmap = pixmap.scaled(
            self.__ui.lbl_video.size(), 
            Qt.AspectRatioMode.KeepAspectRatio, 
            Qt.TransformationMode.SmoothTransformation
        )

        self.__ui.lbl_video.setPixmap(pixmap)

    @Slot(int)
    def __on_rtsp_client_fps_changed(self, fps: int) -> None:
        """Update FPS display label.
        
        :param fps: Frames per second value to display
        :type fps: int
        """
        self.__lbl_fps.setText(f"FPS: {fps}")
