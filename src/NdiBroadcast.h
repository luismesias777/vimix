#ifndef NDIBROADCAST_H
#define NDIBROADCAST_H

#include "FrameGrabber.h"

#define NDI_DEFAULT_NAME "vimix"
#define NDI_FPS 30

/**
 * @brief The NdiBroadcast class sends the output of vimix as an NDI® source
 * in the local network, with the 'ndisink' element of GStreamer.
 * Other programs (OBS, vMix, NDI Studio Monitor...) see it as
 * "COMPUTER-NAME (vimix)".
 */
class NdiBroadcast : public FrameGrabber
{
public:

    NdiBroadcast(const std::string &ndi_name = NDI_DEFAULT_NAME);
    virtual ~NdiBroadcast() {}

    FrameGrabber::Type type () const override { return FrameGrabber::GRABBER_NDI; }

    static bool available();
    inline std::string ndiName() const { return ndi_name_; }

    void stop() override;
    std::string info(bool extended = false) const override;

private:
    std::string init(GstCaps *read_caps, GstCaps *write_caps) override;
    void terminate() override;

    std::string ndi_name_;
};

#endif // NDIBROADCAST_H
