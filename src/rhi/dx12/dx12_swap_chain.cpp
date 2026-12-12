#include "dx12_swap_chain.hpp"
#include "dx12_factory.hpp"
#include "dx12_buffers.hpp"

RHI_SWAP_CHAIN* dx12_swap_chain_create(const RHI_SWAP_CHAIN_DESC* const desc) {

	ASSERT_PTR(desc);
	ASSERT_PTR(desc->device);
	ASSERT_PTR(desc->command_queue);
	ASSERT_PTR(desc->window);
	ASSERT_PTR(desc->window->handle);
	
	DX_DEVICE* device_impl = static_cast<DX_DEVICE*>(desc->device);
	ID3D12Device* i_device = *device_impl;
	ASSERT_PTR(i_device);
	
	ID3D12CommandQueue* i_command_queue = *static_cast<DX_COMMAND_QUEUE*>(desc->command_queue);
	ASSERT_PTR(i_command_queue);

	IDXGIFactory6* i_factory = dx12_factory_get();
	ASSERT_PTR(i_factory);

	HWND hwnd = static_cast<HWND>(desc->window->handle);
	
	ASSERT_EXPR(desc->buffer_count > 0);
	ASSERT_EXPR(desc->width > 0);
	ASSERT_EXPR(desc->height > 0);

	// Extract parameters from desc with sensible defaults if fields are missing
	UINT width = static_cast<UINT>(desc->width);
	UINT height = static_cast<UINT>(desc->height);
	UINT buffer_count = static_cast<UINT>(desc->buffer_count);
	DXGI_FORMAT format = (desc->color_format != resource_format_none)
		?  dx12_resource_format_type[desc->color_format]
		: DXGI_FORMAT_R8G8B8A8_UNORM;


	bool enable_vsync = desc->enable_vsync;
	bool low_latency = desc->low_latency;
	bool allow_tearing = false;

	UINT present_interval;
	UINT present_flags;
	if (enable_vsync) {
		if (low_latency) {
			// Equivalente a MAILBOX: sin tearing (sincroniza DWM), FPS desbloqueados
			present_interval = 0;
			present_flags = 0;
		}
		else {
			// Equivalente a FIFO: V-Sync clásico bloqueado a la tasa del monitor
			present_interval = 1;
			present_flags = 0;
		}
	}
	else {
		// Modo sin V-Sync (equivalente a IMMEDIATE)
		present_interval = 0;

		if (desc->is_full_screen) {
			// En pantalla completa exclusiva, Present(0, 0) desactiva V-Sync sin usar ALLOW_TEARING
			present_flags = 0;
		}
		else {
			// En modo ventana / borderless, requiere ALLOW_TEARING para evitar el V-Sync de DWM
			BOOL tearSupported = FALSE;
			if (SUCCEEDED(i_factory->CheckFeatureSupport(
				DXGI_FEATURE_PRESENT_ALLOW_TEARING,
				&tearSupported,
				sizeof(tearSupported))) && tearSupported) {
				present_flags = DXGI_PRESENT_ALLOW_TEARING;
				allow_tearing = true;
			}
			else {
				// Fallback obligatorio en ventana: DWM impondrá V-Sync (equivale a Mailbox)
				present_flags = 0;
				enable_vsync = true;
				low_latency = true;
			}
		}
	}

	DXGI_SWAP_CHAIN_DESC1 scDesc = {};
	scDesc.Width = width;
	scDesc.Height = height;
	scDesc.Format = format;
	scDesc.Stereo = FALSE;
	scDesc.SampleDesc.Count = 1;
	scDesc.SampleDesc.Quality = 0;
	scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	scDesc.BufferCount = buffer_count;
	scDesc.Scaling = DXGI_SCALING_STRETCH;
	scDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	scDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	scDesc.Flags = allow_tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
	// TODO: should be configurable
	scDesc.Flags |= DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;

	// Create swap chain
	IDXGISwapChain1* i_swap_chain_1 = nullptr;
	ASSERT_HRESULT_SUCCESS(i_factory->CreateSwapChainForHwnd(
		i_command_queue,
		hwnd,
		&scDesc,
		nullptr, // fullscreen desc
		nullptr, // restrict to output
		&i_swap_chain_1
	));
	ASSERT_PTR(i_swap_chain_1);

	bool is_full_screen = desc->is_full_screen;
	if (is_full_screen == true) {
		i_swap_chain_1->SetFullscreenState(TRUE, nullptr);
	}
	// Query for IDXGISwapChain3
	IDXGISwapChain3* i_swap_chain_3 = nullptr;
	ASSERT_HRESULT_SUCCESS(i_swap_chain_1->QueryInterface(IID_PPV_ARGS(&i_swap_chain_3)));
	i_swap_chain_1->Release();
	ASSERT_PTR(i_swap_chain_3);

	DX_SWAP_CHAIN* result = new DX_SWAP_CHAIN();
	ASSERT_PTR(result);
	result->set_handle(i_swap_chain_3);
	result->format = desc->color_format;
	result->buffer_width = width;
	result->buffer_height = height;
	result->buffer_mip_count = 1;
	result->vsync = enable_vsync;
	result->low_latency = low_latency;
	result->is_full_screen = is_full_screen;
	result->buffers_count = static_cast<size_t>(buffer_count);
	result->command_queue = desc->command_queue;
	result->current_image_index = 0;
	result->present_interval =	present_interval;
	result->present_flags =	present_flags;
	// TODO: should be configurable
	i_swap_chain_3->SetMaximumFrameLatency(buffer_count);
	result->frame_sync = i_swap_chain_3->GetFrameLatencyWaitableObject();
	return result;
}

