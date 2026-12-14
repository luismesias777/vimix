vimix for Windows (portable)
============================

Run bin\vimix.exe. Nothing needs to be installed: vimix, its libraries and
the GStreamer plugins are all in this folder, which can be moved anywhere.
Requires 64-bit Windows 10 version 1903 or later, or Windows 11.

Settings are stored in %APPDATA%\vimix.

The first start can take a while, as GStreamer builds the list of its plugins.

NDI: vimix receives NDI sources (New source > Input devices & streams > NDI,
e.g. phones with the NDI|HX Camera app, OBS, vMix) and sends its output as
an NDI source (Output window > Stream > NDI Output). This needs the free NDI
Runtime, installed with NDI Tools from https://ndi.video/tools/ . Allow vimix
in the Windows firewall (private networks) when asked.

Not available yet on Windows: pen pressure of tablets, discovery of other
vimix on the network (mDNS), Shmdata output, Frei0r plugins, and the RIFE
frame interpolation and Real-ESRGAN upscaling (NCNN / ONNX).

vimix is free software, under the GNU General Public License version 3 or
later (see COPYING.txt). https://github.com/brunoherbelin/vimix
