namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Optional editors and limits of the portable C asset exporters.</summary>
internal sealed record SourceAssetOptions(
    bool ByteSizedAssets = false,
    bool CompactGenerator = false,
    bool JoystickBindings = false,
    bool Meshes = false,
    bool Animation = false,
    bool HexMaps = false,
    (Assets.EntityScreen Value, string? Before)? EntityScreen = null)
{
    internal static SourceAssetOptions Default { get; } = new();
}
