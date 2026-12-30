using System.Collections.Concurrent;

namespace ClassicMacIde.Core.Generation;

/// <summary>Source templates that replace multiline starter literals in the Core assembly.</summary>
internal static class SourceTemplate
{
    // The former multiline literals used the checkout's line ending on every host.
    private const string CheckoutLineEnding = """


        """;

    private static readonly ConcurrentDictionary<string, string> Literals = new(StringComparer.Ordinal);

    public static string Read(string name) => Literals.GetOrAdd(name, static resource =>
    {
        var source = EmbeddedSource.ReadText(typeof(SourceTemplate).Assembly, "ClassicMacIde.SourceTemplates." + resource);
        // The resource has a final LF for source tools. A raw literal omitted the delimiter's line break.
        return source[..^1].ReplaceLineEndings(CheckoutLineEnding);
    });

    public static string Render(string name, IReadOnlyDictionary<string, string> values) =>
        StrictTemplate.Render(name, Read(name), values);
}
