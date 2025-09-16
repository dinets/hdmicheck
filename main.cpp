#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>
#include <iostream>
#include <cstdlib>

int main(int argc, char** argv)
{
    const char* displayName = std::getenv("DISPLAY");
    if (!displayName || displayName[0] == '\0') {
        std::cerr << "DISPLAY is not set. Set DISPLAY or run under X." << std::endl;
        return 1;
    }

    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        std::cerr << "Failed to open X display '" << displayName << "'." << std::endl;
        return 2;
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    char* vendor = ServerVendor(dpy);

    std::cout << "Connected to X server: " << displayName << std::endl;
    std::cout << "Screen: " << screen << ", Root window: 0x" << std::hex << root << std::dec << std::endl;
    if (vendor) {
        std::cout << "Vendor: " << vendor << std::endl;
    }

    int opcode = 0, evBase = 0, errBase = 0;
    if (!XQueryExtension(dpy, "RANDR", &opcode, &evBase, &errBase)) {
        std::cout << "RANDR extension not available" << std::endl;
        XCloseDisplay(dpy);
        return 0;
    }

    std::cout << "RANDR extension available (event base: " << evBase << ", error base: " << errBase << ")" << std::endl;

    XRRScreenResources* screenRes = XRRGetScreenResourcesCurrent(dpy, root);
    if (!screenRes) {
        screenRes = XRRGetScreenResources(dpy, root);
    }
    if (!screenRes) {
        std::cerr << "Failed to get screen resources" << std::endl;
        XCloseDisplay(dpy);
        return 3;
    }

    std::cout << "\nVideo Output Ports (" << screenRes->noutput << "):" << std::endl;
    for (int i = 0; i < screenRes->noutput; ++i) {
        RROutput output = screenRes->outputs[i];
        XRROutputInfo* outInfo = XRRGetOutputInfo(dpy, screenRes, output);
        if (!outInfo) {
            std::cout << "  output #" << i << ": <unknown> (failed to query)" << std::endl;
            continue;
        }

        const char* name = outInfo->name ? outInfo->name : "<noname>";
        const char* connectionStr = "UNKNOWN";
        switch (outInfo->connection) {
            case RR_Connected: connectionStr = "connected"; break;
            case RR_Disconnected: connectionStr = "disconnected"; break;
            case RR_UnknownConnection: connectionStr = "unknown"; break;
        }

        std::cout << "  " << name << " (" << connectionStr << ")";

        if (outInfo->crtc != 0) {
            XRRCrtcInfo* crtcInfo = XRRGetCrtcInfo(dpy, screenRes, outInfo->crtc);
            if (crtcInfo) {
                std::cout << ", mode " << crtcInfo->mode
                          << ", geometry " << crtcInfo->x << "x" << crtcInfo->y
                          << "+" << crtcInfo->width << "x" << crtcInfo->height;
                XRRFreeCrtcInfo(crtcInfo);
            }
        }
        std::cout << std::endl;

        XRRFreeOutputInfo(outInfo);
    }

    XRRFreeScreenResources(screenRes);
    XCloseDisplay(dpy);
    return 0;
}
