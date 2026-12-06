
#ifndef __RayTracingRenderer_h__
#define __RayTracingRenderer_h__

#include "Renderer.hpp"

class RhiShaderBindingTable;
class RayTracingRenderer: public Renderer
{
public:
	explicit RayTracingRenderer(ResourceManager& rm);
	RayTracingRenderer(ResourceManager& rm, const resource_format surface_format,
		const size_t surface_width, const size_t surface_height);
	virtual ~RayTracingRenderer() = default;
	// Called once after the output extent is known, before rendering.
	void create_surface(resource_format surface_format, size_t surface_width, size_t surface_height);
	void set_rt_pipeline(RhiRayTracePipeline& pipeline) override {
		m_ray_trace_render_pass.set_pipeline(pipeline);
	}
	void set_bindig_table(RhiShaderBindingTable& sbt) override {
		m_sbt = &sbt;
	}
protected:
	void on_render(RhiTextureView& out_surface_view);
private:
	RhiRenderTarget m_ray_trace_surface;
	RhiTextureView m_ray_trace_surface_view;
	RhiRayTraceRenderPass m_ray_trace_render_pass;
	RhiShaderBindingTable *m_sbt = nullptr;
	RhiTextureBarrierGroup m_copy_render_target_barrier_before, m_copy_render_target_barrier_after;
};

#endif // __RayTracingRenderer_h__
