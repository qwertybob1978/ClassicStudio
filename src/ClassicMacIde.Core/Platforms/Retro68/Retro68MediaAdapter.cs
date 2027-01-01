using ClassicMacIde.Core.Building;
using ClassicMacIde.Core.Ide;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Platforms.Retro68;

internal static class Retro68MediaAdapter
{
    internal static FloppyMedium DefaultMedium { get; } = new("Macintosh 800 KB", ".dsk", 819_200, "mac.800", 80);
    internal static FloppyMedium CompactMedium { get; } = new("Macintosh 400 KB", ".dsk", 409_600, "mac.400", 80, 1);
    internal static FloppyMedium SuperDriveMedium { get; } =
        new("Macintosh 1.44 MB (SuperDrive)", ".dsk", 1_474_560, "ibm.1440", 80, Drive: FloppyDriveType.ThreeAndHalfHd);

    internal static IReadOnlyList<FloppyMedium> Choices { get; } =
        Array.AsReadOnly(new[] { DefaultMedium, CompactMedium, SuperDriveMedium });

    internal static IReadOnlyList<string> BuildDirectories(string projectDirectory) =>
        [Path.Combine(projectDirectory, MacBuildCleaner.BuildDirectoryName), Path.Combine(projectDirectory, ".build")];

    internal static string? FindBuild(string projectDirectory, IReadOnlySet<string> existingPaths) =>
        BuildDirectories(projectDirectory)
            .Select(directory => Path.Combine(directory, MacBuildCommands.DefaultAppName + ".dsk"))
            .FirstOrDefault(existingPaths.Contains);

    internal static bool IsRawHfsImage(FloppyMedium medium, ReadOnlySpan<byte> data) =>
        data.Length == medium.Size && data.Length >= 1026 && data.Slice(1024, 2).SequenceEqual("BD"u8);

    internal static ProjectDiskImage CompactFloppy(ProjectDiskImage original) =>
        new(CompactMedium, HfsImageDeployer.CompactFloppy(original.Data, CompactMedium.Size), original.ProgramName);

    internal static (string MacBinaryPath, string ImageFileName, int SizeKb) PlanSuperDriveImage(
        string fullCompiledPath, FloppyMedium medium)
    {
        if (medium != SuperDriveMedium)
        {
            throw new ArgumentException("Select a Macintosh floppy format.", nameof(medium));
        }

        return (Path.ChangeExtension(fullCompiledPath, ".bin"), "Application.dsk", medium.Size / 1024);
    }

    // The caller supplies the *.bin file entries from build and .build in lookup order.
    internal static string? FindDeploymentBinary(IEnumerable<(string Path, DateTime LastWriteTimeUtc)> current,
        IEnumerable<(string Path, DateTime LastWriteTimeUtc)> legacy) =>
        LatestApplication(current) ?? LatestApplication(legacy);

    private static string? LatestApplication(IEnumerable<(string Path, DateTime LastWriteTimeUtc)> candidates) =>
        candidates.Where(file => !file.Path.EndsWith(".code.bin", StringComparison.OrdinalIgnoreCase) &&
                !file.Path.EndsWith(".rsrc.bin", StringComparison.OrdinalIgnoreCase))
            .OrderByDescending(file => file.LastWriteTimeUtc)
            .Select(file => file.Path)
            .FirstOrDefault();
}
