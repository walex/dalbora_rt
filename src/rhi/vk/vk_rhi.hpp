#ifndef __vk_rhi_hpp__
#define __vk_rhi_hpp__

#include "rhi.hpp"

#ifdef WINDOWS_PLATFORM
	//#define VOLK_IMPLEMENTATION
	#define VK_USE_PLATFORM_WIN32_KHR
	//#define VK_KHR_win32_surface
	#include "volk.h"
	#define VK_PLATFORM_KHR_SURFACE_EXTENSION_NAME VK_KHR_WIN32_SURFACE_EXTENSION_NAME
#endif
	
#ifdef LINUX_PLATFORM
	#define VK_USE_PLATFORM_WAYLAND_KHR
	#include "volk.h"
	#define VK_PLATFORM_KHR_SURFACE_EXTENSION_NAME VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME
	#include <wayland-client.h>
	#error "Vulkan support not yet implemented for linux"
#endif

#ifdef ANDROID_PLATFORM
	#define VK_USE_PLATFORM_ANDROID_KHR
	#include "volk.h"
	#define VK_PLATFORM_KHR_SURFACE_EXTENSION_NAME VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
	#error "Vulkan support not yet implemented for android"
#endif

#ifndef VK_PLATFORM_KHR_SURFACE_EXTENSION_NAME
	#error "Vulkan support not yet implemented for this platform"
#endif

void vk_rhi_init();
void vk_rhi_end();
RHI_APP_INSTANCE vk_rhi_get_app_instance();

struct VK_DEVICE;

template <typename T>
struct VK_HANDLE 
	: public RHI_HANDLE {

	virtual ~VK_HANDLE() = default;
	void set_handle(RHI_VOID_PTR h) override {

		this->handle = static_cast<T>(h);
	}

	RHI_VOID_PTR get_handle() const override {
		return static_cast<RHI_VOID_PTR>(handle);
	}
	T handle{};
};

struct VK_DEVICE 
	: public RHI_DEVICE
	, public VK_HANDLE<VkDevice> {
	
	~VK_DEVICE() {
		vkDestroyDevice(*this, nullptr);
	}
	VkPhysicalDevice physical_device;
	int32_t queue_family_index[queue_type_count] = { -1, -1, -1 };
};

template <typename T>
struct VK_NON_DISPATCHABLE_HANDLE
	: public VK_HANDLE<T> {
	virtual ~VK_NON_DISPATCHABLE_HANDLE() = default;
	const VK_DEVICE* parent_device = nullptr;
};

struct VK_MEMORY_DESCRIPTOR
	: public RHI_MEMORY_DESCRIPTOR
	, public VK_NON_DISPATCHABLE_HANDLE<VkBuffer> {

	size_t reserved_range = 0;
	size_t reserved_offset = 0;

	~VK_MEMORY_DESCRIPTOR() {
		this->release();
	}
	void release() {
		this->unmap();
		ASSERT_PTR(this->parent_device);
		vkDestroyBuffer(*this->parent_device, *this, nullptr);
		ASSERT_PTR(this->memory_device);
		vkFreeMemory(*this->parent_device, this->memory_device, nullptr);
		this->memory_device = VK_NULL_HANDLE;
	}
	void map() {
		this->unmap();
		ASSERT_PTR(this->parent_device);
		vkMapMemory(*this->parent_device, memory_device, 0, VK_WHOLE_SIZE, 0, &mapped_memory);
	}
	void unmap() {
		if (this->mapped_memory != nullptr) {
			ASSERT_PTR(this->parent_device);
			vkUnmapMemory(*this->parent_device, memory_device);
			this->mapped_memory = nullptr;
		}
	}
	VkDeviceMemory memory_device;
	RHI_VOID_PTR mapped_memory = nullptr;
};

struct VK_MEMORY_DESCRIPTOR_SLOT
	: public RHI_MEMORY_DESCRIPTOR_SLOT {

	RHI_VOID_PTR memory_ptr = nullptr;
};

struct VK_MEMORY_POOL 
	: public VK_NON_DISPATCHABLE_HANDLE<VkDeviceMemory> {

	~VK_MEMORY_POOL() {
		ASSERT_PTR(this->parent_device);
		vkFreeMemory(*this->parent_device, *this, nullptr);
	}
};

struct VK_PIPELINE_STAGE_SYNC {
	virtual ~VK_PIPELINE_STAGE_SYNC() = default;
	VkSemaphore semaphore = VK_NULL_HANDLE;
	pipeline_stage stage = pipeline_stage_none;
};

