#pragma once

#include "Common.h"

namespace KlakSpout {

// Texture format type enumeration
// Should match with Klak.Spout.Format (Format.cs)
enum class Format : int32_t
{
    Unknown, RGBA32, RGBA32_SRGB, BGRA32, BGRA32_SRGB, RGBAHalf, RGBAFloat, RHalf, RFloat, R8_UNORM, R8_SNORM
};

static inline Format ToFormat(DXGI_FORMAT format)
{
    switch (format)
    {
        case DXGI_FORMAT_R8G8B8A8_UNORM:      return Format::RGBA32;
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return Format::RGBA32_SRGB;
        case DXGI_FORMAT_B8G8R8A8_UNORM:      return Format::BGRA32;
        case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return Format::BGRA32_SRGB;
        case DXGI_FORMAT_R16G16B16A16_FLOAT:  return Format::RGBAHalf;
        case DXGI_FORMAT_R32G32B32A32_FLOAT:  return Format::RGBAFloat;
        case DXGI_FORMAT_R16_FLOAT:           return Format::RHalf;
        case DXGI_FORMAT_R32_FLOAT:           return Format::RFloat;
        case DXGI_FORMAT_R8_UNORM:            return Format::R8_UNORM;
        case DXGI_FORMAT_R8_SNORM:            return Format::R8_SNORM;
        default: return Format::Unknown;
    }
}

static inline DXGI_FORMAT FromFormat(Format format)
{
    switch (format)
    {
        case Format::RGBA32:      return DXGI_FORMAT_R8G8B8A8_UNORM;
        case Format::RGBA32_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        case Format::BGRA32:      return DXGI_FORMAT_B8G8R8A8_UNORM;
        case Format::BGRA32_SRGB: return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        case Format::RGBAHalf:    return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case Format::RGBAFloat:   return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case Format::RHalf:       return DXGI_FORMAT_R16_FLOAT;
        case Format::RFloat:      return DXGI_FORMAT_R32_FLOAT;
        case Format::R8_UNORM:    return DXGI_FORMAT_R8_UNORM;
        case Format::R8_SNORM:    return DXGI_FORMAT_R8_SNORM;
        default: return DXGI_FORMAT_UNKNOWN;
    }
}

} // namespace KlakSpout
