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
    /// <summary>The animation tables tick at 50 Hz (PAL) by default.</summary>
    public bool PalTicks { get; init; }

    /// <summary>The Options editor binds paddles, and the generated games read them.</summary>
    public bool Paddle { get; init; }

    /// <summary>The Track editor names the module in the header of a race track, so it gets the module's limits.</summary>
    public bool TrackTarget { get; init; }

    /// <summary>The hardware profiles the Mesh editor serves, when not every one of them.</summary>
    public Func<string?, bool>? MeshHardware { get; init; }

    /// <summary>The bytes of one row of a tile of the given width and bits per pixel.</summary>
    public Func<int, int, int>? TileRowBytes { get; init; }

    public bool HexGlyphMap { get; init; }

    public bool TextGameEditors { get; init; }

    /// <summary>Keeps the module's place in the platforms the Options editor warns about; null leaves it out.</summary>
    public string? PortabilityListedBefore { get; init; }

    public bool WideLevelPointers { get; init; }
    public bool FlightJoystick { get; init; }

    internal static SourceAssetOptions Default { get; } = new();
}

/// <summary>Controller bindings contributed when a workshop project is generated.</summary>
internal sealed record WorkshopInputOptions(bool ExtraFighterButtons, bool BindNonFighterController);