#define MAX_SYNC_OBJECTS 16
struct VK_COMMAND_QUEUE
	: public RHI_COMMAND_QUEUE
	, public VK_NON_DISPATCHABLE_HANDLE<VkQueue> {

	~VK_COMMAND_QUEUE() {
		// No need to destroy VkQueue, as it is managed by the VkDevice
	}
	// can we use as generic for all graohics apis?
	size_t sync_objects_count = 0;
	VK_PIPELINE_STAGE_SYNC sync_objects[MAX_SYNC_OBJECTS];
};

struct VK_COMMAND_BUFFER
	: public RHI_COMMAND_BUFFER
	, public VK_NON_DISPATCHABLE_HANDLE<VkCommandBuffer> {

	~VK_COMMAND_BUFFER() {
		ASSERT_PTR(this->parent_device);
		ASSERT_PTR(this->command_pool);
		vkFreeCommandBuffers(*this->parent_device, this->command_pool, 1, &handle);
	}
	VkCommandPool command_pool;
	VkDescriptorBufferBindingInfoEXT heaps[4];
};

struct VK_SWAP_CHAIN
	: public RHI_SWAP_CHAIN
	, public VK_NON_DISPATCHABLE_HANDLE<VkSwapchainKHR> {
	~VK_SWAP_CHAIN() {
		ASSERT_PTR(this->parent_device);
		vkDeviceWaitIdle(*this->parent_device);
		vkDestroySwapchainKHR(*this->parent_device, *this, nullptr);
		ASSERT_PTR(this->native_surface);
		vkDestroySurfaceKHR(static_cast<VkInstance>(vk_rhi_get_app_instance()), this->native_surface, nullptr);
		if (this->buffers_count > 0) {
			for (size_t i = 0; i < this->buffers_count; ++i) {
				ASSERT_PTR(this->render_complete_sync[i]);
				ASSERT_PTR(this->next_image_sync[i]);
				vkDestroySemaphore(*this->parent_device, this->next_image_sync[i], nullptr);
				vkDestroySemaphore(*this->parent_device, this->render_complete_sync[i], nullptr);
			}
			delete[] this->next_image_sync;
			delete[] this->render_complete_sync;
		}
	}
	VkSurfaceKHR native_surface = VK_NULL_HANDLE;
	VkSemaphore* next_image_sync;
	VkSemaphore* render_complete_sync;
	VkImageUsageFlags image_usage = 0;
};

struct VK_FENCE
	: public RHI_FENCE
	, public VK_NON_DISPATCHABLE_HANDLE<VkSemaphore> {

	~VK_FENCE() {
		ASSERT_PTR(this->parent_device);
		vkDestroySemaphore(*this->parent_device, *this, nullptr);
	}
};

struct VK_AGNOSTIC_BUFFER_VIEW
	: public RHI_VIEW {

	VkDeviceSize offset;
	VkDeviceSize range;
};

struct VK_IMAGE_VIEW
	: public RHI_VIEW
	, public VK_NON_DISPATCHABLE_HANDLE<VkImageView> {

	~VK_IMAGE_VIEW() {
		ASSERT_PTR(this->parent_device);
		vkDestroyImageView(*this->parent_device, *this, nullptr);
	}
};

struct VK_VIEW
	: public RHI_VIEW
	, public VK_NON_DISPATCHABLE_HANDLE<VkBufferView> {

	~VK_VIEW() {			
		ASSERT_PTR(this->parent_device);
		vkDestroyBufferView(*this->parent_device, *this, nullptr);
	}
};

struct VK_BUFFER
	: public RHI_BUFFER
	, public VK_NON_DISPATCHABLE_HANDLE<VkBuffer> {

	~VK_BUFFER() {
		if (this->parent_device && this->handle)
			vkDestroyBuffer(*this->parent_device, this->handle, nullptr);
	}
	observer_ptr<VK_MEMORY_POOL> memory_pool;
};

struct VK_TEXTURE_2D
	: public VK_NON_DISPATCHABLE_HANDLE<VkImage>
	, public RHI_TEXTURE_2D
	, public RHI_BUFFER {

	virtual ~VK_TEXTURE_2D() {
		if (is_owner == false)
			return;
		ASSERT_PTR(this->parent_device);
		vkDestroyImage(*this->parent_device, *this, nullptr);
	}

	observer_ptr<VK_MEMORY_POOL> memory_pool;
	VkImageLayout mip_zero_layout = VK_IMAGE_LAYOUT_UNDEFINED;
	std::vector<VkImageLayout> other_mip_layouts;
protected:
	bool is_owner = true;
};

