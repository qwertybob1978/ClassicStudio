using System.Text.RegularExpressions;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>Selects named C source sections for the console editions of a portable game.</summary>
internal static partial class ConsoleGameSource
{
    private const string SectionMarker = "/* CMS_VARIANT ";
    private const string ResourcePrefix = "ClassicMacIde.ConsoleVariants.";

    public static string Render(string game, string platform, string file, string source)
    {
        if (!source.Contains(SectionMarker, StringComparison.Ordinal)) return source;

        var resource = ResourcePrefix + game + "." + platform + "." + file + ".inc";
        using var stream = typeof(ConsoleGameSource).Assembly.GetManifestResourceStream(resource);
        if (stream is null) return Sections().Replace(source, static section => section.Groups["body"].Value);

        using var reader = new StreamReader(stream);
        var sections = Sections().Matches(reader.ReadToEnd()).ToDictionary(
            section => section.Groups["name"].Value, section => section.Groups["body"].Value.ReplaceLineEndings("\n"),
            StringComparer.Ordinal);
        var result = Sections().Replace(source.ReplaceLineEndings("\n"), section =>
            sections.Remove(section.Groups["name"].Value, out var replacement) ? replacement : section.Groups["body"].Value);

        if (sections.Count != 0)
        {
            throw new InvalidOperationException($"Console variant '{resource}' names unknown source sections: {string.Join(", ", sections.Keys)}.");
        }

        return result;
    }

    [GeneratedRegex(@"^/\* CMS_VARIANT (?<name>[A-Z][A-Z_0-9]*) \*/\r?\n(?<body>.*?)^/\* CMS_END_VARIANT \*/(?:\r?\n|\z)",
        RegexOptions.Multiline | RegexOptions.Singleline | RegexOptions.CultureInvariant)]
    private static partial Regex Sections();
}
