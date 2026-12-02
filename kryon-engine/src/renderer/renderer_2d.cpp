#include <kryon/renderer/renderer.hpp>

namespace kryon {

bool Renderer2D::SubmitSprite(const SpriteCommand& command) {
    if (command.size.x <= 0.0F || command.size.y <= 0.0F) {
        return false;
    }

    commands_.push_back(command);
    return true;
}

void Renderer2D::Clear() noexcept {
    commands_.clear();
}

const std::vector<SpriteCommand>& Renderer2D::GetCommands() const noexcept {
    return commands_;
}

std::size_t Renderer2D::GetCommandCount() const noexcept {
    return commands_.size();
}

} // namespace kryon
