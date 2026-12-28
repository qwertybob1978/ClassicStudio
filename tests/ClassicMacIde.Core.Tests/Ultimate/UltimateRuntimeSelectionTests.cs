using ClassicMacIde.Core.Platforms.Source;

namespace ClassicMacIde.Core.Tests.Ultimate;

/// <summary>Which Ultimate runtime modules a program links.</summary>
public class UltimateRuntimeSelectionTests
{
    [Fact]
    public void AnIncludeForTheDualScreenOnlyLinksNothing()
    {
        const string graphics = "#ifdef DUAL_SCREEN\n#include \"dualscreen.h\"\n#ifdef __C128__\n#endif\n#include \"u64_reu.h\"\n#endif\n#include <c64.h>\n";

        Assert.Equal(["retro_gfx_c64.c"], Select(graphics));
    }

    [Fact]
    public void AnIncludeOutsideThatPartStillLinksTheModule()
    {
        const string program = "#ifdef DUAL_SCREEN\nint dual;\n#else\n#include \"u64_reu.h\"\n#endif\n";

        Assert.Equal(["retro_gfx_c64.c", "u64_reu.c"], Select(program));
    }

    private static IReadOnlyList<string> Select(string text) =>
        UltimateRuntime.SelectSources(["retro_gfx_c64.c", "u64_reu.c", "u64_turbo.c"], path => path == "retro_gfx_c64.c" ? text : "");
}
