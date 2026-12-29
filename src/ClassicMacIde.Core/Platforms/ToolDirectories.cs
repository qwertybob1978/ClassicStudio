using ClassicMacIde.Core.Ide;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.Core.Platforms;

/// <summary>Where a resolved tool directory came from.</summary>
public enum ToolDirectorySource
{
    /// <summary>Nothing was configured and nothing was found.</summary>
    None,

    /// <summary>The per-user Tools &gt; Options setting.</summary>
    Setting,

    /// <summary>The environment variable of the tool (for example <c>CC65_HOME</c>).</summary>
    Environment,

    /// <summary>An auto-detected default location (<c>.local-tools</c>, Program Files, ...).</summary>
    Default,
}

/// <summary>What a tool directory holds, and therefore how it is validated.</summary>
public enum ToolDirectoryKind
{
    /// <summary>A Windows folder; valid when it exists and holds the marker file.</summary>
    Folder,

    /// <summary>A path or name that lives inside WSL; it is not checked from Windows.</summary>
    WslText,

    /// <summary>A name an emulator takes (for example an openMSX machine); not a path, and not checked.</summary>
    Text,
}

/// <summary>
/// One third-party tool or asset root (Tools &gt; Options &gt; Tool directories).
/// <see cref="ToEnvironmentValue"/> turns the chosen folder into what the existing locators read from
/// <see cref="EnvironmentVariable"/> (a folder for <c>CC65_HOME</c>, an executable for <c>DOSBOX_X</c>).
/// </summary>
public sealed record ToolDirectoryDefinition(
    string Id,
    string Label,
    string Group,
    string Hint,
    string? EnvironmentVariable,
    ToolDirectoryKind Kind,
    Func<string, bool> IsValid,
    Func<string, string> ToEnvironmentValue,
    Func<string, string> FromEnvironmentValue,
    Func<string?, IEnumerable<string>> DefaultCandidates);

/// <summary>The outcome of resolving one tool directory.</summary>
public sealed record ToolDirectoryResolution(
    ToolDirectoryDefinition Definition,
    string? Path,
    ToolDirectorySource Source,
    bool IsValid);

/// <summary>
/// Resolves tool directories. The order is the per-user setting, then the tool's environment variable, then an
/// auto-detected default. A setting that points nowhere is still reported (invalid) so the options page can show it.
/// </summary>
public sealed class ToolDirectoryResolver
{
    private readonly IReadOnlyDictionary<string, string> _settings;
    private readonly Func<string, string?> _environment;
    private readonly string? _repositoryRoot;

    public ToolDirectoryResolver(
        IReadOnlyDictionary<string, string>? settings,
        Func<string, string?>? environment = null,
        string? repositoryRoot = null)
    {
        _settings = settings ?? new Dictionary<string, string>();
        _environment = environment ?? System.Environment.GetEnvironmentVariable;
        _repositoryRoot = repositoryRoot;
    }

    public ToolDirectoryResolution Resolve(ToolDirectoryDefinition definition)
    {
        if (_settings.TryGetValue(definition.Id, out var configured) && !string.IsNullOrWhiteSpace(configured))
        {
            return new(definition, configured.Trim(), ToolDirectorySource.Setting, IsValid(definition, configured.Trim()));
        }

        if (definition.EnvironmentVariable is { } variable && _environment(variable) is { Length: > 0 } fromEnvironment)
        {
            var directory = definition.FromEnvironmentValue(fromEnvironment);
            return new(definition, directory, ToolDirectorySource.Environment, IsValid(definition, directory));
        }

        foreach (var candidate in definition.DefaultCandidates(_repositoryRoot))
        {
            if (!string.IsNullOrWhiteSpace(candidate) &&
                (definition.Kind != ToolDirectoryKind.Folder || definition.IsValid(candidate)))
            {
                return new(definition, candidate, ToolDirectorySource.Default, IsValid(definition, candidate));
            }
        }

        return new(definition, null, ToolDirectorySource.None, false);
    }

