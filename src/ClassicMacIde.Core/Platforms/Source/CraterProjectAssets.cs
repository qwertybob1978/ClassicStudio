using System.Text;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Data;

namespace ClassicMacIde.Core.Platforms.Source;

internal static class CraterProjectAssets
{
    public const string Id = "crater-duel";
    public const string EngineFile = "crater_engine.h";
    public const string LevelFile = "crater.cmlevel";
    public const string DataFile = "crater.cmdata";
    public const string ArtFile = "crater.cmsprites";

    public static void AddHeaders(Dictionary<string, string> files)
    {
        var data = DataSet.FromJson(files[DataFile]);
        var header = DataTableExporters.ToC(data);
        var shells = data.Tables.Single(table => table.Name == "duel_shells");
        var price = shells.ColumnIndex("price");
        if (shells.Rows.Count is < 2 or > 8 || price < 0 ||
            shells.Rows[0][price] != "0" || shells.Rows.Skip(1).Any(row => row[price] == "0"))
            throw new InvalidDataException("Use two to eight shells, with the free shell first.");
        if (data.Tables.Single(table => table.Name == "duel_crews").Rows.Count != 4 ||
            data.Tables.Any(table => (table.Name is "duel_rules" or "duel_keys" or "duel_colours" or "duel_effects") && table.Rows.Count != 1))
            throw new InvalidDataException("Use four crews and one row each for rules, keys, colours and effects.");
        files["crater_data.h"] = header;
        files["crater_landscape.h"] = LandscapeHeader(LevelDocument.FromJson(files[LevelFile]));
        files["crater_art.h"] = ArtHeader(SpriteDataset.FromJson(files[ArtFile]));
    }

    public static IReadOnlyList<string> Refresh(string project, string sourceFolder)
    {
        var source = Path.Combine(project, sourceFolder);
        if (!File.Exists(Path.Combine(source, EngineFile))) return [];
        var headers = Headers(project, sourceFolder).ToArray();
        foreach (var (header, content) in headers)
            File.WriteAllText(Path.Combine(source, header), LicenseHeader.Apply(header, content));
        return headers.Select(header => header.Key).ToArray();
    }

    public static IEnumerable<KeyValuePair<string, string>> Headers(string project, string sourceFolder)
    {
        var files = new[] { DataFile, LevelFile, ArtFile }.ToDictionary(name => name,
            name => File.ReadAllText(GameWorkspace.FindData(project, sourceFolder, name)
                ?? throw new InvalidDataException($"Crater Duel needs {name}.")));
        AddHeaders(files);
        return files.Where(pair => pair.Key.EndsWith(".h", StringComparison.Ordinal));
    }

    internal static string LandscapeHeader(LevelDocument level)
    {
        const int rows = 16;
        const int columns = 32;
        const int scale = 4;
        EditorAssetExport.RequireValid(level.Validate(checkReachability: false));
        if (level.Width != columns || level.Height != rows)
            throw new InvalidDataException("A Crater Duel landscape must be 32 columns by 16 rows.");

        var solid = level.Tiles.Where(tile => tile.Solid).Select(tile => tile.Value).ToHashSet();
        var heights = new List<int>(columns * scale);
        for (var x = 0; x < columns; ++x)
        {
            var altitude = 0;
            while (altitude < rows && solid.Contains(level.Cells[(rows - 1 - altitude) * columns + x]))
                ++altitude;
            if (Enumerable.Range(0, rows - altitude).Any(y => solid.Contains(level.Cells[y * columns + x])))
                throw new InvalidDataException($"Column {x + 1} has unsupported ground above an air gap.");
            heights.AddRange(Enumerable.Repeat(altitude * scale, scale));
        }

        var starts = level.Objects.Where(item => item.Start).OrderBy(item => item.X).ToArray();
        if (starts.Length != 4 || starts.Select(item => item.X).Distinct().Count() != 4 ||
            starts.Zip(starts.Skip(1)).Any(pair => pair.Second.X - pair.First.X < 2) ||
            starts.Any(item => heights[item.X * scale] >= (rows - 1) * scale ||
                               (rows - 1 - item.Y) * scale != heights[item.X * scale]))
            throw new InvalidDataException("Place four starts just above the ground with a column between each pair.");

        return "#define CRATER_COLUMNS 128\n" +
            $"static const unsigned short crater_spawns[4] = {{ {string.Join(", ", starts.Select(item => item.X * scale + 2))} }};\n" +
            $"static const unsigned char crater_survey[CRATER_COLUMNS] = {{\n    {string.Join(",\n    ", heights.Chunk(16).Select(row => string.Join(", ", row)))}\n}};\n";
    }

    private static string ArtHeader(SpriteDataset dataset)
    {
        string[] names = ["tank_ochre", "tank_teal", "tank_lilac", "tank_cream", "shell", "impact", "sky", "soil"];
        var output = new StringBuilder("#define CRATER_ART_COUNT 8\nstatic const unsigned char crater_art[8][64] = {\n");
        foreach (var name in names)
        {
            var sprite = dataset.Sprites.FirstOrDefault(sprite => sprite.Name == name);
            if (sprite is null || sprite.Width != 8 || sprite.Height != 8 || sprite.Frames.Count == 0)
                throw new InvalidDataException($"Crater Duel needs an 8 × 8 sprite named '{name}'.");
            var frame = sprite.Frames[0];
            var pixels = from y in Enumerable.Range(0, 8)
                         from x in Enumerable.Range(0, 8)
                         let value = frame.Get(x, y)
                         select value >= 16 ? 255 : (int)value;
            output.Append("    { ").AppendJoin(", ", pixels).Append(" },\n");
        }
        return output.Append("};\n").ToString();
    }
}
