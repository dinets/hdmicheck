#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xrandr.h>
#include <netinet/in.h>
#include <iostream>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <sstream>

class SingletonProcess
{
public:
    SingletonProcess(uint16_t port0)
        : socket_fd(-1)
        , rc(1)
        , port(port0)
    {
    }

    ~SingletonProcess()
    {
        if (socket_fd != -1)
        {
            close(socket_fd);
        }
    }

    bool operator()()
    {
        if (socket_fd == -1 || rc)
        {
            socket_fd = -1;
            rc = 1;

            if ((socket_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
            {
                throw std::runtime_error(std::string("Could not create socket: ") );
            }
            else
            {
                struct sockaddr_in name;
                name.sin_family = AF_INET;
                name.sin_port = htons (port);
                name.sin_addr.s_addr = htonl (INADDR_ANY);
                rc = bind (socket_fd, (struct sockaddr *) &name, sizeof (name));
            }
        }
        return (socket_fd != -1 && rc == 0);
    }

    std::string GetLockFileName()
    {
        return "port " + std::to_string(port);
    }

private:
    int socket_fd = -1;
    int rc;
    uint16_t port;
};

std::stringstream logStream;
bool needXsessionRestart;
//void logWrite(std::string buf)

void logWrite( std::stringstream *lstream)
{
    char buf[5000];
    sprintf(buf,"echo $(date \"+%%F %%T\") \' HdmiCheck %s\' >> /srv/store/common/launcher.log",lstream->str().c_str());
    popen(buf,"r");
    lstream->clear();
    lstream->str("");
}

int main(int argc, char** argv)

{
    needXsessionRestart = false ;
    logStream << "Started " << std::endl;
    logWrite(&logStream);


    SingletonProcess singleton(54321); // pick a port number to use that is specific to this app
    if (!singleton())
    {
         logStream << "process running already. See " << singleton.GetLockFileName() << std::endl;
          logWrite(&logStream);
        return 1;
    }

    const char* displayName = std::getenv("DISPLAY");
    if (!displayName || displayName[0] == '\0') {
        logStream << "DISPLAY is not set. Set DISPLAY or run under X." << std::endl;
        logWrite(&logStream);

        return 1;
    }

    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        logStream << "Failed to open X display '" << displayName << "'." << std::endl;
        logWrite(&logStream);
        return 2;
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);


    logStream << "Connected to X server: " << displayName << std::endl;
    logWrite(&logStream);

    //std::cout << "Screen: " << screen << ", Root window: 0x" << std::hex << root << std::dec << std::endl;


    int xextOpcode = 0, xextEventBase = 0, xextErrorBase = 0;
    if (!XQueryExtension(dpy, "RANDR", &xextOpcode, &xextEventBase, &xextErrorBase)) {
        logStream << "RANDR extension not available" << std::endl;
         logWrite(&logStream);
        XCloseDisplay(dpy);
        return 0;
    }
    int rrEventBase = 0, rrErrorBase = 0;
    if (!XRRQueryExtension(dpy, &rrEventBase, &rrErrorBase)) {
        logStream<< "XRandR extension not available" << std::endl;
         logWrite(&logStream);
        XCloseDisplay(dpy);
        return 0;
    }
   //logStream << "RANDR extension available (event base: " << rrEventBase << ", error base: " << rrErrorBase << ")" << std::endl;
   // logWrite(&logStream);
    //
    //
    //XRRSelectInput(dpy, root, RROutputChangeNotifyMask | RRCrtcChangeNotifyMask);
    //std::cout << "RANDR events enabled for hotplug detection" << std::endl;

    XRRScreenResources* screenRes = XRRGetScreenResourcesCurrent(dpy, root);
    if (!screenRes) {
        screenRes = XRRGetScreenResources(dpy, root);
    }
    if (!screenRes) {
        logStream << "Failed to get screen resources" << std::endl;
        logWrite(&logStream);
        XCloseDisplay(dpy);
        return 3;
    }

    logStream << "Video Output Ports (" << screenRes->noutput << "):" << std::endl;
    logWrite(&logStream);
    for (int i = 0; i < screenRes->noutput; ++i) {
        RROutput output = screenRes->outputs[i];
        XRROutputInfo* outInfo = XRRGetOutputInfo(dpy, screenRes, output);
        if (!outInfo) {
            logStream<< "  output #" << i << ": <unknown> (failed to query)" << std::endl;

            continue;
        }

        const char* name = outInfo->name ? outInfo->name : "<noname>";
        const char* connectionStr = "UNKNOWN";
        switch (outInfo->connection) {
        case RR_Connected: connectionStr = "CONNECTED"; break;
        case RR_Disconnected: connectionStr = "DISCONNECTED"; break;
        case RR_UnknownConnection: connectionStr = "UNKNOWN"; break;
        }

        logStream<< "  " << name << " (" << connectionStr << ")";

        if (outInfo->crtc != 0) {
            XRRCrtcInfo* crtcInfo = XRRGetCrtcInfo(dpy, screenRes, outInfo->crtc);
            if (crtcInfo) {
                logStream << ", mode " << crtcInfo->mode
                          << ", geometry " << crtcInfo->x << "x" << crtcInfo->y
                          << "+" << crtcInfo->width << "x" << crtcInfo->height;

                XRRFreeCrtcInfo(crtcInfo);
            }
        }
        logStream << std::endl;
        logWrite(&logStream);

        XRRFreeOutputInfo(outInfo);
    }

    XRRFreeScreenResources(screenRes);

    //
    //

    XRRSelectInput(dpy, root,
                   RRScreenChangeNotifyMask |
                   RRCrtcChangeNotifyMask |
                   RROutputChangeNotifyMask |
                   RROutputPropertyNotifyMask);

    logStream << "Monitoring for hotplug events..." << std::endl;
    logWrite(&logStream);
    while (true) {
        XEvent ev;
        XNextEvent(dpy, &ev);
        if (ev.type == rrEventBase + RRScreenChangeNotify) {
           logStream << "Event: RRScreenChangeNotify" << std::endl;
             logWrite(&logStream);
            continue;
        }
        if (ev.type == rrEventBase + RRNotify) {
            XRRNotifyEvent* n = reinterpret_cast<XRRNotifyEvent*>(&ev);
            if (n->subtype == RRNotify_OutputChange) {
                XRROutputChangeNotifyEvent* oc = reinterpret_cast<XRROutputChangeNotifyEvent*>(&ev);
                const char* statusStr = "UNKNOWN";
                switch (oc->connection) {
                    case RR_Connected: statusStr = "CONNECTED";
                   // popen("/srv/launcher/xsession/restart","r");
                         needXsessionRestart = true ;
                    break;
                    case RR_Disconnected: statusStr = "DISCONNECTED"; break;
                    case RR_UnknownConnection: statusStr = "UNKNOWN";
                        needXsessionRestart = true ;
                    break;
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
                logStream << "HOTPLUG: " << outputName << " " << statusStr<< std::endl;
                logWrite(&logStream);

                if (needXsessionRestart ==true){
                logStream << "Going restart X"<< std::endl;
                logWrite(&logStream);
                popen("/srv/launcher/bin/xsession/restart","r");

                needXsessionRestart = false;
                }


                        //  << " (timestamp=" << oc-><< ")"
                continue;
            } else if (n->subtype == RRNotify_CrtcChange) {
                logStream << "Event: RRCrtcChangeNotify" << std::endl;
                logWrite(&logStream);
                continue;
            } else if (n->subtype == RRNotify_OutputProperty) {
               logStream << "Event: RROutputPropertyNotify" << std::endl;
               logWrite(&logStream);
                continue;
            }
        }
    }

    XCloseDisplay(dpy);
    return 0;
}
