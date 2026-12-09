#ifndef __rhi_memory_pool_hpp__
#define __rhi_memory_pool_hpp__	

#include "rhi_impl.hpp"

class RhiMemoryPool {
public:
	virtual uint64_t malloc(const size_t size, const size_t alignment) = 0;
};

class RhiGPUMemoryPool {

};

class RhiCPUMemoryPool {

};

#endif // __rhi_memory_pool_hpp__