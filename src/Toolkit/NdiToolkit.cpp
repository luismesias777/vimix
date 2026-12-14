/*
 * This file is part of vimix - video live mixer
 *
 * **Copyright** (C) 2019-2026 Bruno Herbelin <bruno.herbelin@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
**/


#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <algorithm>

#include <gst/gst.h>

#include "Log.h"
#include "Toolkit/GstToolkit.h"

#include "NdiToolkit.h"

namespace {

std::mutex sources_access_;
std::vector<std::string> sources_;
std::atomic<bool> discovery_started_(false);

// refresh period of the list of NDI sources visible in the network
const auto DISCOVERY_PERIOD = std::chrono::seconds(2);

void discovery_loop()
{
    GstDeviceMonitor *monitor = gst_device_monitor_new ();

    // only the NDI device provider gives devices with these classes and caps
    GstCaps *caps = gst_caps_new_empty_simple ("application/x-ndi");
    gst_device_monitor_add_filter (monitor, "Source/Network", caps);
    gst_caps_unref (caps);

    // the list is polled, the bus messages are not needed
    GstBus *bus = gst_device_monitor_get_bus (monitor);
    gst_bus_set_flushing (bus, TRUE);
    gst_object_unref (bus);

    if ( !gst_device_monitor_start (monitor) ) {
        Log::Info("NDI source discovery failed to start.");
        gst_object_unref (monitor);
        return;
    }

    while (true) {
        std::vector<std::string> found;

        GList *devices = gst_device_monitor_get_devices (monitor);
        for (GList *tmp = devices; tmp ; tmp = tmp->next ) {
            GstDevice *device = (GstDevice *) tmp->data;
            gchar *name = gst_device_get_display_name (device);
            if (name) {
                found.push_back( std::string(name) );
                g_free (name);
            }
            gst_object_unref (device);
        }
        g_list_free (devices);

        std::sort(found.begin(), found.end());
        found.erase( std::unique(found.begin(), found.end()), found.end());

        {
            std::lock_guard<std::mutex> lock(sources_access_);
            sources_.swap(found);
        }

        std::this_thread::sleep_for(DISCOVERY_PERIOD);
    }
}

} // namespace

bool NdiToolkit::receive_available()
{
    static bool _available = GstToolkit::has_feature("ndisrc") &&
                             GstToolkit::has_feature("ndisrcdemux");
    return _available;
}

bool NdiToolkit::send_available()
{
    static bool _available = GstToolkit::has_feature("ndisink");
    return _available;
}

void NdiToolkit::start_discovery()
{
    if ( !receive_available() )
        return;

    bool expected = false;
    if ( discovery_started_.compare_exchange_strong(expected, true) )
        std::thread(discovery_loop).detach();
}

std::vector<std::string> NdiToolkit::sources()
{
    std::lock_guard<std::mutex> lock(sources_access_);
    return sources_;
}

std::string NdiToolkit::sanitize_name(const std::string &ndi_name)
{
    std::string name;
    for (char c : ndi_name) {
        // quotes and backslashes would end the quoted property in the pipeline
        if (c == '"' || c == '\\' || c == '\n' || c == '\r')
            continue;
        name += c;
    }
    return name;
}

std::string NdiToolkit::receive_pipeline(const std::string &ndi_name)
{
    // ndisrcdemux gives raw video with the standard NDI runtime (NDI and NDI|HX
    // sources are decoded by the runtime); decodebin also handles the compressed
    // formats (SpeedHQ, H264, H265) given with the NDI Advanced SDK.
    // The audio pad of the demuxer is not linked (ignored).
    // The size of the source is fixed (landscape 1920x1080, see NdiSource), but
    // NDI senders change the size of frames while running (NDI|HX Camera starts
    // at a lower resolution, phones rotate): videoscale fits any size in the
    // source, keeping the aspect ratio with black borders (portrait is centered);
    // square pixels are required, otherwise videoscale stretches the image
    // by changing the pixel aspect ratio (ignored by vimix) instead of borders.
    return std::string("ndisrc ndi-name=\"") + sanitize_name(ndi_name) +
           "\" ! ndisrcdemux name=ndidemux ndidemux.video ! queue max-size-time=200000000 leaky=downstream"
           " ! decodebin ! videoconvert ! videoscale add-borders=true"
           " ! capsfilter caps=\"video/x-raw, pixel-aspect-ratio=1/1\"";
}