    public ToolDirectoryResolution Resolve(string id) =>
        Resolve(ToolDirectoryCatalog.Find(id) ?? throw new ArgumentException($"Unknown tool directory '{id}'.", nameof(id)));

    public IReadOnlyList<ToolDirectoryResolution> ResolveAll() => ToolDirectoryCatalog.All.Select(Resolve).ToList();

    /// <summary>
    /// An environment lookup for the existing locators: a configured setting wins over the real environment variable,
    /// and the value is shaped as the locator expects (a folder or an executable path). An invalid setting is skipped.
    /// </summary>
    public string? Environment(string name)
    {
        if (ToolDirectoryCatalog.FindByVariable(name) is { } definition &&
            _settings.TryGetValue(definition.Id, out var configured) && !string.IsNullOrWhiteSpace(configured) &&
            IsValid(definition, configured.Trim()))
        {
            // An invalid setting is shown as such in the options page, but does not hide a working environment variable.
            return definition.ToEnvironmentValue(configured.Trim());
        }

        return _environment(name);
    }

    private static bool IsValid(ToolDirectoryDefinition definition, string path) =>
        definition.Kind != ToolDirectoryKind.Folder ? !string.IsNullOrWhiteSpace(path) : definition.IsValid(path);
}

/// <summary>
/// The IDE-wide tool directories: settings (loaded from the per-user settings file, or pushed by the options page)
/// and the shared lookup the toolchain and emulator locators use when no explicit lookup is passed.
/// </summary>
public static class ToolDirectories
{
    private static readonly object Gate = new();
    private static IReadOnlyDictionary<string, string>? _settings;

    /// <summary>Replaces the active settings (the options page and tests call this).</summary>
    public static void Configure(IReadOnlyDictionary<string, string>? settings)
    {
        lock (Gate)
        {
            _settings = settings ?? new Dictionary<string, string>();
        }
    }

    /// <summary>The active tool directory settings; loaded once from the per-user settings file when not configured.</summary>
    public static IReadOnlyDictionary<string, string> Settings
    {
        get
        {
            lock (Gate)
            {
                _settings ??= LoadFromDisk();
                return _settings;
            }
        }
    }

    public static ToolDirectoryResolver CreateResolver(string? repositoryRoot = null, Func<string, string?>? environment = null) =>
        new(Settings, environment, repositoryRoot);

    /// <summary>Drop-in replacement for <c>Environment.GetEnvironmentVariable</c> that honours the settings first.</summary>
    public static string? Environment(string name) => CreateResolver().Environment(name);

    /// <summary>The Linux path of the Retro68 toolchain inside WSL (setting, RETRO68_TOOLCHAIN, then the default).</summary>
    public static string Retro68Toolchain => CreateResolver().Resolve("retro68").Path ?? "$HOME/retro68-build/toolchain";

    /// <summary>The WSL distribution that holds Retro68.</summary>
    public static string WslDistribution => CreateResolver().Resolve("wsl-distro").Path ?? "Ubuntu";

    /// <summary>
    /// Environment variables the Macintosh PowerShell scripts read (MINIVMAC_DIR, BASILISK_DIR, MAC_IMAGES_DIR),
    /// for the tools that have a configured folder; the scripts fall back to the workspace folders otherwise.
    /// </summary>
    public static IReadOnlyDictionary<string, string> MacScriptEnvironment()
    {
        var result = new Dictionary<string, string>();
        foreach (var id in new[] { "minivmac", "basilisk", "mac-roms" })
        {
            var resolution = CreateResolver().Resolve(id);
            if (resolution is { Path: { } path, Source: ToolDirectorySource.Setting or ToolDirectorySource.Environment } &&
                resolution.Definition.EnvironmentVariable is { } variable)
            {
                result[variable] = path;
            }
        }

        return result;
    }

    private static IReadOnlyDictionary<string, string> LoadFromDisk()
    {
        try
        {
            return new ClassicMacIdeSettingsStore(ClassicMacIdeSettingsStore.DefaultPath()).Load().ToolPaths;
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException or InvalidOperationException)
        {
            return new Dictionary<string, string>();
        }
    }
}
