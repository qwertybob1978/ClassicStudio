namespace ClassicMacIde.Core.Platforms.Toolchains;

internal static class AtariStMediaAdapter
{
    public static readonly FloppyMedium Medium = new("Atari ST 720 KB DS/DD", ".st", AtariStDisk.Size, "atarist.720", 80);
    public static readonly FloppyMedium Msa = new("Atari ST MSA image (720 KB disk)", ".msa", AtariStDisk.Size, "atarist.720", 80);

    public static IReadOnlyList<FloppyMedium> Choices => [Medium, Msa];

    /// <summary>Expects song files in the order supplied by the song collector.</summary>
    public static byte[] CreateFloppy(string programName, byte[] program, bool gem, FloppyMedium medium,
        IEnumerable<(string Name, byte[] Data)> songs)
    {
        var name = SourceBuildPlan.ProgramNameFor(programName).ToUpperInvariant();
        var image = AtariStDisk.Create(name[..Math.Min(name.Length, 8)], program, autoStart: !gem, songs);
        return medium == Msa ? AtariStDisk.ToMsa(image) : image;
    }
}
