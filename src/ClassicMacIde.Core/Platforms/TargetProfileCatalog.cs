using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms;

/// <summary>
/// Every target profile of every platform module, so a project file can name its profile
/// without the loader knowing which platform it belongs to.
/// </summary>
public static class TargetProfileCatalog
{
    public static IReadOnlyList<TargetProfile> All { get; } =
        Array.AsReadOnly(MacTargetProfiles.All
            .Concat(FreeRTOSx86TargetProfiles.Hardware)
            .Concat(Source.SourceRetroPlatform.AllProfiles)
            // The desktops with their own platform module (MS-DOS Panels, Amiga Panels).
            .Concat(RetroPlatformCatalog.CreateDefault().All.OfType<IDesignerPlatform>()
                .SelectMany(platform => platform.TargetProfiles))
            .DistinctBy(profile => profile.Id)
            .ToArray());

    public static TargetProfile? Find(string id) =>
        All.FirstOrDefault(profile => profile.Id == id);
}
