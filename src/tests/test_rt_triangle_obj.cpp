#include "rhi.hpp"
#include "test_api_helpers.hpp"

void test_rt_triangle_obj(int timeout) {

	constexpr size_t MAX_COMMAND_ALLOCATORS = 8;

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

	memory_descriptors_init(device, BUFFERS_DESCRIPTORS_COUNT_DEFAULT, SAMPLER_DESCRIPTORS_COUNT_DEFAULT,
		RTV_HEAP_DESCRIPTORS_COUNT_DEFAULT, DSV_DESCRIPTORS_COUNT_DEFAULT);

	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_graphics);
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_compute);
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_copy);
	{
		RhiRenderTarget rt_render_target;
		RhiTextureView rt_render_target_view;
		RhiShaderProgramHLSL ray_gen_shader;
		RhiShaderProgramHLSL miss_shader;
		RhiShaderProgramHLSL closest_hit_shader;
		RhiGPUBufferDevice vertex_buffer;
		RhiGPUBufferDevice index_buffer;
		std::vector<RhiRayTraceGeometryBuffer> geometry_buffers;
		RhiRayTraceGeometrydBufferInstances geometry_instances;
		RhiView geometry_instances_views;
		RhiSharedBufferUpload camera_transforms;
		RhiView camera_transform_view;
		RhiRayTraceRenderPass rt_render_pass;
		RhiShaderBindingTable sbt;

		std::unique_ptr<RhiSharedBufferMap> camera_constant_buffer_map;
		CameraCBRT camera_matrices;
		camera_matrices.camera_pos =
			float4(0.0f, 0.0f, -3.0f, 1.0f);
		camera_matrices.camera_forward =
			float4(0.0f, 0.0f, 1.0f, 0.0f);
		camera_matrices.camera_right =
			float4(1.0f, 0.0f, 0.0f, 0.0f);
		camera_matrices.camera_up =
			float4(0.0f, 1.0f, 0.0f, 0.0f);
		camera_matrices.tanHalfFov =
			0.7002075f;
		camera_matrices.aspect = get_image_aspect();

		float4x4 rotation_matrix = float4x4::Identity();
		std::vector<std::vector<const float*>> instances_transforms;

		RhiWindow window;
		RHI_WINDOW_CALLBACKS window_callbacks;

		RhiGraphicsCommandQueue command_queue;
		RhiCommandBuffer command_buffer;
		RhiSwapChain swap_chain;
		RhiPipelineLayout pipeline_layout;
		RhiRayTracePipeline ray_trace_pipeline;
		RHI_VIEWPORT vp;

		RhiTextureBarrierGroup copy_render_target_barrier_before(2), copy_render_target_barrier_after(2);
		RhiGlobalBarrierGroup rt_geometry_update_barrier(1);
		
		// src texture update barrier
		copy_render_target_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
			barrier_sync_stage_copy, barrier_access_copy_source,
			barrier_texture_layout_undefined, barrier_texture_layout_copy_source);
		copy_render_target_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_source,
			barrier_sync_stage_none, barrier_access_none,
			barrier_texture_layout_copy_source, barrier_texture_layout_common);

		// dest texture update barrier
		copy_render_target_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
			barrier_sync_stage_copy, barrier_access_copy_dest,
			barrier_texture_layout_undefined, barrier_texture_layout_copy_dest);
		copy_render_target_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_dest,
			barrier_sync_stage_none, barrier_access_none,
			barrier_texture_layout_copy_dest, barrier_texture_layout_present);

		// geometry update barrier
		rt_geometry_update_barrier.add_barrier(barrier_sync_stage_bvh, barrier_access_bvh_read,
			barrier_sync_stage_bvh, barrier_access_bvh_write);

		window_callbacks.on_init = [&](RHI_WINDOW* UNUSED_PARAM(hwindow)) {

			command_queue.create(device);
			command_buffer.create(device, command_queue);
			command_buffer.set_buffers_memory_descriptor(get_buffers_memory_descriptors());
			swap_chain.create(window, device, command_queue, 3, resource_format_R8G8B8A8_norm, false, false, false);
			swap_chain.create_views(device, get_rtv_memory_descriptors());

			vp.x = 0;
			vp.y = 0;
			vp.width = static_cast<float>(swap_chain.get_width());
			vp.height = static_cast<float>(swap_chain.get_height());
			vp.min_z = 0.0f;
			vp.max_z = 1.0f;

			constexpr size_t constant_shader_registers_count = 5;
			constexpr size_t read_only_shader_registers_count = 5;
			constexpr size_t rw_shader_registers_count = 5;

			// setup shaders
			std::filesystem::path shader_path = get_executable_folder("shaders");
			shader_path = shader_path / "simple_rt.hlsl";
			std::string ray_gen_shader_file = shader_path.string();
			std::string miss_shader_file = shader_path.string();
			std::string closest_hit_shader_file = shader_path.string();

			// save geometry buffers
			size_t vertices_size = get_triangle_vertex_size();
			size_t indices_size = get_triangle_indices_size();
			size_t vertices_stride = vertices_size / get_triangle_vertex_count();
			size_t indices_stride = indices_size / get_triangle_index_count();

			// create render target
			rt_render_target.create(device, swap_chain.get_format(),
				swap_chain.get_width(), swap_chain.get_height());
			camera_matrices.aspect = static_cast<float>(swap_chain.get_width()) / static_cast<float>(swap_chain.get_height());

			byte_code_format bc_format = byte_code_format_input_hlsl;
			if (rhi_get_device_type() == rhi_device_type_vulkan) {
				int flag = static_cast<int>(bc_format) | static_cast<int>(byte_code_format_output_spirv);
				bc_format = static_cast<byte_code_format>(flag);
			}
			// compile shaders
			ray_gen_shader.create(ray_gen_shader_file,
				"RayGen", "lib_6_6", bc_format);
			miss_shader.create(miss_shader_file,
				"Miss", "lib_6_6", bc_format);
			closest_hit_shader.create(closest_hit_shader_file,
				"ClosestHit", "lib_6_6", bc_format);

			// add layout descriptors
			pipeline_layout.set_shader_descriptors(shader_view_type_constant_buffer, 0, constant_shader_registers_count);
			pipeline_layout.set_shader_descriptors(shader_view_type_read_only_buffer, 0, read_only_shader_registers_count);
			pipeline_layout.set_shader_descriptors(shader_view_type_rw_buffer, 0, rw_shader_registers_count);

			// create pipeline layout
			pipeline_layout.create(device, primitive_topology_triangle, swap_chain.get_format(), resource_format_d24_norm_s8_uint);

			// rt pipeline config
			std::string ray_gen_entry_point = "RayGen";
			std::string miss_entry_point = "Miss";
			std::string closest_hit_entry_point = "ClosestHit";

			// config ray trace shader
			RhiRayTracePipelineShaderPrograms ray_trace_shader_programs;
			std::vector<RHI_RT_HIT_GROUP_DESC>& hit_groups_desc = ray_trace_shader_programs.hit_groups_desc;
			auto& hg = hit_groups_desc.emplace_back();
			strcpy_s(hg.name_id, "HG_1");
			hg.closest_hit.blob = closest_hit_shader;
			strcpy_s(hg.closest_hit.name_id, closest_hit_entry_point.c_str());

			std::vector<RHI_RT_SHADER_UNIT_DESC>& miss_shader_desc = ray_trace_shader_programs.miss_shaders_desc;
			auto& miss_1 = miss_shader_desc.emplace_back();
			miss_1.blob = miss_shader;
			strcpy_s(miss_1.name_id, miss_entry_point.c_str());

			std::vector<RHI_RT_SHADER_UNIT_DESC>& ray_gen_shader_desc = ray_trace_shader_programs.ray_gen_shaders_desc;
			auto& ray_gen = ray_gen_shader_desc.emplace_back();
			strcpy_s(ray_gen.name_id, ray_gen_entry_point.c_str());
			ray_gen.blob = ray_gen_shader;

			ray_trace_shader_programs.ray_gen_shader = &ray_gen_shader;
			ray_trace_shader_programs.miss_shader = &miss_shader;
			ray_trace_shader_programs.closest_hit_shader = &closest_hit_shader;
			ray_trace_shader_programs.ray_payload_size = sizeof(RayPayload);
			ray_trace_pipeline.create(device, pipeline_layout, ray_trace_shader_programs);

			// shader binding table
			sbt.create(device, ray_trace_pipeline, ray_trace_shader_programs);

			// create camera transform buffer
			camera_transforms.create(device, sizeof(CameraCBRT));

			// copy vertices to cpu visible memory
			RhiSharedBufferUpload shared_vertex_buffer;
			vertex_buffer.create(device, vertices_size, vertices_stride, resource_format_float3, resource_flags_acceletarion_structure_binding);
			shared_vertex_buffer.create(device, vertices_size);
			{
				auto v_map_info = shared_vertex_buffer.map(0, vertices_size);
				memcpy(v_map_info.get_data(), get_triangle_vertices(), v_map_info.get_length());
			}

			// copy indices to cpu visible memory
			RhiSharedBufferUpload shared_index_buffer;
			index_buffer.create(device, indices_size, indices_stride, resource_format_uint16, resource_flags_acceletarion_structure_binding);
			shared_index_buffer.create(device, indices_size);
			{
				auto i_map_info = shared_index_buffer.map(0, indices_size);
				memcpy(i_map_info.get_data(), get_triangle_indices(), i_map_info.get_length());
			}
			// upload vertices e indices data to gpu only memory
			command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

				command_buffer.record([&] {

					// create geometry buffer
					vertex_buffer.upload(command_buffer, shared_vertex_buffer);
					index_buffer.upload(command_buffer, shared_index_buffer);
					auto& geometry_buffer = geometry_buffers.emplace_back();
					auto& transforms = instances_transforms.emplace_back();
					transforms.push_back(reinterpret_cast<float*>(&rotation_matrix));
					geometry_buffer.create(device, command_buffer, vertex_buffer, &index_buffer);
					geometry_instances.create(device, command_buffer, geometry_buffers, instances_transforms);

					});

				list.add_command_buffer(command_buffer);
				});

			// views	
			// 
			// view BVH (GPU read only)
			geometry_instances_views = geometry_instances.new_view(device, get_buffers_memory_descriptors().next_descriptor_ptr(1));

			// view render_target (GPU read write)
			rt_render_target_view = rt_render_target.new_view(device, get_buffers_memory_descriptors().next_descriptor_ptr(2));

			// create render pass
			rt_render_pass.create(device);

			// add views for transform buffers for shader visibility
			// creation order is related with shader constant buffer registers ids
			camera_transform_view = camera_transforms.new_view(device, shader_view_type_constant_buffer, get_buffers_memory_descriptors().next_descriptor_ptr());		// cb reg 0

			// map constant buffers
			camera_constant_buffer_map = std::make_unique<RhiSharedBufferMap>(camera_transforms, 0, sizeof(CameraCBRT));


			};

		window_callbacks.on_idle = [&](RHI_WINDOW* UNUSED_PARAM(hwindow)) {

			rt_render_pass.set_pipeline(ray_trace_pipeline);

			float dt = get_delta_time();
			rotation_matrix = rotate_triangle(dt);
			std::vector<float*> new_t;
			new_t.push_back(reinterpret_cast<float*>(&rotation_matrix));

			// upload shaders constants
			memcpy(camera_constant_buffer_map->get_data(), &camera_matrices, sizeof(CameraCBRT));

			rt_render_pass.set_render_target_view(rt_render_target_view);
			RhiTextureView raster_render_target_view = swap_chain.get_next_render_target_view();
			copy_render_target_barrier_before.set_texture(rt_render_target, 0);
			copy_render_target_barrier_before.set_texture(raster_render_target_view, 1);
			copy_render_target_barrier_after.set_texture(rt_render_target, 0);
			copy_render_target_barrier_after.set_texture(raster_render_target_view, 1);

			command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

				command_buffer.record([&] {
				
					geometry_instances.update(device, command_buffer, geometry_buffers.at(0), new_t);

					rt_geometry_update_barrier.emit(command_buffer);

					rt_render_pass.render(command_buffer, [&](RhiCommandBuffer& command_buffer) {
						command_buffer.ray_trace(rt_render_target, sbt);
					});

					copy_render_target_barrier_before.emit(command_buffer);
					swap_chain.blit(command_buffer, rt_render_target);
					copy_render_target_barrier_after.emit(command_buffer);
				});
				list.add_command_buffer(command_buffer);
			});

			swap_chain.present();
			};

		window_callbacks.on_end = [&](RHI_WINDOW* UNUSED_PARAM(hwindow)) {
			};

		window.create("test", 800, 600, false, window_callbacks);
		window.mainLoop(timeout);
	}
	RhiCommandAllocatorPool::Terminate(queue_type_graphics);
	RhiCommandAllocatorPool::Terminate(queue_type_compute);
	RhiCommandAllocatorPool::Terminate(queue_type_copy);
	memory_descriptors_end();
}