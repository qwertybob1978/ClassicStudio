using System.Globalization;
using System.Text;

namespace ClassicMacIde.Core.Generation;

internal sealed class CodeWriter(string newLine)
{
    private readonly StringBuilder _text = new();

    public CodeWriter Append(string text)
    {
        _text.Append(text);
        return this;
    }

    public CodeWriter AppendLine(string text = "")
    {
        _text.Append(text).Append(newLine);
        return this;
    }

    public CodeWriter AppendInvariant(FormattableString text) => Append(text.ToString(CultureInfo.InvariantCulture));

    public CodeWriter AppendInvariantLine(FormattableString text) => AppendLine(text.ToString(CultureInfo.InvariantCulture));

    public override string ToString() => _text.ToString();
}
