using ClassicMacIde.Core.Data;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// Rewrites <c>src/&lt;stem&gt;_data.h</c> after a <c>&lt;stem&gt;.cmdata</c> was saved, for the games whose header is the
/// Data editor's plain table export.
/// </summary>
public static class PlainDataHeaders
{
    public static IReadOnlyList<string> Refresh(string project, string sourceFolder, IEnumerable<string> savedAssets)
    {
        var source = Path.Combine(project, sourceFolder);
        var written = new List<string>();
        foreach (var path in savedAssets.Where(path => path.EndsWith(".cmdata", StringComparison.OrdinalIgnoreCase)))
        {
            var stem = Path.GetFileNameWithoutExtension(path);
            var header = Path.Combine(source, stem + "_data.h");
            if (!File.Exists(header) || HasOwnExporter(source, stem)) continue;
            if (MacProjectSourceWriter.WriteIfChanged(header, DataTableExporters.ToC(DataSet.Load(path)))) written.Add(stem + "_data.h");
        }

        return written;
    }

    // These games put more than their tables into <stem>_data.h; their own exporters write it. The depot's levels have
    // an exporter of their own too.
    private static bool HasOwnExporter(string source, string stem) => stem.ToLowerInvariant() switch
    {
        "depot" => true,
        "mars" => File.Exists(Path.Combine(source, "mars_engine.h")),
        "ridge" => RidgefallProject.IsIn(source),
        _ => false,
    };
}
