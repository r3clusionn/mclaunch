/* mclaunch-dwt off|on: the touchpad's "disable while typing" (libinput) off while a game
 * runs, and back on after. With it on, holding WASD freezes the touchpad, so the camera
 * can't turn while walking. "off" remembers which devices it changed in
 * $XDG_RUNTIME_DIR/mclaunch-dwt; "on" re-enables only those (a user who turned it off
 * keeps it off). */
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/XInput2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int get_dwt(Display *d, int dev, Atom prop)
{
	Atom type;
	int format;
	unsigned long n, after;
	unsigned char *data = NULL;
	int v = -1;
	if (XIGetProperty(d, dev, prop, 0, 1, False, XA_INTEGER, &type, &format, &n, &after, &data) == Success &&
	    type == XA_INTEGER && format == 8 && n == 1)
		v = data[0];
	XFree(data);
	return v;
}

static void set_dwt(Display *d, int dev, Atom prop, unsigned char v)
{
	XIChangeProperty(d, dev, prop, XA_INTEGER, 8, PropModeReplace, &v, 1);
}

int main(int argc, char **argv)
{
	if (argc != 2 || (strcmp(argv[1], "off") && strcmp(argv[1], "on"))) {
		fputs("usage: mclaunch-dwt off|on\n", stderr);
		return 2;
	}
	int off = !strcmp(argv[1], "off");
	const char *rt = getenv("XDG_RUNTIME_DIR");
	char state[4096];
	snprintf(state, sizeof state, "%s/mclaunch-dwt", rt ? rt : "/tmp");
	Display *d = XOpenDisplay(NULL);
	if (!d)
		return 1;
	Atom prop = XInternAtom(d, "libinput Disable While Typing Enabled", True);
	if (prop == None) {
		XCloseDisplay(d);
		return 0;
	}
	if (off) {
		FILE *f = fopen(state, "w");
		int n;
		XIDeviceInfo *info = XIQueryDevice(d, XIAllDevices, &n);
		for (int i = 0; i < n; i++)
			if (info[i].use == XISlavePointer && get_dwt(d, info[i].deviceid, prop) == 1) {
				set_dwt(d, info[i].deviceid, prop, 0);
				if (f)
					fprintf(f, "%d\n", info[i].deviceid);
			}
		XIFreeDeviceInfo(info);
		if (f)
			fclose(f);
	} else {
		FILE *f = fopen(state, "r");
		if (f) {
			int id;
			while (fscanf(f, "%d", &id) == 1)
				if (get_dwt(d, id, prop) == 0)
					set_dwt(d, id, prop, 1);
			fclose(f);
			unlink(state);
		}
	}
	XSync(d, False);
	XCloseDisplay(d);
	return 0;
}
