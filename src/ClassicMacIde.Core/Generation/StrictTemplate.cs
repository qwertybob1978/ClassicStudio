using System.Text;

namespace ClassicMacIde.Core.Generation;

internal static class StrictTemplate
{
    private const string MarkerStart = "/*@";
    private const string MarkerEnd = "@*/";

    public static string Render(
        string templateName,
        string templateText,
        IReadOnlyDictionary<string, string> values)
    {
        var remaining = new HashSet<string>(values.Keys, StringComparer.Ordinal);
        var replacements = new Dictionary<string, string>(values, StringComparer.Ordinal);
        var output = new StringBuilder(templateText.Length);
        int position = 0;
        int marker;

        while ((marker = templateText.IndexOf(MarkerStart, position, StringComparison.Ordinal)) >= 0)
        {
            output.Append(templateText, position, marker - position);
            int nameStart = marker + MarkerStart.Length;
            int nameEnd = nameStart;
            while (nameEnd < templateText.Length && IsNameCharacter(templateText[nameEnd], nameEnd == nameStart))
                nameEnd++;

            if (nameEnd == nameStart || !templateText.AsSpan(nameEnd).StartsWith(MarkerEnd, StringComparison.Ordinal))
            {
                int commentEnd = templateText.IndexOf("*/", nameStart, StringComparison.Ordinal);
                int markerEnd = commentEnd < 0 ? templateText.Length : commentEnd + 2;
                throw new FormatException($"Template '{templateName}' contains malformed marker '{templateText[marker..markerEnd]}'.");
            }

            var name = templateText[nameStart..nameEnd];
            if (!replacements.TryGetValue(name, out var replacement))
                throw new FormatException($"Template '{templateName}' requires a value for marker '{name}'.");

            output.Append(replacement);
            remaining.Remove(name);
            position = nameEnd + MarkerEnd.Length;
        }

        if (remaining.Count != 0)
        {
            var names = string.Join(", ", remaining.Order(StringComparer.Ordinal));
            throw new FormatException($"Template '{templateName}' has no marker for supplied names: {names}.");
        }

        output.Append(templateText, position, templateText.Length - position);
        return output.ToString();
    }

    private static bool IsNameCharacter(char character, bool first) =>
        character is >= 'A' and <= 'Z' || (!first && character is >= '0' and <= '9' or '_');
}
