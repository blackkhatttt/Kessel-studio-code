#include "../../core/backend.hpp"

namespace kryongl::detail {
namespace {

class NullBackend final : public BackendContext {
public:
    [[nodiscard]] Backend GetType() const noexcept override {
        return Backend::Null;
    }
};

} // namespace

std::unique_ptr<BackendContext> CreateNullBackend() noexcept {
    try {
        return std::make_unique<NullBackend>();
    } catch (...) {
        return {};
    }
}

} // namespace kryongl::detail
