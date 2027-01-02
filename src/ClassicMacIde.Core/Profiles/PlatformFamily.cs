namespace ClassicMacIde.Core.Profiles;

/// <summary>
/// Platforms that share a machine family. The Commodore 64 Ultimate (<c>c64u</c>) is its own platform in the wizard and
/// the toolchain but a C64 for everything the VIC-II, the SID and the asset editors decide, so those code paths ask for
/// the base platform.
/// </summary>
public static class PlatformFamily
{
    /// <summary>The platform id of the Commodore 64, the base of its family.</summary>
    public const string C64Id = "c64";

    /// <summary>The platform id of the Commodore 64 Ultimate.</summary>
    public const string UltimateId = "c64u";

    /// <summary>The hardware profile ids of the Commodore 64 Ultimate.</summary>
    public const string UltimateU64 = "c64u-u64";
    public const string UltimateElite2 = "c64u-elite2";
    public const string UltimateStock = "c64u-stock";

    internal const string ArchimedesId = "archimedes";
    internal const string RiscPcId = "riscpc";

    /// <summary>The platform whose editors, palette, sound chip and game backend a platform uses (<c>c64u</c> uses <c>c64</c>).</summary>
    public static string Base(string platformId) => platformId switch
    {
        UltimateId => C64Id,
        RiscPcId => ArchimedesId,
        _ => platformId,
    };

    /// <summary>True for the Commodore 64 and the Commodore 64 Ultimate.</summary>
    public static bool IsCommodore64(string platformId) => Base(platformId) == C64Id;
}
