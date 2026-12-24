#ifndef __dx12_rhi_hpp__
#define __dx12_rhi_hpp__

#include "rhi.hpp"
#include "dx12_helpers.hpp"
#include "dx12_buffers.hpp"

namespace D3D12MA {
	class Allocator;
	class Allocation;

}

void dx12_rhi_init();
void dx12_rhi_end();
RHI_APP_INSTANCE dx12_rhi_get_app_instance();

template <typename T>
struct DX_HANDLE 
	: public RHI_HANDLE {
	virtual ~DX_HANDLE() {
#if DEBUG
		//printf("Releasing handle of type %s\n", typeid(T).name());
#endif
	};
	void set_handle(RHI_VOID_PTR handle) override {

		com_ptr.Attach(static_cast<T*>(handle));
	}

	RHI_VOID_PTR get_handle() const override {
		return static_cast<RHI_VOID_PTR>(com_ptr.Get());
	}
	Microsoft::WRL::ComPtr<T> com_ptr;
};

struct DX_RESOURCE
	: public DX_HANDLE<ID3D12Resource> {

	virtual ~DX_RESOURCE() = default;
};

struct DX_DEVICE 
	: public RHI_DEVICE
	, public DX_HANDLE<ID3D12Device> {

	~DX_DEVICE() {
		rhi_device_destroy(this);
	}
};

struct DX_MEMORY_DESCRIPTOR 
	: public RHI_MEMORY_DESCRIPTOR_TABLE
	, public DX_HANDLE<ID3D12DescriptorHeap> {
	
};

struct DX_MEMORY_DESCRIPTOR_SLOT 
	: public RHI_MEMORY_DESCRIPTOR_SLOT {
};

struct DX_MEMORY_POOL 
	: public RHI_MEMORY_POOL
	, public DX_HANDLE<ID3D12Heap> {
};

struct DX_EVENT {

	DX_EVENT() : handle(
		CreateEvent(nullptr, FALSE, FALSE, nullptr)) {
		ASSERT_PTR(handle);
	}

	virtual ~DX_EVENT() {
		if (handle)
			CloseHandle(handle);
	}
	operator HANDLE() const { return handle; }
private:
	HANDLE handle;
};

struct DX_COMMAND_QUEUE
	: public RHI_COMMAND_QUEUE
	, public DX_HANDLE<ID3D12CommandQueue> {
	DX_EVENT event_handle;
};

struct DX_COMMAND_BUFFER
	: public RHI_COMMAND_BUFFER
	, public DX_HANDLE<ID3D12CommandList> {

	ID3D12DescriptorHeap* heaps[2];
};

struct DX_SWAP_CHAIN
	: public RHI_SWAP_CHAIN
	, public DX_HANDLE<IDXGISwapChain3> {
	
	~DX_SWAP_CHAIN() {
		if (frame_sync != INVALID_HANDLE_VALUE) {
			CloseHandle(frame_sync);
		}
	}
	HANDLE frame_sync = INVALID_HANDLE_VALUE;
	UINT present_interval = 0;
	UINT present_flags = 0;
};

struct DX_FENCE
	: public RHI_FENCE
	, public DX_HANDLE<ID3D12Fence> {
};

struct DX_VIEW
	: public RHI_VIEW {

};

struct DX_BUFFER_VIEW
	: public DX_VIEW {
};

struct DX_TEXTURE_VIEW
	: public DX_VIEW {
};

struct DX_BUFFER
	: public RHI_BUFFER
	, public DX_RESOURCE {
	virtual ~DX_BUFFER();
	void take_resource(DX_BUFFER& source);
	D3D12MA::Allocation* allocation = nullptr;
};

struct DX_TEXTURE_2D
	: public RHI_TEXTURE
	, public DX_BUFFER {
};

struct DX_SAMPLER
	: public RHI_SAMPLER {
};

struct DX_RENDER_PASS
	: public RHI_RENDER_PASS {
};

struct DX_COMMAND_ALLOCATOR
	: public RHI_COMMAND_ALLOCATOR
	, public DX_HANDLE<ID3D12CommandAllocator> {
};

struct DX_BVH_BUFFER
	: public DX_BUFFER {
	std::unique_ptr<RHI_BUFFER> scratch_buffer;
	std::unique_ptr<RHI_BUFFER> inputs_buffer;
};


struct DX_PIPELINE_LAYOUT
	: public RHI_PIPELINE_LAYOUT
	, public DX_HANDLE<ID3D12RootSignature> {
};

struct DX_RASTER_PIPELINE
	: public RHI_RASTER_PIPELINE
	, public DX_HANDLE<ID3D12PipelineState> {
};

struct DX_RT_PIPELINE
	: public RHI_RT_PIPELINE
	, public DX_HANDLE<ID3D12StateObject> {
};

struct DX_RT_BVH
	: public RHI_RT_BVH
	, public DX_RESOURCE {
	~DX_RT_BVH() { com_ptr.Reset(); }
	std::unique_ptr<RHI_BUFFER> buffer;
	std::unique_ptr<RHI_BUFFER> scratch_buffer;
};

struct DX_SBT_TABLE
	: public RHI_SBT_TABLE
	, public DX_BUFFER
{
	virtual ~DX_SBT_TABLE() = default;
};

