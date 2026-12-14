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


#include "defines.h"
#include "Log.h"
#include "Scene/Decorations.h"
#include "Visitor/Visitor.h"
#include "Toolkit/NdiToolkit.h"
#include "IconsVimixImage.h"

#include "NdiSource.h"

NdiSource::NdiSource(uint64_t id) : StreamSource(id)
{
    // create stream
    stream_ = new Stream;

    // set symbol
    symbol_ = new Symbol(Symbol::RECEIVE, glm::vec3(0.75f, 0.75f, 0.01f));
    symbol_->scale_.y = 1.5f;
}

Source::Failure NdiSource::failed() const
{
    // a network source can come back: retry
    return (stream_ != nullptr && stream_->failed()) ? FAIL_RETRY : FAIL_NONE;
}

void NdiSource::setNdiName(const std::string &name)
{
    ndi_name_ = NdiToolkit::sanitize_name(name);

    std::string description;
    if ( NdiToolkit::receive_available() ) {
        Log::Notify("Creating Source receiving NDI '%s'", ndi_name_.c_str());
        description = NdiToolkit::receive_pipeline(ndi_name_);
    }
    else {
        // keep the source in the session, showing black, until NDI is installed
        Log::Warning("Cannot receive NDI source '%s': the NDI plugin of GStreamer is not installed.",
                     ndi_name_.c_str());
        description = "videotestsrc pattern=black is-live=true ! videoconvert ! videoscale";
    }

    // open gstreamer, with a fixed landscape size (no discovery of the size:
    // the frames received are scaled to fit, see NdiToolkit::receive_pipeline)
    stream_->open(description, NDI_SOURCE_WIDTH, NDI_SOURCE_HEIGHT);
    stream_->play(true);

    // delete and reset render buffer to enforce re-init of StreamSource
    if (renderbuffer_)
        delete renderbuffer_;
    renderbuffer_ = nullptr;

    // will be ready after init and one frame rendered
    ready_ = false;
}

void NdiSource::accept(Visitor& v)
{
    StreamSource::accept(v);
    v.visit(*this);
}

glm::ivec2 NdiSource::icon() const
{
    return glm::ivec2(ICON_VI_SOURCE_NETWORK);
}

std::string_view NdiSource::type() const
{
    return SOURCE_TYPE_NDI;
}

std::string NdiSource::info() const
{
    return "NDI receiver";
}
