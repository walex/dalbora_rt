#ifndef __dx12_command_queue_hpp__
#define __dx12_command_queue_hpp__

#include "dx12_rhi.hpp"

RHI_COMMAND_QUEUE* dx12_command_queue_create(const RHI_COMMAND_QUEUE_DESC* const desc);
uint64_t dx12_command_queue_execute(RHI_COMMAND_QUEUE* const command_queue, const bool wait_completion, fptr_command_queue_on_execute callback);
uint64_t dx12_command_queue_wait_idle(const RHI_COMMAND_QUEUE* command_queue);
#endif