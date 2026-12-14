#ifndef NDITOOLKIT_H
#define NDITOOLKIT_H

#include <string>
#include <vector>

/**
 * NDI® support, through the 'ndi' plugin of GStreamer (gst-plugins-rs):
 *   ndisrc / ndisrcdemux to receive, ndisink to send, ndideviceprovider to discover.
 *
 * The plugin loads the NDI runtime library at run time
 * (Processing.NDI.Lib.x64.dll on Windows, libndi.so on Linux, libndi.dylib on macOS),
 * which must be installed separately (NDI Tools or NDI Runtime, from ndi.video).
 */
namespace NdiToolkit
{

// true if the GStreamer NDI plugin is installed (ndisrc and ndisrcdemux)
bool receive_available();

// true if the GStreamer NDI plugin can send (ndisink)
bool send_available();

// starts the discovery of NDI sources in the local network (in background, once)
void start_discovery();

// names of the NDI sources currently visible in the local network
// (e.g. "MY-PHONE (NDI HX Camera)"), empty if discovery is not started
std::vector<std::string> sources();

// GStreamer pipeline description to receive the video of an NDI source by name
std::string receive_pipeline(const std::string &ndi_name);

// remove characters that would break a gstreamer pipeline description
std::string sanitize_name(const std::string &ndi_name);

}

#endif // NDITOOLKIT_H
