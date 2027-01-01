namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// Which game templates the small home computers offer; a platform module says its own. The lists were measured by building every
/// template with cc65 and Z88DK and adding up the program, its data and its stack (docs/platforms).
/// </summary>
internal static class ClassicGameFit
{
    public static bool Offers(string platformId, string templateId, string? profileId) =>
        SourceRetroPlatform.Find(platformId)?.SmallComputer?.Fits(templateId, profileId) == true;
}
