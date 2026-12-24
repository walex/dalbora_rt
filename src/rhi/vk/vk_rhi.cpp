#include "vk_rhi.hpp"
#include "vk_device.hpp"
#include "vk_memory.hpp"
#include "vk_command_queue.hpp"
#include "vk_command_allocator.hpp"
#include "vk_command_buffer.hpp"
#include "vk_swap_chain.hpp"
#include "vk_render_pass.hpp"
#include "vk_pipeline_layout.hpp"
#include "vk_raster_pipeline.hpp"
#include "vk_buffers.hpp"
#include "vk_texture_2d.hpp"
#include  "vk_sampler.hpp"
#include "vk_rt_pipeline.hpp"
#include "vk_rt_bvh.hpp"
#include "vk_barrier.hpp"

VkInstance create_vk_instance() {

    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "";
    app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.pEngineName = "";
    app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.apiVersion = VK_API_VERSION_1_4;

    // instance extensions
    const char* extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,        // "VK_KHR_surface"
        VK_PLATFORM_KHR_SURFACE_EXTENSION_NAME   // "VK_KHR_win32_surface"
    };

    VkInstanceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.enabledExtensionCount = 2;
    create_info.ppEnabledExtensionNames = extensions;
    create_info.pApplicationInfo = &app_info;

#if defined(DEBUG)
    const std::vector<const char*> validationLayers = {
        "VK_LAYER_KHRONOS_validation"
    };
    create_info.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
    create_info.ppEnabledLayerNames = validationLayers.data();
#endif // DEBUG

    VkInstance instance;
    if (vkCreateInstance(&create_info, nullptr, &instance) != VK_SUCCESS) {
        throw std::runtime_error("¡Error al crear la instancia de Vulkan!");
    }

    volkLoadInstance(instance);

    return instance;
}

static VkInstance app_instance = nullptr;

void vk_rhi_init() {

    if (volkInitialize() != VK_SUCCESS) {
        throw std::runtime_error("Error: cannot initialize volk.");
    }

    app_instance = create_vk_instance();

    // device
    rhi_device_create = &vk_device_create;
    rhi_device_destroy = &vk_device_destroy;

    // heap
    rhi_memory_resource_create_descriptor_table = &vk_memory_create_descriptor_table;
    rhi_memory_resource_get_descriptor_table_slot = &vk_memory_get_descriptor_table_slot;

    // command allocator
    rhi_command_allocator_create = &vk_command_allocator_create;

    // command queue
    rhi_command_queue_create = &vk_command_queue_create;
    rhi_command_queue_execute = &vk_command_queue_execute;
	rhi_command_queue_wait_idle = &vk_command_queue_wait_idle;

    // swap chain api
    rhi_swap_chain_create = &vk_swap_chain_create;
    rhi_swap_chain_create_view = &vk_swap_chain_create_view;
    rhi_swap_chain_present = &vk_swap_chain_present;
    rhi_swap_chain_get_current_buffer_id = &vk_swap_chain_get_current_buffer_id;

    // command buffer
    rhi_command_buffer_create = &vk_command_buffer_create;
    rhi_command_buffer_open = &vk_command_buffer_open;
    rhi_command_buffer_close = &vk_command_buffer_close;
	rhi_command_buffer_draw_triangle_list = &vk_command_buffer_draw_triangle_list;
    rhi_command_buffer_ray_trace = &vk_command_buffer_ray_trace;
    rhi_command_buffer_copy_texture = &vk_command_buffer_copy_texture;

    // render pass
    rhi_render_pass_create = &vk_render_pass_create;
    rhi_render_pass_execute_rt_mode = &vk_render_pass_execute_rt_mode;
    rhi_render_pass_execute_raster_mode = &vk_render_pass_execute_raster_mode;

    // raster pipeline
    rhi_pipeline_layout_create = &vk_pipeline_layout_create;
	rhi_raster_pipeline_create = &vk_raster_pipeline_create;

    // buffers
    rhi_buffers_create_linear = &vk_buffers_create_linear;
    rhi_buffers_create_vertices = &vk_buffers_create_vertices;
    rhi_buffers_create_indices = &vk_buffers_create_indices;
    rhi_buffers_create_depth = &vk_buffers_create_depth;
    rhi_buffers_create_constant = &vk_buffers_create_constant;
    rhi_buffers_map_open = &vk_buffers_map_open;
    rhi_buffers_map_close = &vk_buffers_map_close;

    rhi_buffers_gpu_upload_region = &vk_buffers_gpu_upload_region;
    rhi_buffers_gpu_upload = &vk_buffers_gpu_upload;
    rhi_buffers_gpu_download_region = &vk_buffers_gpu_download_region;
    rhi_buffers_gpu_download = &vk_buffers_gpu_download;
    rhi_buffers_map_write = &vk_buffers_map_write;
    rhi_buffers_map_read = &vk_buffers_map_read;
    rhi_buffers_create_view = &vk_buffers_create_view;
    rhi_sampler_create = &vk_sampler_create;
    rhi_texture_2d_gpu_upload = &vk_texture_2d_gpu_upload;
    rhi_texture_2d_create = &vk_texture_2d_create;
   
    // rt
    rhi_rt_bvh_create = &vk_rt_bvh_create;
    rhi_rt_bvh_build_geometry_instances = &vk_rt_bvh_build_geometry_instances;
    rhi_rt_bvh_update_geometry_instances = &vk_rt_bvh_update_geometry_instances;
    rhi_rt_pipeline_create_sbt = &vk_rt_pipeline_create_sbt;
    rhi_rt_pipeline_create = &vk_rt_pipeline_create;
 
    // barriers
    rhi_barrier_group_create = &vk_barrier_group_create;
    rhi_barrier_group_add = &vk_barrier_group_add;
    rhi_barrier_update_buffer = &vk_barrier_update_buffer;
    rhi_barrier_group_emit = &vk_barrier_emit;
    
}

void vk_rhi_end() {

    if (app_instance != nullptr) {
        vkDestroyInstance(static_cast<VkInstance>(app_instance), nullptr);
        app_instance = nullptr;
    }
}

RHI_APP_INSTANCE vk_rhi_get_app_instance() {
	return app_instance;
}

uint32_t vk_rhi_get_vulkan_api_version() {
    
    return vk_memory_get_api_version();
}

VK_BUFFER::~VK_BUFFER() {
    vk_buffers_destroy_buffer(this);
}

VK_TEXTURE::~VK_TEXTURE() {
    if (is_owner == false)
        return;
    vk_buffers_destroy_texture(this);
}

VK_TEXTURE_VIEW::~VK_TEXTURE_VIEW() {
    vk_buffers_destroy_texture_view(this);
}

VK_BUFFER_VIEW::~VK_BUFFER_VIEW() {
    vk_buffers_destroy_buffer_view(this);
}