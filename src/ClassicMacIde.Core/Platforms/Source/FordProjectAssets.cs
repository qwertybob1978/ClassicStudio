using System.Text;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Data;

namespace ClassicMacIde.Core.Platforms.Source;

internal static class FordProjectAssets
{
    public const string Id = "ford-and-ridge";
    public const string EngineFile = "ford_engine.h";
    public const string DataFile = "ford.cmdata";
    public const string ArtFile = "ford_hex.cmsprites";

    public static readonly string[] Maps = ["ford_willow.cmhex", "ford_lantern.cmhex", "ford_slate.cmhex"];

    public static bool Offers(string platform, string? profile) => SourceRetroPlatform.Find(platform)?.HasTacticsGames(profile) == true;

    public static void AddHeaders(Dictionary<string, string> files, string platform)
    {
        var data = DataSet.FromJson(files[DataFile]);
        files["ford_data.h"] = DataTableExporters.ToC(data);
        var terrainRules = RequireTable(data, "ford_terrain_rules", "block", "colour");
        var unitRules = RequireTable(data, "ford_unit_rules", "range");
        if (files.TryGetValue(ArtFile, out var art))
        {
            if (terrainRules.Rows.Count > 7)
                throw new InvalidDataException("The C64 tile renderer supports seven terrain colours.");
            files["ford_art.h"] = OutlineHeader(SpriteDataset.FromJson(art));
        }
        var scenarios = Maps.Select(name => HexMap.FromJson(files[name])).ToArray();
        var catalog = new StringBuilder("#define FORD_SCENARIOS 3\n");
        var definition = new StringBuilder("static const FordMap ford_maps[FORD_SCENARIOS] = {\n");
        var view = new StringBuilder("static const FordView ford_views[FORD_SCENARIOS] = {\n");
        for (var index = 0; index < scenarios.Length; index++)
        {
            var map = scenarios[index];
            Validate(map, terrainRules.Rows.Count, unitRules.Rows.Count);
            var scenario = map.Scenarios[0];
            var name = map.Name;
            var tag = name.ToUpperInvariant();
            var objective = scenario.Objectives[0];
            var cell = map.Index(objective.Col, objective.Row);
            var header = Path.GetFileNameWithoutExtension(Maps[index]) + "_map.h";
            var approach = from unitClass in Enumerable.Range(0, map.UnitClasses.Count)
                           from location in Enumerable.Range(0, map.Columns * map.Rows)
                           let start = new Cell(location % map.Columns, location / map.Columns)
                           let goal = new Cell(objective.Col, objective.Row)
                           select Math.Min(HexPathfinder.FindPath(map, unitClass, start, goal)?.Cost ?? 6000, 6000);
            files[header] = HexMapExporters.ToC(map, platform, includeAnnotations: false) +
                $"static const unsigned short {name}_approach[] = {{\n" +
                string.Join(",\n", approach.Chunk(map.Columns).Select(row => "    " + string.Join(", ", row))) +
                "\n};\n";
            catalog.AppendLine($"#include \"{header}\"");
            definition.AppendLine($"    {{ {tag}_COLUMNS, {tag}_ROWS, {tag}_TERRAINS, {tag}_CLASSES, {tag}_S0_UNITS, {cell},");
            definition.AppendLine($"      {tag}_S0_TURNS, {tag}_RULE_ZOC, {name}_terrain, {name}_cost, {name}_defence,");
            definition.AppendLine($"      {name}_unit_types, {name}_s0_units, ford_range, ford_obstacle, {name}_approach }},");
            view.AppendLine($"    {{ {DataTableExporters.Quote(scenario.Name)},");
            view.AppendLine($"      {DataTableExporters.Quote(string.Concat(map.Terrain.Select(t => t.Glyph)))},");
            view.AppendLine($"      {DataTableExporters.Quote(string.Concat(map.UnitTypes.Select(u => u.Glyph)))},");
            view.AppendLine($"      {{ {string.Join(", ", map.Sides.Select(DataTableExporters.Quote))} }} }},");
        }

        catalog.AppendLine($"static const unsigned char ford_range[] = {{ {Values(unitRules, "range")} }};");
        catalog.AppendLine($"static const unsigned char ford_obstacle[] = {{ {Values(terrainRules, "block")} }};");
        files["ford_maps.h"] = catalog.Append(definition).AppendLine("};").Append(view).AppendLine("};").ToString();

        static string Values(DataTable table, string column) => string.Join(", ", table.Rows.Select(row =>
        {
            DataSet.TryParseInteger(row[table.ColumnIndex(column)], out var value);
            return value;
        }));
    }

