namespace ClassicMacIde.Core.Platforms;

/// <summary>Configuration for a platform that runs a cartridge in a RetroArch core.</summary>
internal sealed record RetroArchCore(string PlatformId, string Id, string DisplayName, string CoreFile);
