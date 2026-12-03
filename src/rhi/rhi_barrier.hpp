#ifndef __rhi_barrier_hpp__
#define __rhi_barrier_hpp__	

#include "rhi_impl.hpp"

#define DEFAULT_MAX_BARRIER_GROUP_CAPACITY 8
class RhiCommandBuffer;
class RhiGPUBuffer;
class RhiBarrierGroup 
    : public RhiImpl<RHI_BARRIER_GROUP> {
 
public:
    RhiBarrierGroup(barrier_type type);
	 void add_global_barrier(const barrier_sync_stage sync_before, const barrier_sync_stage sync_after,
		const barrier_access access_before, const barrier_access access_after);
	 void add_buffer_barrier(RhiGPUBuffer& buffer, const barrier_sync_stage sync_before, const barrier_sync_stage sync_after,
        const barrier_access access_before, const barrier_access access_after);
	 void add_texture_barrier(RhiGPUBuffer& buffer, const barrier_sync_stage sync_before, const barrier_sync_stage sync_after,
		 const barrier_access access_before, const barrier_access access_after, const barrier_texture_layout layout_before,
		 const barrier_texture_layout layout_after, const RHI_SUBRESOURCE_RANGE& subresources);

     void emit(RhiCommandBuffer& command_buffer);
private:
	size_t m_index = 0;
};

#endif