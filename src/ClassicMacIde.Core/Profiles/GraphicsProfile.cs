namespace ClassicMacIde.Core.Profiles;

/// <summary>How a platform's colors are defined.</summary>
public enum PaletteModel
{
    /// <summary>A fixed system palette (for example the C64's 16 colors).</summary>
    Fixed,

    /// <summary>A color lookup table with a limited number of entries chosen by the program.</summary>
    Clut,

    /// <summary>Direct RGB color.</summary>
    Rgb,
}

/// <summary>
/// What a platform's display can do. Asset editors (palette, sprite, tile, level, map)
/// take one of these and export data in the platform's native format.
/// </summary>
public sealed record GraphicsProfile(
    int Width,
    int Height,
    int ColorDepthBits,
    PaletteModel Palette,
    bool HardwareSprites = false,
    int? TileWidth = null,
    int? TileHeight = null);
