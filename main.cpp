#include <X11/Xlib.h>
#include <X11/Xutil.h>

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


    XCloseDisplay(dpy);
    return 0;
}
