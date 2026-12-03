#ifndef __vk_barrier_hpp__
#define __vk_barrier_hpp__

#include "vk_rhi.hpp"

RHI_BARRIER_GROUP* vk_barrier_group_create(barrier_type type, const size_t max_elements);
void vk_barrier_group_add(const RHI_BARRIER_GROUP* group, const RHI_BARRIER_DESC* const desc);
void vk_barrier_update_resource(const RHI_BARRIER_GROUP* group, const size_t group_position,
    const RHI_BUFFER* const buffer);
void vk_barrier_emit(RHI_COMMAND_BUFFER* const command_buffer, const RHI_BARRIER_GROUP* const barrier_group);


#endif