#include "rhi.hpp"
#include "gltf_scene.hpp"
#include "RayTraceScene.hpp"
#include "ResourceManager.hpp"
#include "test_api_helpers.hpp"

struct ALIGN_AS_BEGIN(256) _CameraData
{
	float4 camera_pos;
	float4 camera_forward;
	float4 camera_right;
	float4 camera_up;

	float tan_half_fov;
	float aspect;
	float pad0;
	float pad1;
}ALIGN_AS_END;

struct ALIGN_AS_BEGIN(256) GeomrtryInstance {

	size_t vertex_resource_id;
	size_t index_resource_id;
	size_t material_id;
	float4x4 world;
}ALIGN_AS_END;

void cull_geometries(SceneNode& node, std::vector<GeomrtryInstance>& visible_geometries) {
	GeometryNode* geometry_node = dynamic_cast<GeometryNode*>(&node);
	if (geometry_node != nullptr) {
		GeomrtryInstance& instance = visible_geometries.emplace_back();
		auto& vertex_view = geometry_node->get_mesh().get_vertex_view();
		instance.vertex_resource_id = vertex_view.get_descriptor_id();
		const RhiView* index_view = geometry_node->get_mesh().get_index_view();
		if (index_view == nullptr) {
			throw "Error: GeometryNode has no index buffer";
		}
		instance.index_resource_id = index_view->get_descriptor_id();
		instance.material_id = geometry_node->get_mesh().get_material_id();
		instance.world = geometry_node->get_world_transform();
	}
	else {
		for (auto& child : node.get_childs()) {
			cull_geometries(*child, visible_geometries);
		}
	}
}
void test_rt_mesh_obj(int timeout) {

	RhiDevice device;
	RHI_DEVICE_DESC device_desc;
	device_desc.adapter_id = -1;
	device_desc.shader_model = hlsl_shader_model_6_8;
	device_desc.app_instance = rhi_get_app_instance();
	device_desc.graphics_queue_count = 1;
	device_desc.compute_queue_count = 1;
	device_desc.copy_queue_count = 1;
	device_desc.features = device_features_raytracing;
	device.create(device_desc);
	// create command allocator pools
	constexpr size_t MAX_COMMAND_ALLOCATORS = 8;
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_graphics);
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_compute);
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_copy);

	std::unique_ptr<ResourceManager> resources_manager;
	std::unique_ptr<RhiMemoryDescriptors> rtv_memory_descriptors;
	{
		RhiWindow window;
		RhiGraphicsCommandQueue command_queue;
		RhiCommandBuffer command_buffer;
		RhiSwapChain swap_chain;
		RhiRenderTarget rt_render_target;
		RhiTextureView rt_render_target_view;
		RhiStagingBufferUpload camera_transforms;
		RhiView camera_transform_view;
		RhiRayTraceRenderPass rt_render_pass;
		std::unique_ptr<RayTraceScene> scene;
		std::unique_ptr<RhiStagingBufferMap> camera_constant_buffer_map;
		_CameraData camera_matrices;

		RhiTextureBarrierGroup copy_render_target_barrier_before(2), copy_render_target_barrier_after(2);

		// src texture
		copy_render_target_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
			barrier_sync_stage_copy, barrier_access_copy_source,
			barrier_texture_layout_undefined, barrier_texture_layout_copy_source);
		copy_render_target_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_source,
			barrier_sync_stage_none, barrier_access_none,
			barrier_texture_layout_copy_source, barrier_texture_layout_common);

		// dest texture
		copy_render_target_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
			barrier_sync_stage_copy, barrier_access_copy_dest,
			barrier_texture_layout_undefined, barrier_texture_layout_copy_dest);
		copy_render_target_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_dest,
			barrier_sync_stage_none, barrier_access_none,
			barrier_texture_layout_copy_dest, barrier_texture_layout_present);

		RHI_WINDOW_CALLBACKS window_callbacks;
		window_callbacks.on_init = [&](RHI_WINDOW* const UNUSED_PARAM(hwindow)) {
			
			const size_t max_scene_culled_geometries_heap_slots = 1000;
			const size_t max_materials_heap_slots = 1000;
			// max scene geometries culled (GPU read only)
			const size_t read_only_shaders_hrap_slots = max_scene_culled_geometries_heap_slots + max_materials_heap_slots;
			// ray tracing image buffer (GPU read write)
			const size_t rw_shaders_hrap_slots = 1;
			// camera constant buffer (GPU read only)
			const size_t constant_shaders_heap_slots = 1;

			// create resource manager
			resources_manager = std::make_unique<ResourceManager>(device);
			resources_manager->create_descriptor_tables(constant_shaders_heap_slots, read_only_shaders_hrap_slots, rw_shaders_hrap_slots);
			
			rtv_memory_descriptors = std::make_unique<RhiMemoryDescriptors>(device, memory_descriptor_type_rtv,
				RTV_HEAP_DESCRIPTORS_COUNT_DEFAULT);

			command_queue.create(device);
			command_buffer.create(device, command_queue);
			swap_chain.create(window, device, command_queue, 3, resource_format_R8G8B8A8_norm, false, false, false);
			swap_chain.create_views(device, *rtv_memory_descriptors);

			// set command buffer memory descriptor
			command_buffer.set_buffers_memory_descriptor(*resources_manager);

			// create scene
			scene = std::make_unique<RayTraceScene>(*resources_manager, swap_chain.get_format());
			// load scene from file
			std::filesystem::path model_3d_folder = get_executable_folder("test_3d_models");
			std::string model_3d_file = (model_3d_folder / "scene.gltf").string();
			if (std::filesystem::exists(model_3d_file) == false) {
				throw std::exception("3d model file does not exist");
			}
			scene->set_temporal_storage_max_size(1024 * 1024);
			scene->load(model_3d_file, command_queue);

			// create render target
			rt_render_target.create(device, swap_chain.get_format(),
				swap_chain.get_width(), swap_chain.get_height());

			// create camera and setup transform
			camera_transforms.create(device, sizeof(_CameraData));
			float3 bb_min = scene->get_bb_min();
			float3 bb_max = scene->get_bb_max();

			float4 center = float4((bb_min + bb_max) * 0.5f, 1.0f);

			float3 size = bb_max - bb_min;

			float max_dimension =
				std::max({
					size.x,
					size.y,
					size.z
					});

			camera_matrices.camera_pos =
				center + float4(
					0.0f,
					0.0f,
					max_dimension * -0.09f,
					1.0f);

			camera_matrices.camera_forward = (center - camera_matrices.camera_pos);
			camera_matrices.camera_forward.xyz = normalize(camera_matrices.camera_forward.xyz);
			camera_matrices.camera_right =
				float4(1.0f, 0.0f, 0.0f, 0.0f);
			camera_matrices.camera_up =
				float4(0.0f, 1.0f, 0.0f, 0.0f);
			camera_matrices.tan_half_fov =
				0.78f;
			camera_matrices.aspect = static_cast<float>(swap_chain.get_width()) / static_cast<float>(swap_chain.get_height());

			// view render_target (GPU read write)
			rt_render_target_view = rt_render_target.new_view(device, resources_manager->get_rw_buffer_descriptor_slot());

			// add views for transform buffers for shader visibility
			// creation order is related with shader constant buffer registers ids
			camera_transform_view = camera_transforms.new_view(device, shader_view_type_constant_buffer, resources_manager->get_constant_buffer_descriptor_slot());		//  b0

			// create render pass
			rt_render_pass.create(device);

			// map constant buffers
			camera_constant_buffer_map = std::make_unique<RhiStagingBufferMap>(camera_transforms, 0, sizeof(_CameraData));

		};

		window_callbacks.on_idle = [&](RHI_WINDOW* const UNUSED_PARAM(hwindow)) {

			rt_render_pass.set_pipeline(scene->get_pipeline());

			// upload shaders constants
			memcpy(camera_constant_buffer_map->get_data(), &camera_matrices, sizeof(_CameraData));

			rt_render_pass.set_render_target_view(rt_render_target_view);

			RhiTextureView raster_render_target_view = swap_chain.get_next_render_target_view();
			copy_render_target_barrier_before.set_texture(rt_render_target, 0);
			copy_render_target_barrier_before.set_texture(raster_render_target_view, 1);
			copy_render_target_barrier_after.set_texture(rt_render_target, 0);
			copy_render_target_barrier_after.set_texture(raster_render_target_view, 1);

			command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {
				command_buffer.record([&] {
					rt_render_pass.render(command_buffer, [&](RhiCommandBuffer& command_buffer) {

						command_buffer.ray_trace(rt_render_target, scene->get_sbt());
						copy_render_target_barrier_before.emit(command_buffer);
						swap_chain.blit(command_buffer, rt_render_target);
						copy_render_target_barrier_after.emit(command_buffer);
					});
				});
				list.add_command_buffer(command_buffer);
			});
						
			swap_chain.present();
			print_fps();
		};

		window_callbacks.on_end = [&](RHI_WINDOW* const UNUSED_PARAM(hwindow)) {

			
		};

		window.create("test", 800, 600, false, window_callbacks);
		window.mainLoop(timeout);
		command_queue.wait_idle();
	}
	RhiCommandAllocatorPool::Terminate(queue_type_graphics);
	RhiCommandAllocatorPool::Terminate(queue_type_compute);
	RhiCommandAllocatorPool::Terminate(queue_type_copy);
}