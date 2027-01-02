namespace ClassicMacIde.Core.Platforms;

/// <summary>The palette modes the Palette editor offers for a platform.</summary>
public interface IPaletteModeChoices
{
    IReadOnlyList<string> PaletteModeIds { get; }

    /// <summary>Gets the position of the mode selected at first.</summary>
    int DefaultPaletteMode => 0;
}

/// <summary>A platform that says how its exported files are run.</summary>
public interface IExportInstructions
{
    string ExportInstructions { get; }
}

/// <summary>
/// The platform whose projects are System 7 applications built with Retro68: the IDE shows their forms, menu bar and
/// guest tests, and their data is big endian.
/// </summary>
public interface IMacShell
{
}
