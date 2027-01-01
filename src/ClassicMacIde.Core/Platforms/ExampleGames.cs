using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms;

/// <summary>Example games: complete game workspaces generated from the game templates.</summary>
public static class ExampleGames
{
    public sealed record Example(string TemplateId, string Title);

    public static IReadOnlyList<Example> List { get; } =
    [
        new(PortableGameTemplate.PuzzleId, "Portable puzzle"),
        new(PortableGameTemplate.DepotId, PortableGameTemplate.Depot.DisplayName),
        new(PortableGameTemplate.TouchlineId, PortableGameTemplate.Touchline.DisplayName),
        new(PortableGameTemplate.HarborId, PortableGameTemplate.Harbor.DisplayName),
        new(PortableGameTemplate.WatershedId, PortableGameTemplate.Watershed.DisplayName),
        new(PortableGameTemplate.HcmId, PortableGameTemplate.Hcm.DisplayName),
        .. PortableGameTemplate.TableGames.Select(game => new Example(game.Id, game.DisplayName)),
        new(PortableGameTemplate.CryptDelveId, PortableGameTemplate.CryptDelve.DisplayName),
        new(PortableGameTemplate.PongDuelId, PortableGameTemplate.PongDuel.DisplayName),
        new(PortableGameTemplate.BellrootId, PortableGameTemplate.Bellroot.DisplayName),
        new(PortableGameTemplate.FloodplainId, PortableGameTemplate.Floodplain.DisplayName),
        new(PortableGameTemplate.KilnId + PortableGameTemplate.GraphicsSuffix, PortableGameTemplate.Kiln.DisplayName),
        new(PortableGameTemplate.GlassId + PortableGameTemplate.GraphicsSuffix, PortableGameTemplate.Glass.DisplayName),
    ];

    /// <summary>The examples a platform offers: every text game, plus the graphical variants whose backend exists.</summary>
    public static IReadOnlyList<Example> For(string platformId, string? profileId = null)
    {
        var platform = DesignerPlatforms.For(platformId);
        var profile = ProfileFor(platform, profileId);
        var graphics = PortableGameTemplate.GraphicsTemplatesFor(platformId, profile.Id)
            .Select(template => new Example(template.Id, template.DisplayName));
        var text = List.Where(example => !PortableGameTemplate.IsGraphics(example.TemplateId))
            .Where(example => (example.TemplateId is not (PortableGameTemplate.CryptDelveId or PortableGameTemplate.PongDuelId) &&
                              !WorkshopGameAssets.IsTextGame(example.TemplateId)) ||
            Source.DesignerModules.Find(platformId)?.ExampleGamesNeedBuildableHardware != true || platform.Versions.SelectMany(version => version.Hardware)
                .Any(hardware => hardware.Id == profile.Id && hardware.CanBuildAndRun));
        return [.. text, .. graphics];
    }

    /// <summary>The target profile the examples of a platform are created for.</summary>
    public static TargetProfile ProfileOf(string platformId) => ProfileFor(DesignerPlatforms.For(platformId));

    private static TargetProfile ProfileFor(IDesignerPlatform platform, string? profileId = null) =>
        platform.TargetProfiles.FirstOrDefault(item => item.Id == profileId) ??
        platform.TargetProfiles.FirstOrDefault(item => PortableGameTemplate.GraphicsAvailable(platform.Id, item.Id))
        ?? platform.TargetProfiles[0];

    /// <summary>Platforms that can create the example (those with a game backend).</summary>
    public static IReadOnlyList<string> PlatformIds { get; } = Source.SourceRetroPlatform.IncludeModuleEntries<string>(
        ["mac", "amiga", "atari-st", "archimedes", "riscpc"],
        Source.SourceRetroPlatform.RegisteredEntries(platform => platform.ExampleGamesListedBefore is { } before
            ? ((string Value, string? Before)?)(platform.Id, before) : null)
            .Concat(Source.DesignerModules.Listed(module => module.ExampleGamesListedBefore)),
        id => id);

    /// <summary>Creates the example as a workspace in <paramref name="directory"/> and returns the project file path.</summary>
    public static string Create(string platformId, string templateId, string directory, string? profileId = null)
    {
        var platform = DesignerPlatforms.For(platformId);
        var profile = ProfileFor(platform, profileId);
        var name = platformId + "-" + templateId;
        var file = Path.Combine(directory, name + ".cmideproj");
        return GameWorkspace.CreateProject(platform, templateId, profile, file);
    }
}