RHI_VIEW* dx12_swap_chain_create_view(const RHI_DEVICE* const device, const RHI_SWAP_CHAIN* const swap_chain, 
	const RHI_MEMORY_DESCRIPTOR_TABLE_SLOT* memory_descriptor, resource_format format,
	const size_t buffer_id) {

	const DX_DEVICE* device_impl = static_cast<const DX_DEVICE*>(device);
	ID3D12Device* i_device = *device_impl;
	ASSERT_PTR(i_device);

	ASSERT_PTR(swap_chain);
	DX_SWAP_CHAIN* swap_chain_impl = static_cast<DX_SWAP_CHAIN*>(const_cast<RHI_SWAP_CHAIN*>(swap_chain));
	IDXGISwapChain3* i_swap_chain_3 = *swap_chain_impl;
	ASSERT_PTR(i_swap_chain_3);

	DXGI_SWAP_CHAIN_DESC desc;
	i_swap_chain_3->GetDesc(&desc);

	ASSERT_EXPR(buffer_id < static_cast<UINT>(desc.BufferCount));

	ID3D12Resource* i_buffer;
	ASSERT_HRESULT_SUCCESS(i_swap_chain_3->GetBuffer(static_cast<UINT>(buffer_id), IID_PPV_ARGS(&i_buffer)));
	ASSERT_PTR(i_buffer);

	D3D12_RESOURCE_DESC texDesc = i_buffer->GetDesc();
	UINT16 mip_count = texDesc.MipLevels;
	std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT>
		layouts(mip_count);
	std::vector<UINT> num_rows(mip_count);
	std::vector<UINT64> row_sizes(mip_count);
	UINT64 totalUploadSize = 0;
	i_device->GetCopyableFootprints(
		&texDesc,
		0,
		1,
		0,
		layouts.data(),
		num_rows.data(),
		row_sizes.data(),
		&totalUploadSize);

	std::vector<RHI_TEXTURE_MIPS> mips(mip_count);
	for (UINT j = 0; j < mip_count; j++) {
		RHI_TEXTURE_MIPS& tm = mips.at(j);
		D3D12_PLACED_SUBRESOURCE_FOOTPRINT& fp = layouts.at(j);
		tm.offset = static_cast<size_t>(fp.Offset);
		tm.num_rows = static_cast<size_t>(num_rows[j]);
		tm.pitch = static_cast<size_t>(fp.Footprint.RowPitch);
		tm.width = static_cast<size_t>(fp.Footprint.Width);
		tm.height = static_cast<size_t>(fp.Footprint.Height);
		tm.depth = static_cast<size_t>(fp.Footprint.Depth);
		tm.format = dx12_helpers_resource_format_from_dxgi_format(fp.Footprint.Format);
	}

	DX_TEXTURE_2D* texture = new DX_TEXTURE_2D();
	ASSERT_PTR(texture);
	texture->set_handle(i_buffer);
	texture->hw_format = format;
	texture->width = desc.BufferDesc.Width;
	texture->height = desc.BufferDesc.Height;
	texture->hw_length = static_cast<size_t>(totalUploadSize);
	texture->mip_maps = std::move(mips);

	RHI_VIEW_DESC view_desc;
	view_desc.type = shader_view_type_render_target;
	view_desc.device = const_cast<RHI_DEVICE*>(device);
	view_desc.format = format;
	view_desc.memory_descriptor = memory_descriptor;
	view_desc.buffer = texture;
	RHI_VIEW* view = dx12_buffers_create_view(&view_desc);
	view->buffer = make_releseable_observer_ptr<RHI_BUFFER>(texture);
	return view;
}

void dx12_swap_chain_present(const RHI_SWAP_CHAIN* const swap_chain) {

	ASSERT_PTR(swap_chain);
	DX_SWAP_CHAIN* swap_chain_impl = static_cast<DX_SWAP_CHAIN*>(const_cast<RHI_SWAP_CHAIN*>(swap_chain));
	ASSERT_PTR(swap_chain_impl);
	IDXGISwapChain3* i_swap_chain = *swap_chain_impl;
	i_swap_chain->Present(swap_chain_impl->present_interval, swap_chain_impl->present_flags);
	swap_chain_impl->frames_count++;
}

uint32_t dx12_swap_chain_get_current_buffer_id(const RHI_SWAP_CHAIN* const swap_chain) {

	ASSERT_PTR(swap_chain);
	DX_SWAP_CHAIN* swap_chain_impl = static_cast<DX_SWAP_CHAIN*>(const_cast<RHI_SWAP_CHAIN*>(swap_chain));
	ASSERT_PTR(swap_chain_impl);
	IDXGISwapChain3* i_swap_chain = *swap_chain_impl;
	ASSERT_PTR(i_swap_chain);

	if (swap_chain_impl->frame_sync != INVALID_HANDLE_VALUE) {
		WaitForSingleObject(swap_chain_impl->frame_sync, INFINITE);
	}
	return static_cast<uint32_t>(i_swap_chain->GetCurrentBackBufferIndex());
}

