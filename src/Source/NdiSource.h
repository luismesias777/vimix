#ifndef NDISOURCE_H
#define NDISOURCE_H

#include "StreamSource.h"

// NDI sources are always given in landscape Full HD: any resolution or
// orientation received (e.g. a phone in portrait, 1080x1920) is scaled
// to fit in this size, centered with black borders
#define NDI_SOURCE_WIDTH 1920
#define NDI_SOURCE_HEIGHT 1080

/**
 * @brief The NdiSource class receives the video of an NDI® source
 * of the local network (e.g. NDI|HX Camera on a phone, OBS, vMix),
 * identified by its NDI name, e.g. "MY-PHONE (NDI HX Camera)".
 */
class NdiSource : public StreamSource
{
    std::string ndi_name_;

public:
    NdiSource(uint64_t id = 0);

    // Source interface
    void accept (Visitor& v) override;

    // StreamSource interface
    Failure failed() const override;
    Stream *stream() const override { return stream_; }

    // specific interface
    void setNdiName(const std::string &name);
    std::string ndiName() const { return ndi_name_; }

    glm::ivec2 icon()  const override;
    std::string_view type() const override;
    std::string info() const override;
};

#endif // NDISOURCE_H
