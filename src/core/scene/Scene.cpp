#include "Scene.hpp"
#include "Mesh.hpp"
#include "PBRMaterial.hpp"
#include "Renderer.hpp"
#include "Camera.hpp"
#include "gltf_scene.hpp"
#include "ResourceManager.hpp"

Scene::Scene(ResourceManager& rm) 
	: m_root_node(nullptr)
	, m_resources_manager(rm) {
	
	if (m_resources_manager.get_device().gpu_buffer_direct_upload_supported() == true) {
		m_materials_buffer = std::make_unique<RhiGPUBufferDeviceShared>();
	}
	else {
		m_materials_buffer = std::make_unique<RhiGPUBufferDevice>();
	}
	
}

void Scene::set_camera(BaseCamera* camera) {

	ASSERT_PTR(camera);
	m_camera = camera;
}

void Scene::load(const std::string& scene_path,	RhiCommandQueue& command_queue) {

	m_geometries_count = 0;

	m_command_queue_ptr = &command_queue;
	ASSERT_PTR(m_command_queue_ptr);

	// create command buffer
	m_command_buffer.create(m_resources_manager.get_device(), command_queue);

	// create temmp buffer
	if (m_temporal_storage_max_size > 0) {
		m_tmp_buffer.create(m_resources_manager.get_device(), this->m_temporal_storage_max_size);
	} else {
		//FixME: check gpu buffer direct upload support if not set default max size and print warning
		if (m_resources_manager.get_device().gpu_buffer_direct_upload_supported() == false)
			m_tmp_buffer.create(m_resources_manager.get_device(), 10 * 1024 * 1024); // dummy buffer 10 MB
	}
	ASSERT_EXPR(m_command_buffer.open() == true, "Failed to open command buffer");
	load_gltf_scene(m_resources_manager.get_device(),
		scene_path, 0, this->m_root_node, *this);
	this->flush_command_buffer();
	m_command_buffer.close();
}

// scene load callback
void Scene::on_geometry_attrib_loaded(Mesh& mesh, const std::string& attr,
	const uint8_t* const data, const size_t length,
	const size_t stride, const resource_format format) {

	if (data == nullptr)
		return;	

	bool use_gpu_direct_upload = false;
	// check if we can upload data directly to gpu memory or we need to use a shared buffer
	if (use_gpu_direct_upload == true && m_resources_manager.get_device().gpu_buffer_direct_upload_supported(/*TODO Pass buffer size*/) == true) {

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

		if (length > m_tmp_buffer.get_length() - tmp_buffer_offset) {
			this->flush_staging_buffer();			
		}
		ASSERT_EXPR(tmp_buffer_offset + length <= m_tmp_buffer.get_length());
		// copy vertices from shared memory to gpu read only memory
		m_tmp_buffer.map(tmp_buffer_offset, length).copy(data);
		
		if (attr == "POSITION") {
			mesh.upload_vertices_to_gpu_staged(m_resources_manager.get_device(), m_command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format, m_geometry_resource_flags);
		}
		else if (attr == "NORMAL") {
			mesh.upload_normals_to_gpu_staged(m_resources_manager.get_device(), m_command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format);
		}
		else if (attr == "TEXCOORD_0") {
			mesh.upload_uv_to_gpu_staged(m_resources_manager.get_device(), m_command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format);
		}
		else if (attr == "__indices__") {

			mesh.upload_indices_to_gpu_stagged(m_resources_manager.get_device(), m_command_buffer,
				m_tmp_buffer, tmp_buffer_offset,
				length, stride, format, m_geometry_resource_flags);
		}
		tmp_buffer_offset += length;
	}
}

void Scene::on_mesh_loaded(std::unique_ptr<Mesh> mesh) {

	m_geometries_count += 1;
	this->m_meshes[mesh->get_group_id()].push_back(std::move(mesh));
}

void Scene::on_geometries_loaded() {

	this->flush_staging_buffer();
}

// callbak when have new scene node
void Scene::on_new_scene_node(SceneNode& node) {

	node.update_world_transform();
}

