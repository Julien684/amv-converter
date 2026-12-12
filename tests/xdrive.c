// xdrive.c — injection X11 minimale (libXtst sans en-tetes) pour tester une
// application Qt sous Xvfb : clics, touches, fermeture WM.
//
//   gcc -o xdrive xdrive.c -lX11 /lib/x86_64-linux-gnu/libXtst.so.6
//   DISPLAY=:99 ./xdrive click 63 590       # clic gauche a (x, y)
//   DISPLAY=:99 ./xdrive key Escape
//   DISPLAY=:99 ./xdrive find "AMV Converter"   # id de la fenetre
//   DISPLAY=:99 ./xdrive senddelete <id>        # = bouton de fermeture du WM
//   DISPLAY=:99 ./xdrive list
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern int XTestFakeMotionEvent(Display *d, int screen, int x, int y, unsigned long delay);
extern int XTestFakeButtonEvent(Display *d, unsigned int button, Bool is_press, unsigned long delay);
extern int XTestFakeKeyEvent(Display *d, unsigned int keycode, Bool is_press, unsigned long delay);

static Window find_named(Display *d, Window w, const char *needle) {
    char *name = NULL;
    if (XFetchName(d, w, &name) && name) {
        if (strstr(name, needle)) { XFree(name); return w; }
        XFree(name);
    }
    Window root, parent, *kids = NULL; unsigned int n = 0;
    if (XQueryTree(d, w, &root, &parent, &kids, &n)) {
        for (unsigned int i = 0; i < n; i++) {
            Window r = find_named(d, kids[i], needle);
            if (r) { XFree(kids); return r; }
        }
        if (kids) XFree(kids);
    }
    return 0;
}

int main(int argc, char **argv) {
    Display *d = XOpenDisplay(NULL);
    if (!d) { fprintf(stderr, "no display\n"); return 1; }
    if (argc >= 4 && !strcmp(argv[1], "click")) {
        XTestFakeMotionEvent(d, -1, atoi(argv[2]), atoi(argv[3]), 0); XFlush(d); usleep(80000);
        XTestFakeButtonEvent(d, 1, True, 0); XFlush(d); usleep(60000);
        XTestFakeButtonEvent(d, 1, False, 0); XFlush(d);
    } else if (argc >= 3 && !strcmp(argv[1], "key")) {
        KeyCode kc = XKeysymToKeycode(d, XStringToKeysym(argv[2]));
        XTestFakeKeyEvent(d, kc, True, 0); XFlush(d); usleep(60000);
        XTestFakeKeyEvent(d, kc, False, 0); XFlush(d);
    } else if (argc >= 3 && !strcmp(argv[1], "find")) {
        printf("%lu\n", (unsigned long)find_named(d, DefaultRootWindow(d), argv[2]));
    } else if (argc >= 3 && !strcmp(argv[1], "senddelete")) {
        XEvent ev; memset(&ev, 0, sizeof ev);
        ev.xclient.type = ClientMessage;
        ev.xclient.window = (Window)strtoul(argv[2], NULL, 10);
        ev.xclient.message_type = XInternAtom(d, "WM_PROTOCOLS", False);
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = (long)XInternAtom(d, "WM_DELETE_WINDOW", False);
        ev.xclient.data.l[1] = CurrentTime;
        XSendEvent(d, ev.xclient.window, False, NoEventMask, &ev);
        XFlush(d);
    } else if (argc >= 2 && !strcmp(argv[1], "list")) {
        Window root, parent, *kids = NULL; unsigned int n = 0;
        XQueryTree(d, DefaultRootWindow(d), &root, &parent, &kids, &n);
        for (unsigned int i = 0; i < n; i++) {
            char *name = NULL;
            XFetchName(d, kids[i], &name);
            printf("%lu %s\n", (unsigned long)kids[i], name ? name : "(sans nom)");
            if (name) XFree(name);
        }
        if (kids) XFree(kids);
    } else {
        fprintf(stderr, "usage: click X Y | key NAME | find NAME | senddelete ID | list\n");
        return 2;
    }
    XSync(d, False);
    XCloseDisplay(d);
    return 0;
}
