using ClassicMacIde.Core.Platforms.Toolchains;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>The FAT floppies of the DOS platforms.</summary>
internal static class DosMedia
{
    /// <param name="builtFile">The program in the build folder, given that folder and the project's program name.</param>
    internal static DiskSupport Create(Func<string, string, string> builtFile) => new(
        ProjectDiskImage.Dos, ".exe", static (medium, _, name, program) => Image(medium, name, program),
        "Start the `.exe` at the DOS prompt.")
    {
        Choices = [ProjectDiskImage.Dos, ProjectDiskImage.Dos720, ProjectDiskImage.Dos1200, ProjectDiskImage.Dos360],
        FindProgram = builtFile,
        CreateFromProgram = static (medium, path, _, program) => Image(medium, path, program),
    };

    /// <summary>The program with its data files, and for the DOS tracker as many of its song files as the disk has room for.</summary>
    private static byte[] Image(FloppyMedium medium, string compiledPath, byte[] program)
    {
        var compiled = Path.GetFileName(compiledPath);
        var room = (int)WatcomMediaAdapter.SongRoom(medium, program.Length);
        var ridgefall = RidgefallProject.DataFiles(compiledPath);
        var songs = new List<(string Name, byte[] Data)>();
        if (compiled.Equals(Sound.DosTrackerProject.ProgramName, StringComparison.OrdinalIgnoreCase))
        {
            songs.AddRange(Sound.DosTrackerProject.SongFilesBeside(compiledPath, room));
        }
        songs.AddRange(Sound.DosPanelsMusic.SongFilesBeside(compiledPath, room));

        // The DOS extender of a 32-bit (386) build of MS-DOS Panels.
        var extender = Path.Combine(Path.GetDirectoryName(compiledPath)!, WatcomMediaAdapter.ExtenderName);
        return WatcomMediaAdapter.CreateImage(medium, compiledPath, program, ridgefall, songs,
            File.Exists(extender) ? File.ReadAllBytes(extender) : null);
    }
}
