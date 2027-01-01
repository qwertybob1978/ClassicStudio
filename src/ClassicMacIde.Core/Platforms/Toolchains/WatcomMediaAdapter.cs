using ClassicMacIde.Core.Ide;
using ClassicMacIde.Core.Platforms.Dos;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Toolchains;

internal static class WatcomMediaAdapter
{
    internal const string DefaultProgramName = "FRTOSGUI.EXE";
    internal const string ExtenderName = "DOS32A.EXE";

    internal static FloppyMedium DefaultMedium { get; } =
        new("DOS 1.44 MB FAT12", ".img", 1_474_560, "ibm.1440", 80, Drive: FloppyDriveType.ThreeAndHalfHd);

    private static FloppyMedium Medium720 { get; } = new("DOS 720 KB FAT12", ".img", 737_280, "ibm.720", 80);
    private static FloppyMedium Medium1200 { get; } =
        new("DOS 1.2 MB FAT12", ".img", 1_228_800, "ibm.1200", 80, Drive: FloppyDriveType.FiveAndQuarterHd);
    private static FloppyMedium Medium360 { get; } =
        new("DOS 360 KB FAT12", ".img", 368_640, "ibm.360", 40, Drive: FloppyDriveType.FiveAndQuarterDd);

    internal static IReadOnlyList<FloppyMedium> Choices { get; } =
        Array.AsReadOnly(new[] { DefaultMedium, Medium720, Medium1200, Medium360 });

    internal static IReadOnlyList<string> PcBuildCandidates { get; } =
        Array.AsReadOnly(new[] { RidgefallProject.ProgramName, DosTrackerProject.ProgramName, DefaultProgramName });

    internal static string? FindPcBuild(string buildDirectory, IReadOnlySet<string> existingFileNames) =>
        PcBuildCandidates.FirstOrDefault(existingFileNames.Contains) is { } name ? Path.Combine(buildDirectory, name) : null;

    internal static string? FindPanelsBuild(string buildDirectory, IReadOnlySet<string> existingFileNames) =>
        existingFileNames.Contains(DosPanelsMusic.ProgramName) ? Path.Combine(buildDirectory, DosPanelsMusic.ProgramName) : null;

    internal static long SongRoom(FloppyMedium medium, int programSize) => medium.Size - programSize - 48L * 1024;

    /// <summary>Packages the program and companion files supplied by the existing Ridgefall and song readers.</summary>
    internal static byte[] CreateImage(FloppyMedium medium, string compiledPath, byte[] program,
        IReadOnlyDictionary<string, byte[]> ridgefallData, IEnumerable<(string Name, byte[] Data)> songs, byte[]? extender)
    {
        if (program.Length == 0)
        {
            throw new InvalidDataException("The compiled file is empty.");
        }

        var compiled = Path.GetFileName(compiledPath);
        var name = PcBuildCandidates.Append(DosPanelsMusic.ProgramName)
            .FirstOrDefault(candidate => candidate.Equals(compiled, StringComparison.OrdinalIgnoreCase)) ?? DefaultProgramName;
        var files = new Dictionary<string, byte[]>(ridgefallData) { [name] = program };
        if (name == DosPanelsMusic.ProgramName && extender is not null)
        {
            files[ExtenderName] = extender;
        }
        foreach (var (songName, data) in songs)
        {
            files[songName] = data;
        }

        var geometry = medium == Medium360 ? Fat12Geometry.K360 :
            medium == Medium720 ? Fat12Geometry.K720 :
            medium == Medium1200 ? Fat12Geometry.K1200 : Fat12Geometry.K1440;
        return Fat12Floppy.Create("CLASSICSTUD", files, geometry);
    }
}
