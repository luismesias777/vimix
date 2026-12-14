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


#include <sstream>

#include <gst/gst.h>
#include <gst/app/gstappsrc.h>

#include "Log.h"
#include "Toolkit/GstToolkit.h"
#include "Toolkit/NdiToolkit.h"

#include "NdiBroadcast.h"

bool NdiBroadcast::available()
{
    return NdiToolkit::send_available();
}

NdiBroadcast::NdiBroadcast(const std::string &ndi_name): FrameGrabber()
{
    ndi_name_ = NdiToolkit::sanitize_name(ndi_name);
    if (ndi_name_.empty())
        ndi_name_ = NDI_DEFAULT_NAME;
    frame_duration_ = gst_util_uint64_scale_int (1, GST_SECOND, NDI_FPS);  // fixed 30 FPS
}

std::string NdiBroadcast::init(GstCaps *read_caps, GstCaps *write_caps)
{
    if (!NdiBroadcast::available())
        return std::string("NDI Output : Not available (missing GStreamer NDI plugin)");

    // ignore
    if (read_caps == nullptr || write_caps == nullptr)
        return std::string("NDI Output : Invalid caps");

    // specify streaming framerate in the read caps
    read_caps_ = gst_caps_copy( read_caps );
    GValue v = G_VALUE_INIT;
    g_value_init (&v, GST_TYPE_FRACTION);
    gst_value_set_fraction (&v, NDI_FPS, 1);  // fixed 30 FPS
    gst_caps_set_value(read_caps_, "framerate", &v);
    g_value_unset (&v);

    // write caps: size and framerate of the output, in UYVY,
    // the native pixel format of NDI (half the bandwidth of RGBA)
    write_caps_ = gst_caps_copy( write_caps );
    gst_caps_set_simple (write_caps_, "format", G_TYPE_STRING, "UYVY", NULL);

    // create a gstreamer pipeline
    std::string description = "appsrc name=src ! queue ! videoconvert ! videoscale ! "
                              "capsfilter name=capf ! ndisink name=sink";

    // parse pipeline descriptor
    GError *error = NULL;
    pipeline_ = gst_parse_launch (description.c_str(), &error);
    if (error != NULL) {
        std::string msg = std::string("NDI Output : Could not construct pipeline ") + description + "\n" + std::string(error->message);
        g_clear_error (&error);
        return msg;
    }

    // setup capsfilter for conversion and scaling to write_caps
    GstElement *capsfilter = gst_bin_get_by_name (GST_BIN (pipeline_), "capf");
    if (capsfilter) {
        g_object_set (G_OBJECT (capsfilter), "caps", write_caps_, NULL);
        gst_object_unref (capsfilter);
    }

    // setup NDI sink: name of the NDI source seen in the network
    GstElement *sink = gst_bin_get_by_name (GST_BIN (pipeline_), "sink");
    if (sink) {
        g_object_set (G_OBJECT (sink), "ndi-name", ndi_name_.c_str(), NULL);
        gst_object_unref (sink);
    }

    // setup custom app source
    src_ = GST_APP_SRC( gst_bin_get_by_name (GST_BIN (pipeline_), "src") );
    if (src_) {

        g_object_set (G_OBJECT (src_),
                      "is-live", TRUE,
                      "format", GST_FORMAT_TIME,
                      NULL);

        // configure stream
        gst_app_src_set_stream_type( src_, GST_APP_STREAM_TYPE_STREAM);
        gst_app_src_set_latency( src_, -1, 0);

        // Set buffer size
        gst_app_src_set_max_bytes( src_, buffering_size_ );

        // instruct src to use the read caps
        gst_app_src_set_caps (src_, read_caps_);

        // setup callbacks
        GstAppSrcCallbacks callbacks;
        callbacks.need_data = FrameGrabber::callback_need_data;
        callbacks.enough_data = FrameGrabber::callback_enough_data;
        callbacks.seek_data = NULL; // stream type is not seekable
        gst_app_src_set_callbacks (src_, &callbacks, this, NULL);
    }
    else {
        return std::string("NDI Output : Failed to configure frame grabber.");
    }

    // all good
    initialized_ = true;

    return std::string("NDI Output started as '") + ndi_name_ + "'";
}

void NdiBroadcast::terminate()
{
    // send EOS
    gst_app_src_end_of_stream (src_);

    Log::Notify("NDI Output terminated after %s s.",
                GstToolkit::time_to_string(duration_).c_str());
}

void NdiBroadcast::stop ()
{
    // stop sending
    FrameGrabber::stop ();

    // force finished
    endofstream_ = true;
    active_ = false;
}

std::string NdiBroadcast::info(bool extended) const
{
    std::ostringstream ret;

    if (extended) {
        ret << ndi_name_;
    }
    else {
        if (!initialized_)
            ret << "NDI starting..";
        else if (active_)
            ret << "NDI Output '" << ndi_name_ << "'";
        else
            ret << "NDI terminated";
    }

    return ret.str();
}
