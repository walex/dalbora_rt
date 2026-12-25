#ifndef __rhi_staging_buffer_map_hpp__
#define __rhi_staging_buffer_map_hpp__

#include "rhi_impl.hpp"

class RhiBuffer;
class RhiStagingBufferMap {

public:
	IMPLEMENT_MOVABLE_CLASS(RhiStagingBufferMap);

	RhiStagingBufferMap() = default;
	RhiStagingBufferMap(RhiBuffer& buffer, size_t offset, size_t length);
	virtual ~RhiStagingBufferMap();
	size_t get_offset() const { return m_offset; }
	size_t get_length() const { return m_length; }
	uint8_t* get_data() const { return m_data; }
	void copy(const uint8_t* data);
private:
	size_t m_offset;
	size_t m_length;
	uint8_t* m_data;
	RhiBuffer& m_buffer;
	bool m_mapped = false;
};

#endif