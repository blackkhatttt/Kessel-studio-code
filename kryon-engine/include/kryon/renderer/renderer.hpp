#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kryon {

struct Vec2 {
    float x{0.0F};
    float y{0.0F};
};

struct Vec3 {
    float x{0.0F};
    float y{0.0F};
    float z{0.0F};
};

struct Color {
    float r{1.0F};
    float g{1.0F};
    float b{1.0F};
    float a{1.0F};
};

struct Transform3D {
    Vec3 position{};
    Vec3 rotation{};
    Vec3 scale{1.0F, 1.0F, 1.0F};
};

struct SpriteCommand {
    std::uint64_t textureId{0};
    Vec2 position{};
    Vec2 size{1.0F, 1.0F};
    float rotationRadians{0.0F};
    Color tint{};
    std::int32_t layer{0};
};

struct MeshCommand {
    std::uint64_t meshId{0};
    std::uint64_t materialId{0};
    Transform3D transform{};
};

class Renderer2D final {
public:
    [[nodiscard]] bool SubmitSprite(const SpriteCommand& command);
    void Clear() noexcept;

    [[nodiscard]] const std::vector<SpriteCommand>& GetCommands() const noexcept;
    [[nodiscard]] std::size_t GetCommandCount() const noexcept;

private:
    std::vector<SpriteCommand> commands_;
};

class Renderer3D final {
public:
    [[nodiscard]] bool SubmitMesh(const MeshCommand& command);
    void Clear() noexcept;

    [[nodiscard]] const std::vector<MeshCommand>& GetCommands() const noexcept;
    [[nodiscard]] std::size_t GetCommandCount() const noexcept;

private:
    std::vector<MeshCommand> commands_;
};

struct RenderFrameStats {
    std::size_t spriteCommands{0};
    std::size_t meshCommands{0};
};

} // namespace kryon
