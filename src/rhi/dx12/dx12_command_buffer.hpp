#ifndef __dx12_command_buffer_hpp__
#define __dx12_command_buffer_hpp__

#include "dx12_rhi.hpp"

RHI_COMMAND_BUFFER* dx12_command_buffer_create(	const RHI_COMMAND_BUFFER_DESC* const desc);
void dx12_command_buffer_draw_triangle_list( RHI_COMMAND_BUFFER* const command_buffer, RHI_BUFFER* const vb,
	RHI_BUFFER* const ib);
void dx12_command_buffer_ray_trace(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const render_target, 
	const RHI_SBT_TABLE* const sbt);
void dx12_command_buffer_copy_texture(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const dest_texture, 
	const RHI_TEXTURE* const src_texture);
bool dx12_command_buffer_open(RHI_COMMAND_BUFFER* const command_buffer);
void dx12_command_buffer_close(RHI_COMMAND_BUFFER* const command_buffer);

#endif