    public static IEnumerable<KeyValuePair<string, string>> Headers(string project, string source, string platform)
    {
        var files = Maps.Append(DataFile).ToDictionary(name => name, name =>
            File.ReadAllText(GameWorkspace.FindData(project, source, name) ??
                throw new InvalidDataException($"Ford and Ridge needs {name}.")));
        if (GameWorkspace.FindData(project, source, ArtFile) is { } art)
            files[ArtFile] = File.ReadAllText(art);
        AddHeaders(files, platform);
        return files.Where(pair => pair.Key.EndsWith(".h", StringComparison.Ordinal));
    }

    public static IReadOnlyList<string> Refresh(string project, string source, string platform)
    {
        var directory = Path.Combine(project, source);
        if (!File.Exists(Path.Combine(directory, EngineFile))) return [];
        var headers = Headers(project, source, platform).ToArray();
        foreach (var (name, value) in headers)
            File.WriteAllText(Path.Combine(directory, name), LicenseHeader.Apply(name, value));
        return headers.Select(pair => pair.Key).ToArray();
    }

    private static DataTable RequireTable(DataSet data, string name, params string[] columns)
    {
        var table = data.Tables.SingleOrDefault(table => table.Name == name);
        if (table is null || columns.Any(column => table.ColumnIndex(column) < 0))
            throw new InvalidDataException($"Keep the {name} table and its columns in ford.cmdata.");
        return table;
    }

    private static string OutlineHeader(SpriteDataset dataset)
    {
        var sprite = dataset.Sprites.SingleOrDefault(sprite => sprite.Name == "hex_outline");
        if (sprite is null || sprite.Width != 24 || sprite.Height != 16 || sprite.Frames.Count == 0)
            throw new InvalidDataException("Keep a 24 by 16 sprite named hex_outline for the graphics board.");
        var frame = sprite.Frames[0];
        var tiles = new StringBuilder("static const unsigned char ford_hex_masks[6][8] = {\n");
        for (var tile = 0; tile < 6; tile++)
        {
            var rows = new int[8];
            for (var y = 0; y < 8; y++)
                for (var x = 0; x < 8; x++)
                {
                    if (frame.Get(tile % 3 * 8 + x, tile / 3 * 8 + y) != 0)
                        rows[y] |= 128 >> x;
                }
            tiles.AppendLine($"    {{ {string.Join(", ", rows)} }},");
        }
        return tiles.AppendLine("};").ToString();
    }

    private static void Validate(HexMap map, int terrains, int types)
    {
        EditorAssetExport.RequireValid(map.Validate());
        if (map.Grid != MapGrid.HexPointy || map.Columns is < 2 or > 9 || map.Rows is < 2 or > 8 ||
            map.Sides.Count != 2 || map.Scenarios.Count != 1 || map.Terrain.Count != terrains ||
            map.UnitTypes.Count != types || map.UnitTypes.Any(type => type.Move is < 1 or > 8) ||
            map.Terrain.SelectMany(terrain => terrain.MoveCosts).Any(cost => cost == 0))
            throw new InvalidDataException($"{map.Name} needs a pointy hex board up to 9 by 8, two sides, and matching Data rules.");

        var scenario = map.Scenarios[0];
        if (scenario.Units.Count is < 2 or > 12 || scenario.Units.Select(unit => unit.Side).Distinct().Count() != 2 ||
            scenario.Units.Any(unit => unit.Strength == 0 || unit.ArrivalTurn != 0 || unit.Hidden) ||
            scenario.Units.Select(unit => (unit.Col, unit.Row)).Distinct().Count() != scenario.Units.Count ||
            scenario.FogOfWar || scenario.TurnLimit == 0)
            throw new InvalidDataException($"{scenario.Name} needs two sides deployed on separate hexes at the start.");
        if (scenario.Objectives.Count != 2 || scenario.Objectives.Select(goal => goal.Side).Distinct().Count() != 2 ||
            scenario.Objectives.Select(goal => (goal.Col, goal.Row)).Distinct().Count() != 1)
            throw new InvalidDataException($"{scenario.Name} needs a shared crossing objective for both sides.");
        EditorAssetExport.RequireValid(HexPathfinder.CheckScenario(map, scenario));
    }
}
