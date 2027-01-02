using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Assets;

public sealed record SpriteEditorFormat(string PlatformId, string Name, int Width, int Height, int Colors, RetroPalette Palette)
{
    public override string ToString() => Name;
}

public sealed record TileEditorFormat(
    string PlatformId, string Name, int TileWidth, int TileHeight, int Colors, int Columns, int Rows, RetroPalette Palette)
{
    public override string ToString() => Name;
}

/// <summary>An editable palette mode and the native binary format for that mode.</summary>
public sealed record PlatformPaletteMode(
    string? HardwareId,
    PaletteCapabilities Capabilities,
    string Extension,
    Func<IEnumerable<ClassicMacRgbColor>, byte[]> Encode,
    Func<byte[], IReadOnlyList<ClassicMacRgbColor>> Decode);
