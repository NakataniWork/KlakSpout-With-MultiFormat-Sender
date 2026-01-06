using UnityEngine;
using UnityEngine.Experimental.Rendering;

namespace Klak.Spout {

// Texture format enumeration
// Should match with KlakSpout::Format (Receiver.h)
public enum Format : int
  { Unknown, RGBA32, RGBA32_SRGB, BGRA32, BGRA32_SRGB, RGBAHalf, RGBAFloat, RHalf, RFloat, R8_UNORM, R8_SNORM }

// Helper methods for Format enum
static class FormatUtil
{
    public static TextureFormat ToTextureFormat(this Format format)
    {
        switch (format)
        {
            case Format.RGBA32:
            case Format.RGBA32_SRGB:
                return TextureFormat.RGBA32;

            case Format.BGRA32:
            case Format.BGRA32_SRGB:
                return TextureFormat.BGRA32;

            case Format.RGBAHalf:
                return TextureFormat.RGBAHalf;

            case Format.RGBAFloat:
                return TextureFormat.RGBAFloat;

            case Format.RHalf:
                return TextureFormat.RHalf;

            case Format.RFloat:
                return TextureFormat.RFloat;

            case Format.R8_UNORM:
            case Format.R8_SNORM:
                return TextureFormat.R8;

            default:
                Debug.LogError("Unknown texture format");
                return TextureFormat.RGBA32;
        }
    }
    public static Format FromGraphicsFormat( this GraphicsFormat graphicsFormat )
    {
        switch ( graphicsFormat )
        {
            case GraphicsFormat.R8G8B8A8_UNorm:
                return Format.RGBA32;
            case GraphicsFormat.B8G8R8A8_UNorm:
                return Format.BGRA32;
            case GraphicsFormat.R8G8B8A8_SRGB:
                return Format.RGBA32_SRGB;
            case GraphicsFormat.B8G8R8A8_SRGB:
                return Format.BGRA32_SRGB;
            case GraphicsFormat.R16G16B16A16_SFloat:
                return Format.RGBAHalf;
            case GraphicsFormat.R32G32B32A32_SFloat:
                return Format.RGBAFloat;
            case GraphicsFormat.R16_SFloat:
                return Format.RHalf;
            case GraphicsFormat.R32_SFloat:
                return Format.RFloat;
            case GraphicsFormat.R8_UNorm:
                return Format.R8_UNORM;
            case GraphicsFormat.R8_SNorm:
                return Format.R8_SNORM;

            default:
                Debug.LogError( "Unknown graphics format" );
                return Format.Unknown;
        }
    }
    public static bool IsSRGB(this Format format)
    {
        return format == Format.RGBA32_SRGB || format == Format.BGRA32_SRGB;
    }
}

} // namespace Klak.Spout
