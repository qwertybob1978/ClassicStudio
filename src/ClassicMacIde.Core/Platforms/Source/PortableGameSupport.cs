using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>A module's integration with the shared portable game templates.</summary>
internal sealed record PortableGameSupport(
    string Backend, Func<string, bool> Offers, Action<Dictionary<string, string>, string> AddFiles,
    ClassicGameArt? Art = null, bool ReducedRace = false)
{
    internal static SourceRetroPlatform? PlatformForBackend(string backend, string? hardwareId)
    {
        SourceRetroPlatform? firstMatch = null;
        foreach (var platform in SourceRetroPlatform.Registered)
        {
            if (platform.PortableGame?.Backend == backend)
            {
                if (hardwareId is not null && platform.TargetProfiles.Any(profile => profile.Id == hardwareId))
                {
                    return platform;
                }

                firstMatch ??= platform;
            }
        }

        return firstMatch;
    }
}

/// <summary>
/// Art data and generated palette assets for the classic game pipeline. A machine with fixed colours has no palette asset.
/// </summary>
internal sealed record ClassicGameArt(
    ClassicGamePalette DefaultPalette,
    string? PaletteFile = null,
    string? PaletteHeader = null,
    Func<string, string>? ExportPalette = null,
    Func<string, ClassicGamePalette>? ReadWorkspacePalette = null,
    string PaletteEditor = EditorIds.Palette,
    bool ValidateWorkshop = true,
    bool ValidateSprites = true,
    bool ConvertsArt = true)
{
    internal ClassicGamePalette PaletteForWorkspace(Func<string, string?> readAsset) =>
        ReadWorkspacePalette is { } read
            ? read(readAsset(PaletteFile!) ?? throw new InvalidDataException($"Missing {PaletteFile}."))
            : DefaultPalette;
}

/// <summary>Logical colours and the conversion and validation that use them.</summary>
internal sealed record ClassicGamePalette(
    IReadOnlyList<ClassicMacRgbColor> Colors,
    Action<IndexedBitmap, int> Reduce,
    Func<string, IndexedBitmap, int, IReadOnlyList<string>> Problems);
