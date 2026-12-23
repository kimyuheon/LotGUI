#pragma once

#include "core/paint_command.h"
#include "renderer/texture.h"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace lotui {

struct VulkanEmbeddedFrame {
    VkPhysicalDevice physicalDevice{VK_NULL_HANDLE};
    VkDevice device{VK_NULL_HANDLE};
    VkQueue graphicsQueue{VK_NULL_HANDLE};
    std::uint32_t graphicsQueueFamily{0};
    VkRenderPass renderPass{VK_NULL_HANDLE};
    VkCommandBuffer commandBuffer{VK_NULL_HANDLE};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    std::uint32_t frameIndex{0};
    std::uint32_t frameCount{0};
    std::uint32_t framebufferWidth{0};
    std::uint32_t framebufferHeight{0};
    float dpiScale{1.0F};
    // True when the color attachment is an sRGB format. Glyph coverage is then
    // reshaped so text keeps its gamma-space weight (see rectangle.frag).
    bool srgbTarget{false};
    // True when the caller created the device with the dualSrcBlend feature.
    // Subpixel glyphs then cover each stripe of a pixel separately; without it
    // they are drawn with their average coverage.
    bool dualSourceBlend{false};
};

// The caller owns every Vulkan handle and the active render pass. Destroy this
// renderer before destroying the caller's device.
class VulkanEmbeddedRenderer : public TextureStore {
public:
    VulkanEmbeddedRenderer();
    ~VulkanEmbeddedRenderer();

    VulkanEmbeddedRenderer(const VulkanEmbeddedRenderer&) = delete;
    VulkanEmbeddedRenderer& operator=(const VulkanEmbeddedRenderer&) = delete;

    void draw(const VulkanEmbeddedFrame& frame,
        const std::vector<PaintCommand>& commands);
    Texture createTexture(const TextureImage& image) override;
    void updateTexture(
        const Texture& texture, const TextureUpdate& update) override;
    // Ask text engines created afterwards for subpixel (LCD) glyphs. Off by
    // default: it suits ordinary RGB-stripe displays, not rotated or scaled
    // output. Pair it with VulkanEmbeddedFrame::dualSourceBlend.
    void setSubpixelText(bool enabled) noexcept { subpixelText_ = enabled; }
    bool prefersSubpixelText() const noexcept override { return subpixelText_; }

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
    std::shared_ptr<detail::TextureReleaseState> textureReleaseState_;
    bool subpixelText_{false};
};

} // namespace lotui
