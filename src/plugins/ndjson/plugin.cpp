#include "plugin.h"
#include "core/frame_decoder.h"
using namespace akrion;
namespace {
class Decoder final : public sdk::Decoder {
    core::NdjsonFrameDecoder decoder;
    sdk::DecodeResult convert(const core::DecodeBatch &batch) {
        sdk::DecodeResult out;
        for (auto &f : batch.frames)
            out.frames.append(core::toJson(f));
        for (auto &e : batch.errors)
            out.events.append({{"type", "parse_error"},
                               {"code", e.code},
                               {"message", e.message},
                               {"line", qint64(e.lineNumber)},
                               {"byte_offset", qint64(e.byteOffset)}});
        return out;
    }

  public:
    sdk::DecodeResult feed(const QByteArray &b, quint64 t) override {
        return convert(decoder.feed(b, t));
    }
    sdk::DecodeResult finish(quint64 t) override { return convert(decoder.finish(t)); }
};
} // namespace
bool NdjsonPlugin::start(sdk::Host &host, QString *) {
    return host.addDecoder("akrion.ndjson", [] { return std::make_unique<Decoder>(); });
}
