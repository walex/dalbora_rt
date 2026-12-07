#include "rhi_barrier_group.hpp"
#include "rhi_gpu_buffer.hpp"
#include "rhi_texture.hpp"
#include "rhi_command_buffer.hpp"

RhiBarrierGroup::RhiBarrierGroup(const barrier_type type, const size_t num_elements)
: RhiImpl<RHI_BARRIER_GROUP>(nullptr) {
	this->set_handle(rhi_barrier_group_create(type, num_elements));
}

void RhiBarrierGroup::emit(RhiCommandBuffer& command_buffer) {
	rhi_barrier_group_emit(command_buffer, *this);
}

RhiGlobalBarrierGroup::RhiGlobalBarrierGroup(const size_t num_elements)
	: RhiBarrierGroup(barrier_type_global, num_elements) {
}

void RhiGlobalBarrierGroup::add_barrier(const barrier_sync_stage sync_before, const barrier_access access_before,
	const barrier_sync_stage sync_after, const barrier_access access_after) {

	RHI_BARRIER_DESC barrier_desc;
	barrier_desc.type = barrier_type_global;
	barrier_desc.sync_before = sync_before;
	barrier_desc.sync_after = sync_after;
	barrier_desc.access_before = access_before;
	barrier_desc.access_after = access_after;
	barrier_desc.group_position = m_position++;
	rhi_barrier_group_add(this->get_handle(), &barrier_desc);
}

RhiBufferBarrierGroup::RhiBufferBarrierGroup(const size_t num_elements)
	: RhiBarrierGroup(barrier_type_buffer, num_elements) {
}

void RhiBufferBarrierGroup::add_barrier(const barrier_sync_stage sync_before, const barrier_access access_before,
	const barrier_sync_stage sync_after, const barrier_access access_after) {

	RHI_BARRIER_DESC barrier_desc;
	barrier_desc.type = barrier_type_buffer;
	barrier_desc.sync_before = sync_before;
	barrier_desc.sync_after = sync_after;
	barrier_desc.access_before = access_before;
	barrier_desc.access_after = access_after;
	barrier_desc.buffer = nullptr;
	barrier_desc.group_position = m_position++;
	rhi_barrier_group_add(this->get_handle(), &barrier_desc);
}

void RhiBufferBarrierGroup::set_buffer(RhiGPUBuffer& buffer, const size_t position) {
	rhi_barrier_update_buffer(this->get_handle(), position, buffer);
}

RhiTextureBarrierGroup::RhiTextureBarrierGroup(const size_t num_elements)
	: RhiBarrierGroup(barrier_type_texture, num_elements) {
}

void RhiTextureBarrierGroup::add_barrier(const barrier_sync_stage sync_before, const barrier_access access_before,
	const barrier_sync_stage sync_after, const barrier_access access_after,
	const barrier_texture_layout layout_before, const barrier_texture_layout layout_after,
	const RHI_SUBRESOURCE_RANGE* const subresource_range) {

	RHI_BARRIER_DESC barrier_desc;
	barrier_desc.type = barrier_type_texture;
	barrier_desc.sync_before = sync_before;
	barrier_desc.sync_after = sync_after;
	barrier_desc.access_before = access_before;
	barrier_desc.access_after = access_after;
	barrier_desc.buffer = nullptr;
	barrier_desc.layout_before = layout_before;
	barrier_desc.layout_after = layout_after;
	barrier_desc.group_position = m_position++;
	barrier_desc.subresources = (subresource_range) ? *subresource_range : RHI_SUBRESOURCE_RANGE({});
	rhi_barrier_group_add(this->get_handle(), &barrier_desc);
}

void RhiTextureBarrierGroup::set_texture(RhiTexture& texture, const size_t position) {
	rhi_barrier_update_buffer(this->get_handle(), position, dynamic_cast<RHI_BUFFER*>(static_cast<RHI_TEXTURE_2D*>(texture)));
}