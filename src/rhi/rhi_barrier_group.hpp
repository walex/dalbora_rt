#ifndef __rhi_barrier_group_hpp__
#define __rhi_barrier_group_hpp__

#include "rhi_impl.hpp"

class RhiGPUBuffer;
class RhiTexture;
class RhiCommandBuffer;
class RhiBarrierGroup 
	: protected RhiImpl<RHI_BARRIER_GROUP> {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiBarrierGroup);

	virtual ~RhiBarrierGroup() = default;
	void emit(RhiCommandBuffer& command_buffer);
protected:
	RhiBarrierGroup(const barrier_type type, const size_t num_elements);
	size_t m_position = 0;
};

class RhiGlobalBarrierGroup
: public RhiBarrierGroup {
public:
	RhiGlobalBarrierGroup(const size_t num_elements);
	void add_barrier(const barrier_sync_stage sync_before, const barrier_access access_before,
		const barrier_sync_stage sync_after, const barrier_access access_after);
};

class RhiBufferBarrierGroup
: public RhiBarrierGroup {
public:
	RhiBufferBarrierGroup(const size_t num_elements);
	void add_barrier(const barrier_sync_stage sync_before, const barrier_access access_before,
		const barrier_sync_stage sync_after, const barrier_access access_after);
	void set_buffer(RhiGPUBuffer& buffer, const size_t position);
};

class RhiTextureBarrierGroup
: public RhiBarrierGroup {
public:
	RhiTextureBarrierGroup(const size_t num_elements);
	void add_barrier(const barrier_sync_stage sync_before, const barrier_access access_before,
		const barrier_sync_stage sync_after, const barrier_access access_after,
		const barrier_texture_layout layout_before, const barrier_texture_layout layout_after,
		const RHI_SUBRESOURCE_RANGE* const subresource_range = nullptr);
	void set_texture(RhiTexture& texture, const size_t position);
};
#endif