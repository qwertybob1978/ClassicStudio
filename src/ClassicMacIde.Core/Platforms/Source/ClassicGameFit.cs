namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// Which game templates the small home computers offer; a platform module says its own. The lists were measured by building every
/// template with cc65 and Z88DK and adding up the program, its data and its stack (docs/platforms).
/// </summary>
internal static class ClassicGameFit
{
    public static bool Offers(string platformId, string templateId, string? profileId)
    {
        var game = PortableGameTemplate.BaseId(templateId);
        var graphics = PortableGameTemplate.IsGraphics(templateId);
        if (SourceRetroPlatform.Find(platformId)?.SmallComputer is { } computer) return computer.Fits(templateId, profileId);
        // HCM's picture library and Mars Conquest's world do not fit (or build for) either machine; HCM's text edition is
        // laid out for 40 columns and terminal art that was not adapted.
        if (game is PortableGameTemplate.HcmId or PortableGameTemplate.MarsId) return false;
        // The graphics edition of Lantern Reach passes the top of memory on the Spectrum.
        return !(graphics && game == FlightGameAssets.LanternId);
    }
}
