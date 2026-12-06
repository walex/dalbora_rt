#include "RayTracingRenderer.hpp"
#include "SurfaceRadiance.hpp"
#include "ResourceManager.hpp"

RayTracingRenderer::RayTracingRenderer(ResourceManager& rm)
: Renderer(rm),
m_copy_render_target_barrier_before(2), 
m_copy_render_target_barrier_after(2) {
	
	this->create();
	m_ray_trace_render_pass.create(rm.get_device());

	// src texture
	m_copy_render_target_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
		barrier_sync_stage_copy, barrier_access_copy_source,
		barrier_texture_layout_undefined, barrier_texture_layout_copy_source);
	m_copy_render_target_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_source,
		barrier_sync_stage_none, barrier_access_none,
		barrier_texture_layout_copy_source, barrier_texture_layout_common);

	// dest texture
	m_copy_render_target_barrier_before.add_barrier(barrier_sync_stage_none, barrier_access_none,
		barrier_sync_stage_copy, barrier_access_copy_dest,
		barrier_texture_layout_undefined, barrier_texture_layout_copy_dest);
	m_copy_render_target_barrier_after.add_barrier(barrier_sync_stage_copy, barrier_access_copy_dest,
		barrier_sync_stage_none, barrier_access_none,
		barrier_texture_layout_copy_dest, barrier_texture_layout_present);

}

RayTracingRenderer::RayTracingRenderer(ResourceManager& rm, const resource_format surface_format,
	const size_t surface_width, const size_t surface_height)
: RayTracingRenderer(rm) {
	this->create_surface(surface_format, surface_width, surface_height);
}

void RayTracingRenderer::create_surface(resource_format surface_format, size_t surface_width, size_t surface_height) {
	ASSERT_EXPR(m_ray_trace_surface.empty(), "Ray-tracing surface is already created");
	ASSERT_EXPR(surface_width > 0 && surface_height > 0, "Ray-tracing surface dimensions must be nonzero");
	const RhiDevice& device = m_resource_manager.get_device();
	m_ray_trace_surface.create(device, surface_format,
		surface_width, surface_height);
	m_ray_trace_surface_view = m_ray_trace_surface.new_view(device, m_resource_manager.get_rw_buffer_descriptor_slot());
}
 
void RayTracingRenderer::on_render(RhiTextureView& out_surface_view)
{
	ASSERT_PTR(m_sbt);
	ASSERT_EXPR(!m_ray_trace_surface.empty(), "Ray-tracing surface must be created before rendering");

	m_ray_trace_render_pass.set_render_target_view(m_ray_trace_surface_view);

	m_copy_render_target_barrier_before.set_texture(m_ray_trace_surface_view, 0);
	m_copy_render_target_barrier_before.set_texture(out_surface_view, 1);
	m_copy_render_target_barrier_after.set_texture(m_ray_trace_surface_view, 0);
	m_copy_render_target_barrier_after.set_texture(out_surface_view, 1);

	m_ray_trace_render_pass.render(this->get_command_buffer(), [&](RhiCommandBuffer& command_buffer) {

		command_buffer.ray_trace(m_ray_trace_surface, *m_sbt);
	});
	m_copy_render_target_barrier_before.emit(this->get_command_buffer());
	out_surface_view.blit(this->get_command_buffer(), m_ray_trace_surface);
	m_copy_render_target_barrier_after.emit(this->get_command_buffer());
}