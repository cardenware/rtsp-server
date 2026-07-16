"""RTSP Client GUI Application.

Main entry point that initializes and runs the RTSP stream viewer application.
"""

from PySide6.QtWidgets import QApplication
from app import Client


def main() -> None:
    """Initialize and run the RTSP Client GUI application.
    
    Creates a QApplication instance, initializes the main window,
    and starts the event loop.
    
    :returns: None
    :rtype: None
    """
    app = QApplication([])

    client = Client()
    client.show()
    
    app.exec()


if __name__ == "__main__":
    main()
