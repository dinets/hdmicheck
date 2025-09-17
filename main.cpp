#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>
#include <iostream>
#include <cstdlib>
#include <string>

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

    int xextOpcode = 0, xextEventBase = 0, xextErrorBase = 0;
    if (!XQueryExtension(dpy, "RANDR", &xextOpcode, &xextEventBase, &xextErrorBase)) {
        std::cout << "RANDR extension not available" << std::endl;
        XCloseDisplay(dpy);
        return 0;
    }
    int rrEventBase = 0, rrErrorBase = 0;
    if (!XRRQueryExtension(dpy, &rrEventBase, &rrErrorBase)) {
        std::cout << "XRandR extension not available" << std::endl;
        XCloseDisplay(dpy);
        return 0;
    }
    std::cout << "RANDR extension available (event base: " << rrEventBase << ", error base: " << rrErrorBase << ")" << std::endl;

    XRRSelectInput(dpy, root,
                   RRScreenChangeNotifyMask |
                   RRCrtcChangeNotifyMask |
                   RROutputChangeNotifyMask |
                   RROutputPropertyNotifyMask);

    std::cout << "\nMonitoring for hotplug events... (Ctrl+C to exit)" << std::endl;
    while (true) {
        XEvent ev;
        XNextEvent(dpy, &ev);
        if (ev.type == rrEventBase + RRScreenChangeNotify) {
            std::cout << "Event: RRScreenChangeNotify" << std::endl;
            continue;
        }
        if (ev.type == rrEventBase + RRNotify) {
            XRRNotifyEvent* n = reinterpret_cast<XRRNotifyEvent*>(&ev);
            if (n->subtype == RRNotify_OutputChange) {
                XRROutputChangeNotifyEvent* oc = reinterpret_cast<XRROutputChangeNotifyEvent*>(&ev);
                const char* statusStr = "UNKNOWN";
                switch (oc->connection) {
                    case RR_Connected: statusStr = "CONNECTED"; break;
                    case RR_Disconnected: statusStr = "DISCONNECTED"; break;
                    case RR_UnknownConnection: statusStr = "UNKNOWN"; break;
                }
                XRRScreenResources* res = XRRGetScreenResourcesCurrent(dpy, root);
                if (!res) res = XRRGetScreenResources(dpy, root);
                std::string outputName = std::to_string(oc->output);
                if (res) {
                    XRROutputInfo* info = XRRGetOutputInfo(dpy, res, oc->output);
                    if (info) {
                        if (info->name && info->nameLen > 0) {
                            outputName.assign(info->name, info->name + info->nameLen);
                        }
                        XRRFreeOutputInfo(info);
                    }
                    XRRFreeScreenResources(res);
                }
                std::cout << "HOTPLUG: " << outputName << " " << statusStr<< std::endl;
                        //  << " (timestamp=" << oc-><< ")"
                continue;
            } else if (n->subtype == RRNotify_CrtcChange) {
                std::cout << "Event: RRCrtcChangeNotify" << std::endl;
                continue;
            } else if (n->subtype == RRNotify_OutputProperty) {
                std::cout << "Event: RROutputPropertyNotify" << std::endl;
                continue;
            }
        }
    }

    XCloseDisplay(dpy);
    return 0;
}
