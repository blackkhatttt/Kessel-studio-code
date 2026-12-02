#include <kryon/renderer/renderer.hpp>

namespace kryon {

bool Renderer3D::SubmitMesh(const MeshCommand& command) {
    if (command.transform.scale.x <= 0.0F ||
        command.transform.scale.y <= 0.0F ||
        command.transform.scale.z <= 0.0F) {
        return false;
    }

    commands_.push_back(command);
    return true;
}

void Renderer3D::Clear() noexcept {
    commands_.clear();
}

const std::vector<MeshCommand>& Renderer3D::GetCommands() const noexcept {
    return commands_;
}

std::size_t Renderer3D::GetCommandCount() const noexcept {
    return commands_.size();
}

} // namespace kryon
