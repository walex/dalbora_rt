#include "rhi.hpp"
#include "test_api_helpers.hpp"
#include "tiny_dds_loader.hpp"

void test_raster_textured_triangle_obj(int timeout) {

	constexpr size_t MAX_COMMAND_ALLOCATORS = 8;

	RhiDevice device;
	RHI_DEVICE_DESC device_desc;
	device_desc.adapter_id = -1;
	device_desc.shader_model = hlsl_shader_model_6_8;
	device_desc.app_instance = rhi_get_app_instance();
	device_desc.graphics_queue_count = 1;
	device_desc.compute_queue_count = 1;
	device_desc.copy_queue_count = 1;
	device_desc.features = device_features_enable_texture_sampling;
	device.create(device_desc);

	constexpr size_t constant_shader_registers_count = 2;
	constexpr size_t read_only_shader_registers_count = 1;
	constexpr size_t rw_shader_registers_count = 0;
	constexpr size_t resources_count = constant_shader_registers_count + read_only_shader_registers_count + rw_shader_registers_count;
	constexpr size_t sampler_shaders_registers_count = 1;

	memory_descriptors_init(device, resources_count, SAMPLER_DESCRIPTORS_COUNT_DEFAULT,
		RTV_HEAP_DESCRIPTORS_COUNT_DEFAULT, DSV_DESCRIPTORS_COUNT_DEFAULT,
		{ constant_shader_registers_count,read_only_shader_registers_count, rw_shader_registers_count });

	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_graphics);
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_compute);
	RhiCommandAllocatorPool::Initialize(device, MAX_COMMAND_ALLOCATORS, queue_type_copy);
	{
		RhiShaderProgramHLSL vertex_shader;
		RhiShaderProgramHLSL pixel_shader;
		std::vector<uint8_t> bytecode_vs;
		std::vector<uint8_t> bytecode_ps;
		RhiGPUBufferDevice vertex_buffer;
		RhiGPUBufferDevice index_buffer;
		RhiDepthBuffer depth_buffer;
		RhiStagingBufferUpload camera_transforms;
		RhiStagingBufferUpload object_transforms;
		RhiView camera_transform_view;
		RhiView object_transform_view;
		RhiTextureView depth_buffer_view;
		std::unique_ptr<RhiStagingBufferMap> camera_constant_buffer_map;
		std::unique_ptr<RhiStagingBufferMap> object_constant_buffer_map;

		CameraCB camera;
		ObjectCB triangle_transforms;
		get_transforms(get_image_aspect(), triangle_transforms.world, camera.view, camera.projection);


		RhiWindow window;
		RHI_WINDOW_CALLBACKS window_callbacks;

		RhiGraphicsCommandQueue command_queue;
		RhiCommandBuffer command_buffer;
		RhiSwapChain swap_chain;
		RhiRasterRenderPass render_pass;
		RhiPipelineLayout pipeline_layout;
		RhiRasterPipeline pipeline;
		RHI_VIEWPORT vp;

		RhiSampler sampler;
		RhiTexture texture;
		RhiView texture_view;
		RhiStagingBufferUpload texture_buffer;

		RhiTextureBarrierGroup render_target_barrier(1), present_barrier(1);
		RhiTextureBarrierGroup upload_texture_barrier_before(1), upload_texture_barrier_after(1);

		render_target_barrier.add_barrier(barrier_sync_stage_none, barrier_access_none,
			barrier_sync_stage_render_target, barrier_access_render_target_write,
			barrier_texture_layout_undefined, barrier_texture_layout_render_target);
		present_barrier.add_barrier(barrier_sync_stage_render_target, barrier_access_render_target_write,
			barrier_sync_stage_none, barrier_access_none,
			barrier_texture_layout_render_target, barrier_texture_layout_present);

		upload_texture_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
			barrier_sync_stage_copy, barrier_access_copy_dest,
			barrier_texture_layout_undefined, barrier_texture_layout_copy_dest);
		upload_texture_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_dest,
			barrier_sync_stage_pixel_shader, barrier_access_shader_resource_read,
			barrier_texture_layout_copy_dest, barrier_texture_layout_shader_resource);

		window_callbacks.on_init = [&](RHI_WINDOW* const UNUSED_PARAM(hwindow)) {			

			command_queue.create(device);
			command_buffer.create(device, command_queue);
			swap_chain.create(window, device, command_queue, 3, resource_format_R8G8B8A8_norm, false, false, false);
			swap_chain.create_views(device, get_rtv_memory_descriptors());
			render_pass.create(device);

			vp.x = 0;
			vp.y = 0;
			vp.width = static_cast<float>(swap_chain.get_width());
			vp.height = static_cast<float>(swap_chain.get_height());
			vp.min_z = 0.0f;
			vp.max_z = 1.0f;

			command_buffer.set_buffers_memory_descriptor(get_buffers_memory_descriptors());
			command_buffer.set_sampler_memory_descriptor(get_samplers_memory_descriptors());

			RhiStagingBufferUpload shared_vertex_buffer;
			RhiStagingBufferUpload shared_index_buffer;

			// setup shaders
			const std::filesystem::path shaders_path = get_executable_folder("shaders");
			const std::filesystem::path shader_file = shaders_path / "textured_triangle.hlsl";
			const std::string vertex_shader_file = shader_file.string();
			const std::string pixel_shader_file = shader_file.string();

			size_t indices_size = get_triangle_indices_size();
			size_t indices_stride = indices_size / get_triangle_index_count();

			// add input descriptors
			pipeline.add_input_descriptor("POSITION", 0, resource_format_float3);
			pipeline.add_input_descriptor("TEXCOORD", 12, resource_format_float2);

			// save geometry buffers
			size_t vertices_size(get_triangle_vertex_uv_size());
			size_t vertices_stride = vertices_size / get_triangle_vertex_uv_count();

			// setup pipeline layout
			// add layout descriptors ( order mathers )

			// add layout descriptor for texture samplin
			pipeline_layout.set_shader_descriptors(shader_view_type_constant_buffer, 0, constant_shader_registers_count);
			pipeline_layout.set_shader_descriptors(shader_view_type_read_only_texture_buffer, 0, read_only_shader_registers_count);
			pipeline_layout.set_shader_sampler_descriptor_offset(0, sampler_shaders_registers_count);

			// compile shaders
			{
				const std::string vs_entry_point = "VSMain";
				const std::string ps_entry_point = "PSMain";

				RhiShaderProgramHLSL vertex_shader_tmp;
				RhiShaderProgramHLSL pixel_shader_tmp;
				byte_code_format bc_format = byte_code_format_input_hlsl;
				if (rhi_get_device_type() == rhi_device_type_vulkan) {
					int flag = static_cast<int>(bc_format) | static_cast<int>(byte_code_format_output_spirv);
					bc_format = static_cast<byte_code_format>(flag);
				}
				vertex_shader_tmp.create(vertex_shader_file,
					vs_entry_point, "vs_6_0", bc_format);
				pixel_shader_tmp.create(pixel_shader_file,
					ps_entry_point, "ps_6_0", bc_format);

				vertex_shader_tmp.to_binary_file("C:\\Users\\wadrw.MSI\\Documents\\temp\\simple_triangle_vs.cso");
				pixel_shader_tmp.to_binary_file("C:\\Users\\wadrw.MSI\\Documents\\temp\\simple_triangle_ps.cso");

				vertex_shader.from_binary_file("C:\\Users\\wadrw.MSI\\Documents\\temp\\simple_triangle_vs.cso", vs_entry_point);
				pixel_shader.from_binary_file("C:\\Users\\wadrw.MSI\\Documents\\temp\\simple_triangle_ps.cso", ps_entry_point);

				// delete temporary shader files
				std::filesystem::remove("C:\\Users\\wadrw.MSI\\Documents\\temp\\simple_triangle_vs.cso");
				std::filesystem::remove("C:\\Users\\wadrw.MSI\\Documents\\temp\\simple_triangle_ps.cso");

			}


			// setup pipeline
			RhiRasterPipelineShaderPrograms shader_programs;
			shader_programs.vertex_shader = &vertex_shader;
			shader_programs.vertex_stride = vertices_stride;
			shader_programs.index_stride = indices_stride;
			shader_programs.pixel_shader = &pixel_shader;

			// create pipeline layout
			pipeline_layout.create(device, primitive_topology_triangle,
				swap_chain.get_format(), resource_format_d24_norm_s8_uint);

			// create pipeline
			RhiMemoryDescriptors& sampler_descriptor = get_samplers_memory_descriptors();
			pipeline.create(device, pipeline_layout,
				shader_programs, get_buffers_memory_descriptors(),
				&sampler_descriptor);

			// render target barrier

			// copy vertices to cpu visible memory
			vertex_buffer.create(device, vertices_size,
				vertices_stride, resource_format_float3);
			shared_vertex_buffer.create(device, vertices_size);
			{
				auto v_map_info = shared_vertex_buffer.map(0, vertices_size);
				memcpy(v_map_info.get_data(), get_triangle_vertices_uv(),
					v_map_info.get_length());
			}

			// copy indices to cpu visible memory
			index_buffer.create(device, indices_size,
				indices_stride, resource_format_uint16);
			shared_index_buffer.create(device, indices_size);
			{
				auto i_map_info = shared_index_buffer.map(0, indices_size);
				memcpy(i_map_info.get_data(), get_triangle_indices(),
					i_map_info.get_length());
			}

			// upload vertices e indices data to gpu only memory
			command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

				command_buffer.record([&] {

					vertex_buffer.upload(command_buffer, shared_vertex_buffer);
					index_buffer.upload(command_buffer, shared_index_buffer);
					});

				list.add_command_buffer(command_buffer);
				});

			// create depth buffers
			depth_buffer.create(device, window.get_width(),
				window.get_height(), resource_format_d24_norm_s8_uint);

			// create camera transform buffer
			camera_transforms.create(device, sizeof(CameraCB));

			// create triangle transform buffer
			object_transforms.create(device, sizeof(ObjectCB));

			// views
			depth_buffer_view = depth_buffer.new_view(device, get_dsv_memory_descriptors().next_descriptor_ptr());

			// add views for transform buffers for shader visibility
			// creation order is related with shader constant buffer registers ids
			camera_transform_view = camera_transforms.new_view(device, shader_view_type_constant_buffer,
				get_buffers_memory_descriptors().next_descriptor_ptr());		// cb reg 0
			object_transform_view = object_transforms.new_view(device, shader_view_type_constant_buffer,
				get_buffers_memory_descriptors().next_descriptor_ptr());	// cb reg 1

			// map constant buffers
			camera_constant_buffer_map = std::make_unique<RhiStagingBufferMap>(camera_transforms, 0,
				sizeof(CameraCB));
			object_constant_buffer_map = std::make_unique<RhiStagingBufferMap>(object_transforms, 0,
				sizeof(ObjectCB));

			// set depth buffer to render pass
			render_pass.set_depth_buffer(depth_buffer_view);
			// set pipeline to render pass
			render_pass.set_pipeline(pipeline);

			sampler.create(device, get_samplers_memory_descriptors().next_descriptor_ptr());

			const std::filesystem::path texture_folder = get_executable_folder("test_3d_models");
			const std::filesystem::path texture_file = texture_folder / "test_texture.dds";
			std::string texture_path = texture_file.string();
			tinyddsloader::DDSFile dds;
			auto ret = dds.Load(texture_path.c_str());
			if (tinyddsloader::Result::Success != ret)
			{
				throw std::exception("Failed to load texture");
			}
			if (dds.GetTextureDimension() !=
				tinyddsloader::DDSFile::TextureDimension::Texture2D)
			{
				throw std::exception("Failed is not a 2D texture");
			}

			texture.create(device,
				dxgi_to_resource(dds.GetFormat()),
				static_cast<size_t>(dds.GetWidth()),
				static_cast<size_t>(dds.GetHeight()),
				dds.IsCubemap(),
				static_cast<size_t>(dds.GetDepth()),
				static_cast<size_t>(dds.GetTextureDimension()) - 1,
				static_cast<size_t>(dds.GetMipCount()));
			texture_view = texture.new_read_only_view(device, get_buffers_memory_descriptors().next_descriptor_ptr(1));

			// copy texture data        
			texture_buffer.create(device, texture.get_hw_length());
			{
				auto map_info = texture_buffer.map(0, texture.get_hw_length());
				size_t mip_count = texture.get_mips().size();
				const RHI_TEXTURE_MIPS* const mips = texture.get_mips().data();
				copy_bc1_image_data_with_mips(dds, mips, mip_count, map_info.get_data());
			}
			// upload texture buffer
			upload_texture_barrier_before.set_texture(texture, 0);
			upload_texture_barrier_after.set_texture(texture, 0);
			// upload vertices e indices data to gpu only memory
			command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

				command_buffer.record([&] {

					upload_texture_barrier_before.emit(command_buffer);
					texture.upload(command_buffer, texture_buffer);
					upload_texture_barrier_after.emit(command_buffer);
				});

				list.add_command_buffer(command_buffer);
			});

		};

		window_callbacks.on_idle = [&](RHI_WINDOW* UNUSED_PARAM(hwindow)) {

			float dt = get_delta_time();
			triangle_transforms.world = rotate_triangle(dt);

			// upload shaders constants
			memcpy(camera_constant_buffer_map->get_data(), &camera,
				sizeof(CameraCB));
			memcpy(object_constant_buffer_map->get_data(), &triangle_transforms,
				sizeof(ObjectCB));

			RhiTextureView render_target_view = swap_chain.get_next_render_target_view();
			render_pass.set_view_port(vp);
			render_pass.set_render_target_view(render_target_view);
			render_target_barrier.set_texture(render_target_view, 0);
			present_barrier.set_texture(render_target_view, 0);

			command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

				command_buffer.record([&] {

					render_target_barrier.emit(command_buffer);

					render_pass.render(command_buffer, [&](RhiCommandBuffer& UNUSED_PARAM(command_buffer)) {

						command_buffer.draw_triangle_list(vertex_buffer, &index_buffer);
					});

					present_barrier.emit(command_buffer);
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