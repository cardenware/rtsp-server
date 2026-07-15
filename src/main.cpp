#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <csignal>
#include <winsvc.h>
#include <opencv2/core/utils/logger.hpp>

#include "streaming/streaming.h"


// Global variables
static SERVICE_STATUS g_ServiceStatus = { 0 };
static SERVICE_STATUS_HANDLE g_StatusHandle = NULL;
static HANDLE g_ServiceStopEvent = INVALID_HANDLE_VALUE;
static RTSPStreaming* g_pStreaming = nullptr;
static RTSPStreaming* g_pStreamingService = nullptr;

// Service control handler
void WINAPI ServiceCtrlHandler(DWORD dwCtrl);
// Service main function
void WINAPI ServiceMain(DWORD argc, LPTSTR* argv);
bool IsRunAsService();
void signalHandler(int signal);


int main(int argc, char* argv[]) {
    cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_SILENT);
    try {
        if (IsRunAsService()) {
            // Run as service
            SERVICE_TABLE_ENTRY ServiceTable[] = {
                { (LPSTR)"RTSPServer", ServiceMain },
                { NULL, NULL }
            };
            
            if (!StartServiceCtrlDispatcher(ServiceTable)) {
                return GetLastError();
            }
        } else {
            // Run as console app
            std::signal(SIGINT, signalHandler);

            RTSPStreaming streaming;
            g_pStreaming = &streaming;
            return streaming.runStreamServer();
        }
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Failed to initialize the application: " << e.what() << std::endl;
        return -1;
    }
}


void WINAPI ServiceCtrlHandler(DWORD dwCtrl) {
    switch (dwCtrl) {
    case SERVICE_CONTROL_STOP:
    case SERVICE_CONTROL_SHUTDOWN:
        g_ServiceStatus.dwCurrentState = SERVICE_STOP_PENDING;
        SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
        SetEvent(g_ServiceStopEvent);
        break;
    default:
        break;
    }
}


void WINAPI ServiceMain(DWORD argc, LPTSTR* argv) {
    g_StatusHandle = RegisterServiceCtrlHandler("StreamServer", ServiceCtrlHandler);
    if (!g_StatusHandle) {
        return;
    }

    // Report state: init
    g_ServiceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    g_ServiceStatus.dwCurrentState = SERVICE_RUNNING;
    g_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    g_ServiceStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    try {
        RTSPStreaming streaming;
        g_pStreamingService = &streaming;
        g_pStreaming = &streaming;

        int result = streaming.runStreamServer();
    }
    catch (const std::exception& e) {
        std::cerr << "Failed to run the stream: " << e.what() << std::endl;
    }
    catch (...) {
        std::cerr << "Unknown exception in ServiceMain" << std::endl;
    }

    // Report state: stopped
    g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    if (g_ServiceStopEvent) {
        CloseHandle(g_ServiceStopEvent);
    }
}


bool IsRunAsService() {
    return GetConsoleWindow() == NULL;
}


void signalHandler(int signal) {
    std::cout << "Interrupt signal received (Ctrl+C)" << std::endl;
}
