#include "rhi_barrier.hpp"
#include "rhi_gpu_buffer.hpp"
#include "rhi_command_buffer.hpp"

#define DEFAULT_MAX_BARRIER_GROUP_CAPACITY 8

RhiBarrierGroup::RhiBarrierGroup(barrier_type type) 
	: RhiImpl<RHI_BARRIER_GROUP>(rhi_barrier_group_create(type, DEFAULT_MAX_BARRIER_GROUP_CAPACITY)) {
}

void RhiBarrierGroup::add_global_barrier(const barrier_sync_stage sync_before, const barrier_sync_stage sync_after,
	const barrier_access access_before, const barrier_access access_after) {
	
	ASSERT_EXPR(m_index < DEFAULT_MAX_BARRIER_GROUP_CAPACITY, "Exceeded maximum barrier group capacity");

	RHI_BARRIER_DESC desc;
	desc.type = barrier_type_global;
	desc.sync_before = sync_before;
	desc.sync_after = sync_after;
	desc.access_before = access_before;
	desc.access_after = access_after;
	desc.group_position = m_index++;
	rhi_barrier_group_add(*this, &desc);
}

void RhiBarrierGroup::add_buffer_barrier(RhiGPUBuffer& buffer, const barrier_sync_stage sync_before, const barrier_sync_stage sync_after,
	const barrier_access access_before, const barrier_access access_after) {

	ASSERT_EXPR(m_index < DEFAULT_MAX_BARRIER_GROUP_CAPACITY, "Exceeded maximum barrier group capacity");

	RHI_BARRIER_DESC desc;
	desc.type = barrier_type_buffer;
	desc.sync_before = sync_before;
	desc.sync_after = sync_after;
	desc.access_before = access_before;
	desc.access_after = access_after;
	desc.buffer = buffer;
	desc.group_position = m_index++;
	rhi_barrier_group_add(*this, &desc);
}

void RhiBarrierGroup::add_texture_barrier(RhiGPUBuffer& buffer, const barrier_sync_stage sync_before, const barrier_sync_stage sync_after,
	const barrier_access access_before, const barrier_access access_after, const barrier_texture_layout layout_before,
	const barrier_texture_layout layout_after, const RHI_SUBRESOURCE_RANGE& subresources) {

	ASSERT_EXPR(m_index < DEFAULT_MAX_BARRIER_GROUP_CAPACITY, "Exceeded maximum barrier group capacity");

	RHI_BARRIER_DESC desc;
	desc.type = barrier_type_texture;
	desc.sync_before = sync_before;
	desc.sync_after = sync_after;
	desc.access_before = access_before;
	desc.access_after = access_after;
	desc.layout_after = layout_after;
	desc.layout_before = layout_before;
	desc.subresources = subresources;
	desc.buffer = buffer;
	desc.group_position = m_index++;
	rhi_barrier_group_add(*this, &desc);
}

void RhiBarrierGroup::emit(RhiCommandBuffer& command_buffer) {

	rhi_barrier_group_emit(command_buffer, *this);
}