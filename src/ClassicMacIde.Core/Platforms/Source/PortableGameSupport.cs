using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>A module's integration with the shared portable game templates.</summary>
internal sealed record PortableGameSupport(
    string Backend, Func<string, bool> Offers, Action<Dictionary<string, string>, string> AddFiles,
    ClassicGameArt? Art = null)
{
    internal static SourceRetroPlatform? PlatformForBackend(string backend) =>
        SourceRetroPlatform.Registered.FirstOrDefault(platform => platform.PortableGame?.Backend == backend);
}

/// <summary>Art data and generated palette assets for the classic game pipeline.</summary>
internal sealed record ClassicGameArt(
    IReadOnlyList<ClassicMacRgbColor> LogicalColors,
    Action<IndexedBitmap, int> Reduce,
    Func<string, IndexedBitmap, int, IReadOnlyList<string>> Problems,
    string PaletteFile, string PaletteHeader, Func<string, string> ExportPalette);