struct VK_SAMPLER
	: public RHI_SAMPLER
	, public VK_NON_DISPATCHABLE_HANDLE<VkSampler> {

	~VK_SAMPLER() {
		ASSERT_PTR(this->parent_device);
		vkDestroySampler(*this->parent_device, *this, nullptr);
	}
};

struct VK_SWAP_CHAIN_TEXTURE_2D
	: public VK_TEXTURE_2D {

	VK_SWAP_CHAIN_TEXTURE_2D() {is_owner = false;}
	~VK_SWAP_CHAIN_TEXTURE_2D() = default;
	VkImageLayout mip_zero_layout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImageUsageFlags image_usage = 0;
};

struct VK_RENDER_PASS
	: public RHI_RENDER_PASS {
};

struct VK_COMMAND_ALLOCATOR
	: public VK_NON_DISPATCHABLE_HANDLE<VkCommandPool>
	, public RHI_COMMAND_ALLOCATOR {


	~VK_COMMAND_ALLOCATOR() {

		ASSERT_PTR(this->parent_device);
		vkDestroyCommandPool(*this->parent_device, *this, nullptr);
	}
};

struct VK_BVH_BUFFER
	: public RHI_BUFFER
	, public VK_NON_DISPATCHABLE_HANDLE<VkAccelerationStructureKHR> {
	~VK_BVH_BUFFER() {
		ASSERT_PTR(this->parent_device);
		vkDestroyAccelerationStructureKHR(*this->parent_device, *this, nullptr);
	}
	std::unique_ptr<RHI_BUFFER> storage;
	std::unique_ptr<RHI_BUFFER> scratch;
	std::unique_ptr<RHI_BUFFER> inputs;
	uint32_t instance_count = 0;
	bool allow_update = false;
};

struct VK_HEAP_RANGE {
	VkSpirvResourceTypeFlagBitsEXT mask;
	bool     sampler_heap;   // true -> sampler heap, false -> resource heap
	uint32_t start_slot;     // first slot of the range inside its heap
	uint32_t count;
};

struct VK_PIPELINE_LAYOUT
	: public RHI_PIPELINE_LAYOUT
	, public VK_NON_DISPATCHABLE_HANDLE<VkPipelineLayout> {
	~VK_PIPELINE_LAYOUT() {
		ASSERT_PTR(this->parent_device);
		vkDestroyPipelineLayout(*this->parent_device, *this, nullptr);
	}
	std::vector<VK_HEAP_RANGE> heap_ranges;
};

struct VK_RASTER_PIPELINE
	: public RHI_RASTER_PIPELINE
	, public VK_NON_DISPATCHABLE_HANDLE<VkPipeline> {

	~VK_RASTER_PIPELINE() {
		ASSERT_PTR(this->parent_device);
		vkDestroyPipeline(*this->parent_device, *this, nullptr);
	}
};

struct VK_RT_PIPELINE
	: public RHI_RT_PIPELINE
	, public VK_NON_DISPATCHABLE_HANDLE<VkPipeline> {

	~VK_RT_PIPELINE() {
		ASSERT_PTR(this->parent_device);
		vkDestroyPipeline(*this->parent_device, *this, nullptr);
	}
	// storage for the shader group handles referenced by shader_table entries
	std::vector<uint8_t> group_handles;
};

struct VK_RT_BVH
	: public RHI_RT_BVH
	, public RHI_BUFFER
	, public VK_NON_DISPATCHABLE_HANDLE<VkAccelerationStructureKHR> {
	~VK_RT_BVH() {
		ASSERT_PTR(this->parent_device);
		vkDestroyAccelerationStructureKHR(*this->parent_device, *this, nullptr);
	}
	std::unique_ptr<RHI_BUFFER> storage;
	std::unique_ptr<RHI_BUFFER> scratch;
};

struct VK_SBT_TABLE
	: public RHI_SBT_TABLE
	, public VK_NON_DISPATCHABLE_HANDLE<VkBuffer>
{
	virtual ~VK_SBT_TABLE() = default;
	// owns the underlying buffer and its memory
	std::unique_ptr<RHI_BUFFER> storage;
};

struct VK_BARRIER_GROUP : public RHI_BARRIER_GROUP {

