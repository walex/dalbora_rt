#include "Scene.hpp"
#include "Mesh.hpp"
#include "PBRMaterial.hpp"
#include "Renderer.hpp"
#include "Camera.hpp"
#include "gltf_scene.hpp"
#include "ResourceManager.hpp"

void Scene::set_camera(BaseCamera* camera) {

	ASSERT_PTR(camera);
	m_camera = camera;
}

void Scene::load(const std::string& scene_path,	RhiCommandQueue& command_queue) {

	RhiCommandBuffer command_buffer;

	// create command buffer
	command_buffer.create(m_resources_manager.get_device(), command_queue);

	// create temmp buffer
	if (m_temporal_storage_max_size > 0) {
		m_tmp_buffer.create(m_resources_manager.get_device(), this->m_temporal_storage_max_size);
	} else {
		//FixME: check gpu buffer direct upload support if not set default max size and print warning
	}
	command_queue.sync_exec([&](RhiCommandQueueBufferList& list) {

		command_buffer.record([&] {

			// load scene
			// TODO: check file extension
			load_gltf_scene(m_resources_manager.get_device(), command_buffer,
				scene_path, 0, this->m_root_node, *this);
		});
		list.add_command_buffer(command_buffer);
	});
	
}

// scene load callback
void Scene::on_geometry_attrib_loaded(RhiCommandBuffer& command_buffer,
	Mesh& mesh, const std::string& attr,
	const uint8_t* const data, const size_t length,
	const size_t stride, const resource_format format) {

	if (data == nullptr)
		return;

	// check if we can upload data directly to gpu memory or we need to use a shared buffer
	if (m_temporal_storage_max_size == 0) {

		// copy vertices directly to gpu memory
		if (attr == "POSITION") {
			mesh.upload_vertices_to_gpu_direct(m_resources_manager.get_device(),
				data, 0,
				length, stride, format, m_geometry_resource_flags);
		}
		else if (attr == "NORMAL") {
			mesh.upload_normals_to_gpu_direct(m_resources_manager.get_device(),
				data, 0,
				length, stride, format);
		}
		else if (attr == "TEXCOORD_0") {
			mesh.upload_uv_to_gpu_direct(m_resources_manager.get_device(),
				data, 0,
				length, stride, format);
		}
		else if (attr == "__indices__") {

			mesh.upload_indices_to_gpu_direct(m_resources_manager.get_device(),
				data, 0,
				length, stride, format, m_geometry_resource_flags);
		}
	}
	else {

		if (m_tmp_buffer.get_length() - tmp_buffer_offset < length) {
			tmp_buffer_offset = 0;
		}
		// copy vertices from shared memory to gpu read only memory
		m_tmp_buffer.map(tmp_buffer_offset, length).copy(data);
		if (attr == "POSITION") {
			mesh.upload_vertices_to_gpu_staged(m_resources_manager.get_device(), command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format, m_geometry_resource_flags);
		}
		else if (attr == "NORMAL") {
			mesh.upload_normals_to_gpu_staged(m_resources_manager.get_device(), command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format);
		}
		else if (attr == "TEXCOORD_0") {
			mesh.upload_uv_to_gpu_staged(m_resources_manager.get_device(), command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format);
		}
		else if (attr == "__indices__") {

			mesh.upload_indices_to_gpu_staged(m_resources_manager.get_device(), command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format, m_geometry_resource_flags);
		}
		tmp_buffer_offset += length;
		if (tmp_buffer_offset >= m_tmp_buffer.get_length()) {
			tmp_buffer_offset = 0;
		}
	}
}

void Scene::on_geometry_loaded(std::unique_ptr<Mesh> mesh) {
	/*
	static std::vector<std::unique_ptr<RhiView>> g_views;
	RhiGPUBufferDevice& vertex_buffer = mesh->get_vertex_buffer();
	//RhiView vb_view = vertex_buffer.new_shader_read_only_view(device);
	//g_views.push_back(std::make_unique<RhiView>(std::move(vb_view)));
	RhiGPUBufferDevice* index_buffer = mesh->get_index_buffer();
	if (index_buffer != nullptr) {
		//RhiView ib_view = index_buffer->new_shader_read_only_view(device);
		//g_views.push_back(std::make_unique<RhiView>(std::move(ib_view)));

	}
	*/
/*
	// create a shader view for vertex and index buffer
	RhiGPUBufferDevice& vertex_buffer = mesh->get_vertex_buffer();
	RhiView vb_view = vertex_buffer.new_shader_view(device);
	std::unique_ptr<RhiView> vertex_view = std::make_unique<RhiView>(std::move(vb_view));
	mesh->set_vertex_view(std::move(vertex_view));
	std::unique_ptr<RhiView> index_view;
	RhiGPUBufferDevice* index_buffer = mesh->get_index_buffer();
	if (index_buffer != nullptr) {
		RhiView ib_view = index_buffer->new_shader_view(device);
		index_view = std::make_unique<RhiView>(std::move(ib_view));
		mesh->set_index_view(std::move(index_view));
	}
*/
	this->m_meshes[mesh->get_group_id()].push_back(std::move(mesh));
}

// callbak when have new scene node
void Scene::on_new_scene_node(RhiCommandBuffer& UNUSED_PARAM(command_buffer),
	SceneNode& node) {

	node.update_world_transform();
}

void Scene::on_scene_loaded(RhiCommandBuffer& UNUSED_PARAM(command_buffer),
	const float3 bb_min, const float3 bb_max) {

	m_bb_min = bb_min;
	m_bb_max = bb_max;

	// create a shader view for vertex and index buffers
	for (auto& [id, meshes] : this->m_meshes) {
		for (auto& mesh : meshes) {
			RhiGPUBuffer& vertex_buffer = mesh->get_vertex_buffer();
			RhiView vb_view = vertex_buffer.new_view(m_resources_manager.get_device(), shader_view_type_read_only_buffer,
				m_resources_manager.get_read_only_buffer_descriptor_slot());
			std::unique_ptr<RhiView> vertex_view = std::make_unique<RhiView>(std::move(vb_view));
			mesh->set_vertex_view(std::move(vertex_view));
			std::unique_ptr<RhiView> index_view;
			RhiGPUBuffer* index_buffer = mesh->get_index_buffer();
			if (index_buffer != nullptr) {
				RhiView ib_view = index_buffer->new_view(m_resources_manager.get_device(), shader_view_type_read_only_buffer,
					m_resources_manager.get_read_only_buffer_descriptor_slot());
				index_view = std::make_unique<RhiView>(std::move(ib_view));
				mesh->set_index_view(std::move(index_view));
			}
		}
	}

}

void Scene::draw(Renderer& render, RhiView& surface_view, const RHI_VIEWPORT& viewport) {

	// TODO: cull here
}