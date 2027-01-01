namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Optional editors and limits of the portable C asset exporters.</summary>
internal sealed record SourceAssetOptions(
    bool ByteSizedAssets = false,
    bool CompactGenerator = false,
    bool JoystickBindings = false,
    bool Meshes = false,
    bool Animation = false,
    bool HexMaps = false,
    (Assets.EntityScreen Value, string? Before)? EntityScreen = null,
    WorkshopInputOptions? WorkshopInput = null,
    (int Columns, int Rows)? FloodplainMapLimit = null)
{
    internal static SourceAssetOptions Default { get; } = new();
}

/// <summary>Controller bindings contributed when a workshop project is generated.</summary>
internal sealed record WorkshopInputOptions(bool ExtraFighterButtons, bool BindNonFighterController);