	~VK_BARRIER_GROUP() {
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

	VkMemoryBarrier2* pGlobalBarriers = nullptr;
	VkBufferMemoryBarrier2* pBufferBarriers = nullptr;
	VkImageMemoryBarrier2* pTextureBarriers = nullptr;
	VkDependencyInfo depInfo{};

	VkStructureType Type = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
	uint32_t NumBarriers = 0;
};


const VkFormat vk_resource_format_type[resource_format_count] = {
	VK_FORMAT_UNDEFINED,                // resource_format_none
	VK_FORMAT_R8_UINT,                  // resource_format_uint18
	VK_FORMAT_R16_UINT,                 // resource_format_uint16
	VK_FORMAT_R32_UINT,                 // resource_format_uint32
	VK_FORMAT_R8G8B8A8_UNORM,           // resource_format_R8G8B8A8
	VK_FORMAT_R32_SFLOAT,               // resource_format_float
	VK_FORMAT_R32G32_SFLOAT,            // resource_format_float2
	VK_FORMAT_R32G32B32_SFLOAT,         // resource_format_float3
	VK_FORMAT_R32G32B32A32_SFLOAT,      // resource_format_float4
	VK_FORMAT_D32_SFLOAT_S8_UINT,       // resource_format_d32_float_s8_uint
	VK_FORMAT_D24_UNORM_S8_UINT,        // resource_format_d24_norm_s8_uint
	VK_FORMAT_D32_SFLOAT,               // resource_format_32_float
	VK_FORMAT_D16_UNORM,                // resource_format_d16_norm
	VK_FORMAT_BC1_RGBA_UNORM_BLOCK      // resource_format_bc1_norm
};

const VkMemoryPropertyFlags vk_heap_type[buffer_memory_type_count] = {
	// buffer_memory_type_gpu
	VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,

	// buffer_memory_type_cpu_upload
	VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,

	// buffer_memory_type_cpu_read_back
	VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT,

	// buffer_memory_type_gpu_upload
	VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
};

const VkPipelineStageFlagBits2 vk_pipeline_stages[pipeline_stage_count] = {
		VK_PIPELINE_STAGE_2_NONE,
		VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
		VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT,
		VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT,
		VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
		VK_PIPELINE_STAGE_2_TESSELLATION_CONTROL_SHADER_BIT,
		VK_PIPELINE_STAGE_2_TESSELLATION_EVALUATION_SHADER_BIT,
		VK_PIPELINE_STAGE_2_GEOMETRY_SHADER_BIT,
		VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT,
		VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
		VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
		VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
		VK_PIPELINE_STAGE_2_COPY_BIT,
		VK_PIPELINE_STAGE_2_CLEAR_BIT,
		VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR,
		VK_PIPELINE_STAGE_2_PRE_RASTERIZATION_SHADERS_BIT
};

const VkPrimitiveTopology vk_primitive_topology_type[primitive_topology_count] = {
	VK_PRIMITIVE_TOPOLOGY_MAX_ENUM,       // primitive_topology_none
	VK_PRIMITIVE_TOPOLOGY_POINT_LIST,     // primitive_topology_point
	VK_PRIMITIVE_TOPOLOGY_LINE_LIST,      // primitive_topology_line
	VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,  // primitive_topology_triangle
	VK_PRIMITIVE_TOPOLOGY_PATCH_LIST      // primitive_topology_patch
};

const VkQueueFlags vk_queue_type[queue_type_count] = {
	VK_QUEUE_GRAPHICS_BIT, // queue_type_graphics
	VK_QUEUE_COMPUTE_BIT,  // queue_type_compute
	VK_QUEUE_TRANSFER_BIT  // queue_type_copy
};

const VkImageType vulkan_buffer_type[buffer_type_count] = {
	VK_IMAGE_TYPE_MAX_ENUM, // buffer_type_raw
	VK_IMAGE_TYPE_MAX_ENUM, // buffer_type_bvh
	VK_IMAGE_TYPE_MAX_ENUM, // buffer_type_sbt
	// image buffers
	VK_IMAGE_TYPE_1D,       // buffer_type_image_1d
	VK_IMAGE_TYPE_2D,       // buffer_type_image_2d
	VK_IMAGE_TYPE_3D,       // buffer_type_image_3d
	VK_IMAGE_TYPE_2D,       // buffer_type_depth_stencil
};

constexpr VkStructureType vk_barrier_type[barrier_type_count] = {
	VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, // barrier_type_global
	VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2, // barrier_type_buffer
	VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 // barrier_type_texture
};

#ifdef DEBUG
#define ASSERT_VK_RESULT(expr, ...) ASSERT_EXPR(expr == VK_SUCCESS, __VA_ARGS__)
#else
#define ASSERT_VK_RESULT(expr, ...) expr
#endif

#endif