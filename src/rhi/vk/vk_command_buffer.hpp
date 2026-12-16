#ifndef __vk_command_buffer_hpp__
#define __vk_command_buffer_hpp__

#include "vk_rhi.hpp"

RHI_COMMAND_BUFFER* vk_command_buffer_create(const RHI_COMMAND_BUFFER_DESC* const desc);
void vk_command_buffer_draw_triangle_list(RHI_COMMAND_BUFFER* const command_buffer,	RHI_BUFFER* const vb,
	RHI_BUFFER* const ib);
void vk_command_buffer_ray_trace(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const render_target,
	const RHI_SBT_TABLE* const sbt);
void vk_command_buffer_copy_texture(RHI_COMMAND_BUFFER* const command_buffer, RHI_TEXTURE* const dest_texture,
	const RHI_TEXTURE* const src_texture);
bool vk_command_buffer_open(RHI_COMMAND_BUFFER* const command_buffer);
void vk_command_buffer_close(RHI_COMMAND_BUFFER* const command_buffer);
#endif