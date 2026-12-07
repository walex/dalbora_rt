#ifndef __rhi_swap_chain_hpp__
#define __rhi_swap_chain_hpp__

#include "rhi_impl.hpp"
#include "rhi_texture_view.hpp"

class RhiMemoryDescriptors;
class RhiWindow;
class RhiDevice;
class RhiCommandQueue;
class RhiCommandBuffer;
class RhiTexture;
class RhiSwapChain 
	: public ICreateRhiObject<const RhiWindow&, const RhiDevice&, 
				const RhiCommandQueue&, const size_t, 
				resource_format, const bool, 
				const bool, const bool>
	, public RhiImpl<RHI_SWAP_CHAIN>{

public:
	RhiSwapChain(RHI_SWAP_CHAIN* hanlde = nullptr);
	RhiSwapChain(RhiSwapChain&&) noexcept = default;
	RhiSwapChain& operator=(RhiSwapChain&&) noexcept = default;
	RhiSwapChain(const RhiSwapChain&) = delete;
	RhiSwapChain& operator=(const RhiSwapChain&) = delete;
	virtual ~RhiSwapChain() = default;
	void create(const RhiWindow& window, const RhiDevice& device, 
		const RhiCommandQueue& command_queue, const size_t buffers_count,
		resource_format format,	const bool enable_vertical_sync, 
		const bool full_screen, const bool low_latency) override;
	void create_views(const RhiDevice& device, RhiMemoryDescriptors& memory_descriptor);
	void destroy_views();	
	RhiTextureView get_next_render_target_view();
	resource_format get_format();
	size_t get_width() const;
	size_t get_height() const;
	void blit(RhiCommandBuffer& command_buffer, RhiTexture& image);
	void present();
private:
	std::vector<RhiTextureView> m_views;
};

#endif // __rhi_swap_chain_hpp__