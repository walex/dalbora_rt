#include "rhi_staging_buffer_map.hpp"
#include "rhi_staging_buffer.hpp"

RhiStagingBufferMap::RhiStagingBufferMap(RhiBuffer& buffer, size_t offset, size_t length)
	: m_buffer(buffer) {

	m_mapped = false;
	m_offset = 0;
	m_length = 0;
	m_data = nullptr;
	if (length == 0)
		return;
	if (buffer == nullptr)
		throw std::invalid_argument("Shared buffer copy source is null");
	if (offset >= buffer.get_length())
		throw std::out_of_range("Shared buffer copy offset exceeds buffer capacity");
	if (offset + length > buffer.get_length())
		throw std::out_of_range("Shared buffer copy range exceeds buffer capacity");
	m_data = static_cast<uint8_t*>(rhi_buffers_map_open(buffer, 0, length));
	m_offset = offset;
	m_length = length;
	m_mapped = true;
}

RhiStagingBufferMap::~RhiStagingBufferMap() {

	if (m_mapped == true) {
		rhi_buffers_map_close(m_buffer, m_offset, m_length);
	}
}

void RhiStagingBufferMap::copy(const uint8_t* data) {

	memcpy(this->get_data() + m_offset, data , m_length);
}