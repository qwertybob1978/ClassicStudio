using System.Globalization;
using System.Text;

namespace ClassicMacIde.Core.Generation;

internal sealed class CodeWriter(string newLine)
{
    private readonly StringBuilder _text = new();

    public bool IsEmpty => _text.Length == 0;

    public CodeWriter Append(string text)
    {
        _text.Append(text);
        return this;
    }

    public CodeWriter Append(char character)
    {
        _text.Append(character);
        return this;
    }

    public CodeWriter Append(CodeWriter writer)
    {
        _text.Append(writer._text);
        return this;
    }

    public CodeWriter AppendLine(string text = "")
    {
        _text.Append(text).Append(newLine);
        return this;
    }

    public CodeWriter AppendIndentedLine(int spaces, string text)
    {
        _text.Append(' ', spaces);
        return AppendLine(text);
    }

    public CodeWriter AppendInvariant(FormattableString text) => Append(text.ToString(CultureInfo.InvariantCulture));

    public CodeWriter AppendInvariantLine(FormattableString text) => AppendLine(text.ToString(CultureInfo.InvariantCulture));

    public override string ToString() => _text.ToString();
}
