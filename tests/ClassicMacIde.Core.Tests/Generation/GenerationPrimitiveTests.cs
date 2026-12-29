using System.Globalization;
using System.Text;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Tests.Generation;

public sealed class GenerationPrimitiveTests
{
    [Fact]
    public void TemplatePreservesMixedLineEndingsAndTreatsValuesAsOpaque()
    {
        var values = new Dictionary<string, string>(StringComparer.Ordinal)
        {
            ["VALUE_1"] = "/*@EMPTY@*/\r\n",
            ["EMPTY"] = ""
        };

        Assert.Equal("a\r\n/*@EMPTY@*/\r\n\nb/*@EMPTY@*/\r\n\rc",
            StrictTemplate.Render("fixture.c", "a\r\n/*@VALUE_1@*/\nb/*@VALUE_1@*/\r/*@EMPTY@*/c", values));
    }

    [Fact]
    public void TemplateRequiresAnOrdinalMatchEvenWithACaseInsensitiveDictionary()
    {
        var values = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase) { ["value"] = "x" };

        var error = Assert.Throws<FormatException>(() => StrictTemplate.Render("fixture.c", "/*@VALUE@*/", values));
        Assert.Contains("fixture.c", error.Message, StringComparison.Ordinal);
        Assert.Contains("VALUE", error.Message, StringComparison.Ordinal);
    }

    [Fact]
    public void TemplateRejectsUnusedValues()
    {
        var values = new Dictionary<string, string>(StringComparer.Ordinal) { ["EXTRA"] = "x" };

        var error = Assert.Throws<FormatException>(() => StrictTemplate.Render("fixture.c", "literal", values));
        Assert.Contains("fixture.c", error.Message, StringComparison.Ordinal);
        Assert.Contains("EXTRA", error.Message, StringComparison.Ordinal);
    }

    [Theory]
    [InlineData("/*@@*/")]
    [InlineData("/*@value@*/")]
    [InlineData("/*@_NAME@*/")]
    [InlineData("/*@1NAME@*/")]
    [InlineData("/*@BAD-NAME@*/")]
    [InlineData("/*@VALUE")]
    [InlineData("/*@VALUE*/")]
    public void TemplateRejectsMalformedMarkers(string marker)
    {
        var values = new Dictionary<string, string>(StringComparer.Ordinal);

        var error = Assert.Throws<FormatException>(() => StrictTemplate.Render("fixture.c", marker, values));
        Assert.Contains("fixture.c", error.Message, StringComparison.Ordinal);
        Assert.Contains(marker, error.Message, StringComparison.Ordinal);
    }

    [Fact]
    public void CodeWriterPreservesLiteralTextAndFormatsInvariantly()
    {
        var originalCulture = CultureInfo.CurrentCulture;
        try
        {
            CultureInfo.CurrentCulture = CultureInfo.GetCultureInfo("fr-FR");
            const double Number = 1.5;
            var writer = new CodeWriter("\r\n");

            writer.Append(string.Format(CultureInfo.CurrentCulture, "{0}", Number))
                .AppendLine("\nraw\r")
                .AppendInvariant($"{Number}")
                .AppendInvariantLine($" {Number:F2}")
                .AppendLine();

            Assert.Equal("1,5\nraw\r\r\n1.5 1.50\r\n\r\n", writer.ToString());
        }
        finally
        {
            CultureInfo.CurrentCulture = originalCulture;
        }
    }

    [Fact]
    public void ResourceStreamPreservesBytesAndLeavesDecodingToCaller()
    {
        using var source = EmbeddedSource.Open(typeof(GenerationPrimitiveTests).Assembly, "Generation.fixture.txt");
        using var copy = new MemoryStream();
        source.CopyTo(copy);
        var bytes = copy.ToArray();

        Assert.Equal(new byte[] { 0xEF, 0xBB, 0xBF, 0xC3, 0xA9, 0x0D, 0x0A, 0x78, 0x0A }, bytes);
        Assert.Equal("\uFEFF\u00E9\r\nx\n", Encoding.UTF8.GetString(bytes));
    }

    [Fact]
    public void MissingResourceReportsItsLogicalName()
    {
        var error = Assert.Throws<InvalidOperationException>(
            () => EmbeddedSource.Open(typeof(GenerationPrimitiveTests).Assembly, "missing.c"));
        Assert.Contains("missing.c", error.Message, StringComparison.Ordinal);
    }
}
