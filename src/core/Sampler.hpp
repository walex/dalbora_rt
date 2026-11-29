
#ifndef __Sampler_h__
#define __Sampler_h__

#include "Common.hpp"

struct ALIGN_AS_BEGIN(16) _SamplerConfig
{
    uint depth;
    float2 jitter;
    float padding; // 16 bytes alignment
} ALIGN_AS_END;

class Sampler
{
};

#endif