struct DX_BARRIER_GROUP :
	public RHI_BARRIER_GROUP,
	public D3D12_BARRIER_GROUP {

	~DX_BARRIER_GROUP() {
		if (this->pGlobalBarriers) {
			delete[] this->pGlobalBarriers;
		}
		else if (this->pBufferBarriers) {
			delete[] this->pGlobalBarriers;
		}
		else if (this->pTextureBarriers) {
			delete[] this->pGlobalBarriers;
		}
	}
};

typedef DX_HANDLE<IDXGIFactory5> DX_FACTORY;

constexpr DXGI_FORMAT dx12_resource_format_type[resource_format_count] = {
	DXGI_FORMAT_UNKNOWN,			  // resource_format_none
	DXGI_FORMAT_R8_UINT,			  // resource_format_uint18
	DXGI_FORMAT_R16_UINT,			  // resource_format_uint16
	DXGI_FORMAT_R32_UINT,			  // resource_format_uint32
	DXGI_FORMAT_R8G8B8A8_UNORM,		  // resource_format_R8G8B8A8
	DXGI_FORMAT_R32_FLOAT,			  // resource_format_float
	DXGI_FORMAT_R32G32_FLOAT,		  // resource_format_float2
	DXGI_FORMAT_R32G32B32_FLOAT,	  // resource_format_float3
	DXGI_FORMAT_R32G32B32A32_FLOAT,	  // resource_format_float4
	DXGI_FORMAT_D32_FLOAT_S8X24_UINT, // resource_format_d32_float_s8_uint
	DXGI_FORMAT_D24_UNORM_S8_UINT,	  // resource_format_d24_norm_s8_uint
	DXGI_FORMAT_D32_FLOAT,			  // resource_format_32_float
	DXGI_FORMAT_D16_UNORM,			  // resource_format_d16_norm,
	DXGI_FORMAT_BC1_UNORM			  // resource_format_bc1_norm
};

constexpr D3D12_HEAP_TYPE dx12_heap_type[buffer_memory_type_count] = {
	D3D12_HEAP_TYPE_DEFAULT, // buffer_memory_type_default / buffer_memory_type_gpu_only
	D3D12_HEAP_TYPE_UPLOAD,	 // buffer_memory_type_shared_rw
	D3D12_HEAP_TYPE_READBACK, // buffer_memory_type_shared_read_only
	D3D12_HEAP_TYPE_GPU_UPLOAD // buffer_memory_type_gpu_upload
};

constexpr D3D12_BARRIER_SYNC dx12_pipeline_stage[pipeline_stage_count] = {
		D3D12_BARRIER_SYNC_NONE,
		D3D12_BARRIER_SYNC_ALL,
		D3D12_BARRIER_SYNC_DRAW,
		D3D12_BARRIER_SYNC_INDEX_INPUT,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_VERTEX_SHADING,
		D3D12_BARRIER_SYNC_DEPTH_STENCIL,
		D3D12_BARRIER_SYNC_PIXEL_SHADING,
		D3D12_BARRIER_SYNC_DEPTH_STENCIL,
		D3D12_BARRIER_SYNC_RENDER_TARGET,
		D3D12_BARRIER_SYNC_COMPUTE_SHADING,
		D3D12_BARRIER_SYNC_COPY,
		D3D12_BARRIER_SYNC_CLEAR_UNORDERED_ACCESS_VIEW,
		D3D12_BARRIER_SYNC_RAYTRACING,
		D3D12_BARRIER_SYNC_NON_PIXEL_SHADING
};

constexpr D3D12_PRIMITIVE_TOPOLOGY_TYPE dx12_primitive_topology_type[primitive_topology_count] = {
	D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED, // primitive_topology_none
	D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT,	 // primitive_topology_point
	D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE,		 // primitive_topology_line
	D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE,	 // primitive_topology_triangle
	D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH		 // primitive_topology_patch
};

constexpr D3D12_COMMAND_LIST_TYPE dx12_queue_type[queue_type_count] = {
	D3D12_COMMAND_LIST_TYPE_DIRECT,	 // queue_type_graphics
	D3D12_COMMAND_LIST_TYPE_COMPUTE, // queue_type_compute
	D3D12_COMMAND_LIST_TYPE_COPY	 // queue_type_copy
};

constexpr D3D12_RESOURCE_DIMENSION dx12_buffer_type[buffer_type_count] = {

	D3D12_RESOURCE_DIMENSION_BUFFER,	// buffer_type_raw
	D3D12_RESOURCE_DIMENSION_BUFFER,	// buffer_type_bvh
	D3D12_RESOURCE_DIMENSION_BUFFER,	// buffer_type_sbt
	// image buffers
	D3D12_RESOURCE_DIMENSION_TEXTURE1D, // buffer_type_image_1d
	D3D12_RESOURCE_DIMENSION_TEXTURE2D, // buffer_type_image_2d
	D3D12_RESOURCE_DIMENSION_TEXTURE3D, // buffer_type_image_3d
	D3D12_RESOURCE_DIMENSION_TEXTURE2D,	// buffer_type_depth_stencil
};

constexpr D3D12_BARRIER_TYPE dx12_barrier_type[barrier_type_count] = {
	D3D12_BARRIER_TYPE_GLOBAL, // barrier_type_global
	D3D12_BARRIER_TYPE_BUFFER, // barrier_type_buffer
	D3D12_BARRIER_TYPE_TEXTURE // barrier_type_texture
};



#endif
