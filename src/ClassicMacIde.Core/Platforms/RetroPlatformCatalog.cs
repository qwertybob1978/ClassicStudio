namespace ClassicMacIde.Core.Platforms;

/// <summary>The registry of platform modules.</summary>
public sealed class RetroPlatformCatalog
{
    internal static RetroPlatformCatalog BuiltIn { get; } = CreateDefault();

    /// <summary>Gets the built-in modules in wizard order.</summary>
    public static IReadOnlyList<IRetroPlatform> BuiltInPlatforms => BuiltIn.All;

    private readonly List<IRetroPlatform> _platforms = [];
    private readonly Dictionary<IRetroPlatform, (int Shell, int Profiles)> _positions = [];

    internal IEnumerable<IRetroPlatform> InShellOrder => InOrder(static positions => positions.Shell);

    internal IEnumerable<Source.SourceRetroPlatform> InSourceProfileOrder =>
        InOrder(static positions => positions.Profiles).OfType<Source.SourceRetroPlatform>();

    private IEnumerable<IRetroPlatform> InOrder(Func<(int Shell, int Profiles), int> position) => _platforms
        .Select((platform, index) => (Platform: platform, Position: position(_positions.GetValueOrDefault(platform, (index, index)))))
        .OrderBy(item => item.Position).Select(item => item.Platform);

    /// <summary>Gets the registered platforms in registration order.</summary>
    public IReadOnlyList<IRetroPlatform> All => _platforms;

    /// <summary>Creates the catalog with the built-in platform modules.</summary>
    public static RetroPlatformCatalog CreateDefault()
    {
        var catalog = new RetroPlatformCatalog();
        catalog.Register(new MacRetroPlatform());
        catalog.Register(new Dos.DosRetroPlatform());
        catalog.Register(new Dos.DosDesktopRetroPlatform());
        // Source profiles list Amiga after Apple II and before CP/M.
        catalog.Register(Source.SourceRetroPlatform.CreateAmiga(), sourceProfileOffset: 5);
        catalog.Register(new AmigaPanelsPlatform());
        catalog.Register(Source.SourceRetroPlatform.CreateCommodore64());
        catalog.Register(Source.SourceRetroPlatform.CreateCommodore64Ultimate());
        catalog.Register(Source.SourceRetroPlatform.CreateAppleII());
        catalog.Register(Source.SourceRetroPlatform.CreateCpmZ80());
        catalog.Register(Source.ClassicComputers.CreateAtari8());
        catalog.Register(Source.ClassicComputers.CreateSpectrum());
        catalog.Register(Source.ClassicComputers.CreateVic20());
        catalog.Register(Source.AtariSt.CreatePlatform());
        catalog.Register(Source.AcornComputers.CreateArchimedes());
        catalog.Register(Source.AcornComputers.CreateRiscPc());
        catalog.Register(Source.Msx.Create());
        catalog.Register(Source.Nes.Create());
        // Preserve the established shell and profile sequences as well as wizard order.
        catalog.Register(Source.MegaDrive.Create(), sourceProfileOffset: 5, shellOffset: 4);
        catalog.Register(Source.GameBoy.Create(), shellOffset: 1);
        catalog.Register(Source.Sega.CreateMasterSystem(), shellOffset: -2);
        catalog.Register(Source.Sega.CreateGameGear(), shellOffset: -2);
        catalog.Register(Source.Lynx.Create(), shellOffset: -1);

        foreach (var machine in Source.RetroMachines.All)
        {
            catalog.Register(Source.RetroMachines.Create(machine));
        }
        return catalog;
    }

    private void Register(IRetroPlatform platform, int sourceProfileOffset = 0, int shellOffset = 0)
    {
        var index = _platforms.Count;
        Register(platform);
        _positions.Add(platform, (index + shellOffset, index + sourceProfileOffset));
    }

    /// <summary>Adds a platform module; the ID must be unique.</summary>
    public void Register(IRetroPlatform platform)
    {
        ArgumentNullException.ThrowIfNull(platform);
        if (_platforms.Any(existing => existing.Id == platform.Id))
        {
            throw new ArgumentException($"A platform with ID '{platform.Id}' is already registered.", nameof(platform));
        }

        if (platform.Versions.Count == 0 || platform.Versions.Any(version => version.Hardware.Count == 0))
        {
            throw new ArgumentException($"Platform '{platform.Id}' needs versions that each list hardware.", nameof(platform));
        }

        _platforms.Add(platform);
    }

    /// <summary>Finds a platform by its stored ID, or returns null for an unregistered ID.</summary>
    public IRetroPlatform? Find(string? id) => _platforms.FirstOrDefault(platform => platform.Id == id);

    /// <summary>Finds a built-in platform for a stored project or asset ID.</summary>
    public static IRetroPlatform? FindBuiltIn(string? id) => BuiltIn.Find(id);

    /// <summary>Returns a platform by ID or throws.</summary>
    public IRetroPlatform Get(string id) =>
        Find(id) ??
        throw new ArgumentException($"Unknown platform '{id}'.", nameof(id));
}
