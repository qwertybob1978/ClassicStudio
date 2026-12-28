namespace ClassicMacIde.Core.Platforms.Toolchains;

/// <summary>
/// Words for the bash command lines that the IDE runs in WSL. File and folder names come from projects, which other
/// people can make, so every one of them goes through here: a name is data, never part of the command.
/// </summary>
internal static class WslShell
{
    /// <summary>One bash word with exactly this text, in single quotes.</summary>
    public static string Quote(string text) => "'" + text.Replace("'", "'\\''", StringComparison.Ordinal) + "'";

    /// <summary>One bash word with the WSL path of a Windows path.</summary>
    public static string Path(string windowsPath) => "\"$(wslpath " + Quote(windowsPath) + ")\"";
}
