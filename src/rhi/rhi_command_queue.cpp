#include "rhi_command_queue.hpp"
#include "rhi.hpp"

RhiCommandQueueBufferList::RhiCommandQueueBufferList() {
	
	this->reserve(8);
}

void RhiCommandQueueBufferList::add_command_buffer(RhiCommandBuffer& command_buffer) {

	this->push_back(command_buffer);
}

RhiCommandQueue::RhiCommandQueue(RHI_COMMAND_QUEUE* handle) : RhiImpl<RHI_COMMAND_QUEUE>(handle) {}

RhiCommandQueue::~RhiCommandQueue() {
	ASSERT_PTR(*this);
	this->wait_idle();
}

void RhiCommandQueue::exec(RhiCommandQueueExecuteCallback callback, bool waitable) {

	ASSERT_PTR(*this);

	rhi_command_queue_execute(*this, waitable, [&](
		RHI_VOID_PTR UNUSED_PARAM(native_command_queue_impl),
		std::vector<RHI_COMMAND_BUFFER*>* const command_buffer_list) {

			RhiCommandQueueBufferList list;
			callback(list);
			*command_buffer_list = std::move(list.get());
		});
}

void RhiCommandQueue::sync_exec(RhiCommandQueueExecuteCallback callback) {

	this->exec(callback, true);
}

void RhiCommandQueue::wait_idle() {
	ASSERT_PTR(*this);
	rhi_command_queue_wait_idle(static_cast<RHI_COMMAND_QUEUE*>(*this));
}