void Scene::on_scene_loaded(const float3 bb_min, const float3 bb_max) {

	m_bb_min = bb_min;
	m_bb_max = bb_max;

	// material view
	// TODO: set register order in child class based on specific shader
	this->m_material_view = this->m_materials_buffer->new_view(m_resources_manager.get_device(),
		shader_view_type_read_only_buffer,
		m_resources_manager.new_read_only_buffer_descriptor_slot()); // t1

	// create a shader view for vertex and index buffers
	for (auto& [id, meshes] : this->m_meshes) {
		for (auto& mesh : meshes) {
			RhiGPUBuffer& vertex_buffer = mesh->get_vertex_buffer();
			RhiView vb_view = vertex_buffer.new_view(m_resources_manager.get_device(), shader_view_type_read_only_buffer,
				m_resources_manager.new_read_only_buffer_descriptor_slot());
			std::unique_ptr<RhiView> vertex_view = std::make_unique<RhiView>(std::move(vb_view));
			mesh->set_vertex_view(std::move(vertex_view));
			std::unique_ptr<RhiView> index_view;
			RhiGPUBuffer* index_buffer = mesh->get_index_buffer();
			if (index_buffer != nullptr) {
				RhiView ib_view = index_buffer->new_view(m_resources_manager.get_device(), shader_view_type_read_only_buffer,
					m_resources_manager.new_read_only_buffer_descriptor_slot());
				index_view = std::make_unique<RhiView>(std::move(ib_view));
				mesh->set_index_view(std::move(index_view));
			}
		}
	}

}

std::unique_ptr<Material> Scene::add_material_instance(const std::string& name,	const size_t buffer_offset) {
	
	return std::make_unique<Material>(name, *m_materials_buffer, buffer_offset);
}

void Scene::on_new_material(const std::string& name, const BaseMaterialInfo& material_properties) {
	
	std::unique_ptr<Material> mi = this->add_material_instance(name, m_materials_buffer_offset);
	mi->set_material_properties(material_properties);
	size_t length = mi->get_data_lenght();

	const size_t default_material_buffer_size = 100 * mi->get_data_lenght();
	if (*m_materials_buffer.get() == nullptr) {
		m_materials_buffer->create(m_resources_manager.get_device(),
			default_material_buffer_size, mi->get_data_lenght(),
			resource_format_none,
			resource_flags_none,
			buffer_type_linear);		
	}

	// check if we can upload data directly to gpu memory or we need to use a shared buffer
	if (m_resources_manager.get_device().gpu_buffer_direct_upload_supported(/*TODO Pass buffer size*/) == true) {

		mi->upload_to_gpu_direct();
	}
	else {

		if (length > m_tmp_buffer.get_length() - tmp_buffer_offset) {
			this->flush_staging_buffer();			
		}
		ASSERT_EXPR(tmp_buffer_offset + length <= m_tmp_buffer.get_length());
		m_tmp_buffer.map(tmp_buffer_offset, length).copy(static_cast<uint8_t*>(mi->get_data()));
		mi->upload_to_gpu_stagged(m_command_buffer, m_tmp_buffer, tmp_buffer_offset);
		tmp_buffer_offset += length;
	}
	m_materials_buffer_offset += length;
	m_material_count++;
}

void Scene::on_materials_loaded() {

	this->flush_staging_buffer();
}

void Scene::draw(Renderer& render, RhiView& surface_view, const RHI_VIEWPORT& viewport) {

	// TODO: cull here
}

void Scene::flush_staging_buffer() {

	if (tmp_buffer_offset > 0) {
		this->flush_command_buffer();
		tmp_buffer_offset = 0;
	}	
}

void Scene::flush_command_buffer() {

	ASSERT_PTR(m_command_queue_ptr);
	m_command_buffer.close();
	m_command_queue_ptr->sync_exec([&](RhiCommandQueueBufferList& list) {

		list.add_command_buffer(m_command_buffer);
		});
	ASSERT_EXPR(m_command_buffer.open() == true, "Failed to open command buffer");
}