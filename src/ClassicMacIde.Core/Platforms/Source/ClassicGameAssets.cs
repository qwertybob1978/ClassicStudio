using System.Text.RegularExpressions;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Sound;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The editable assets of the Atari 8-bit, ZX Spectrum and VIC-20 games. Their art is reduced to what the machine can
/// show when the project is made, so the Sprites and Tiles editors show the real picture; saving regenerates the headers
/// the program compiles and rejects art that breaks the machine's limits:
/// <list type="bullet">
/// <item>ZX Spectrum: one ink and one paper in every 8 x 8 screen cell.</item>
/// <item>Atari 8-bit (ANTIC mode E): pixels are two wide, so each pair of an 8 x 8 tile has one colour. Art drawn at
/// twice the size (each art pixel is 2 x 2 on screen) has no such limit.</item>
/// </list>
/// </summary>
public static partial class ClassicGameAssets
{
    private const int Key = 16; // the transparent palette entry of the game art datasets

    /// <summary>Logical colour to Spectrum colour (GRB bits, 64 = bright); the same table as retro_gfx_spectrum.c.</summary>
    private static readonly int[] Spectrum = [0, 71, 66, 69, 67, 4, 65, 70, 6, 2, 67, 1, 7, 68, 5, 7];

    /// <summary>Logical colour to Atari pixel value on even and on odd lines; the same tables as retro_gfx_atari.c.</summary>
    private static readonly int[] AtariEven = [0, 3, 1, 2, 1, 2, 2, 1, 1, 1, 1, 0, 3, 2, 2, 3];
    private static readonly int[] AtariOdd = [0, 3, 1, 3, 2, 2, 0, 3, 1, 0, 3, 2, 0, 3, 2, 3];
    private static readonly int[] AtariWeight = [0, 15, 9, 11, 7, 8, 4, 14, 10, 3, 12, 1, 5, 13, 6, 2];

    /// <summary>The logical colour that draws each Atari pixel value without dithering: black, orange, teal, white.</summary>
    private static readonly int[] AtariPure = [0, 8, 5, 1];

    private static readonly ClassicMacRgbColor[] AtariColors =
        [new(0, 0, 0), new(200, 120, 60), new(46, 158, 122), new(236, 236, 236)];

    public static bool Handles(string? platformId) => SourceRetroPlatform.Find(platformId)?.PortableGame?.Art is not null ||
        platformId is ClassicComputers.Atari8Id or ClassicComputers.SpectrumId || Sega.Includes(platformId);

    /// <summary>How the machine shows each of the 16 logical colours.</summary>
    public static IReadOnlyList<ClassicMacRgbColor> Palette(string platformId) =>
        SourceRetroPlatform.Find(platformId)?.PortableGame?.Art is { } art ? art.DefaultPalette.Colors.ToArray() : LegacyPalette(platformId);

    private static IReadOnlyList<ClassicMacRgbColor> LegacyPalette(string platformId) => [.. Enumerable.Range(0, 16).Select(colour =>
    {
        if (platformId == ClassicComputers.SpectrumId)
        {
            var value = Spectrum[colour];
            var level = (byte)((value & 64) != 0 ? 255 : 215);
            return new ClassicMacRgbColor((value & 2) != 0 ? level : (byte)0, (value & 4) != 0 ? level : (byte)0, (value & 1) != 0 ? level : (byte)0);
        }

        var (a, b) = (AtariColors[AtariEven[colour]], AtariColors[AtariOdd[colour]]);
        return new ClassicMacRgbColor((byte)((a.Red + b.Red) / 2), (byte)((a.Green + b.Green) / 2), (byte)((a.Blue + b.Blue) / 2));
    })];

    internal static bool IsMachinePalette(IReadOnlyList<ClassicMacRgbColor> palette) => palette.Count >= 16 &&
        new[] { ClassicComputers.SpectrumId, ClassicComputers.Atari8Id }.Any(id => palette.Take(16).SequenceEqual(Palette(id)));

    /// <summary>Art pixels per screen pixel of each sprite of a dataset (2 for the pictures the game shows doubled).</summary>
    private static int ScaleOf(string stem, int sprite) => stem switch
    {
        "depot" or "flip" or "reels" => 2,
        "touchline" => sprite >= 4 ? 2 : 1,
        "harbor" => sprite == 0 ? 2 : 1,
        "watershed" => sprite >= 6 ? 2 : 1,
        _ => 1,
    };

    /// <summary>Redraws a picture the way the machine's backend would show it.</summary>
    public static void Reduce(string platformId, IndexedBitmap bitmap, int scale = 1)
    {
        if (SourceRetroPlatform.Find(platformId)?.PortableGame?.Art is { } art)
        {
            art.DefaultPalette.Reduce(bitmap, scale);
            return;
        }

        if (platformId == ClassicComputers.SpectrumId)
        {
            foreach (var cell in Cells(bitmap, 8 / scale, 8 / scale))
            {
                var colours = cell.Select(p => (int)bitmap.Get(p.X, p.Y)).Where(c => c < Key).ToArray();
                if (colours.Length == 0) continue;
                var paper = colours.Contains(0) ? 0 : Most(colours);
                var others = colours.Where(c => Spectrum[c] != Spectrum[paper]).ToArray();
                var ink = others.Length == 0 ? paper : Most(others);
                foreach (var (x, y) in cell)
                {
                    var colour = bitmap.Get(x, y);
                    if (colour < Key) bitmap.Set(x, y, Spectrum[colour] == Spectrum[paper] ? paper : ink);
                }
            }

            return;
        }

        var wide = scale == 2 ? 1 : 2;
        for (var y = 0; y < bitmap.Height; y++)
            for (var x = 0; x + wide <= bitmap.Width; x += wide)
            {
                var pair = Enumerable.Range(x, wide).Select(i => (int)bitmap.Get(i, y)).Where(c => c < Key).ToArray();
                var value = Key;
                if (pair.Length > 0)
                {
                    var pick = pair.MaxBy(c => AtariWeight[c]);
                    value = AtariPure[(y & 1) == 0 ? AtariEven[pick] : AtariOdd[pick]];
                }

                for (var i = 0; i < wide; i++) bitmap.Set(x + i, y, value);
            }
    }

    /// <summary>What of the picture the machine cannot show; empty when it can.</summary>
    public static IReadOnlyList<string> Problems(string platformId, string name, IndexedBitmap bitmap, int scale = 1)
    {
        if (SourceRetroPlatform.Find(platformId)?.PortableGame?.Art is { } art) return art.DefaultPalette.Problems(name, bitmap, scale);
        if (platformId == ClassicComputers.SpectrumId)
        {
            var size = 8 / scale;
            return Cells(bitmap, size, size)
                .Where(cell => cell.Select(p => (int)bitmap.Get(p.X, p.Y)).Where(c => c < Key).Select(c => Spectrum[c]).Distinct().Count() > 2)
                .Select(cell => $"{name}: the {size} x {size} cell at {cell[0].X},{cell[0].Y} uses more than two colours " +
                    "(a Spectrum screen cell has one ink and one paper).")
                .ToArray();
        }

        if (scale == 2) return [];
        for (var y = 0; y < bitmap.Height; y++)
            for (var x = 0; x + 1 < bitmap.Width; x += 2)
                if (bitmap.Get(x, y) != bitmap.Get(x + 1, y))
                    return [$"{name}: the pixels at {x},{y} and {x + 1},{y} differ (an Atari pixel in this mode is two wide)."];
        return [];
    }

    private static int Most(int[] colours) => colours.GroupBy(c => c).OrderByDescending(g => g.Count()).ThenBy(g => g.Key).First().Key;

    private static IEnumerable<(int X, int Y)[]> Cells(IndexedBitmap bitmap, int width, int height)
    {
        for (var top = 0; top < bitmap.Height; top += height)
            for (var left = 0; left < bitmap.Width; left += width)
                yield return [.. from y in Enumerable.Range(top, Math.Min(height, bitmap.Height - top))
                             from x in Enumerable.Range(left, Math.Min(width, bitmap.Width - left))
                             select (x, y)];
    }

    /// <summary>Reduces the art of a new game project to the machine and writes the headers from it.</summary>
    internal static void Convert(Dictionary<string, string> files, string platformId)
    {
        var workspace = SourceRetroPlatform.Find(platformId)?.PortableGame?.Art?.PaletteForWorkspace(files.GetValueOrDefault);
        // A Sega tile has all 16 colours, so the art is kept and only shown in the project's palette.
        var sega = Sega.Includes(platformId) ? PaletteDocument.FromJson(files[SegaArt.PaletteFile]).Colors : null;
        foreach (var name in files.Keys.Where(n => n.EndsWith(SpriteDataset.FileExtension, StringComparison.Ordinal)).ToArray())
        {
            var stem = Path.GetFileNameWithoutExtension(name);
            var set = SpriteDataset.FromJson(files[name]);
            for (var i = 0; i < set.Sprites.Count; i++)
                foreach (var frame in set.Sprites[i].Frames)
                {
                    if (workspace is not null)
                    {
                        workspace.Reduce(frame, ScaleOf(stem, i));
                    }
                    else if (sega is null)
                    {
                        Reduce(platformId, frame, ScaleOf(stem, i));
                    }
                }
            var palette = workspace?.Colors ?? sega ?? Palette(platformId);
            for (var i = 0; i < Math.Min(palette.Count, set.Palette.Count); i++) set.Palette[i] = palette[i];
            set.PlatformId = platformId;
            files[name] = set.ToJson();
            WriteArtHeader(stem, set, header => files.GetValueOrDefault(header), (header, text) => files[header] = text);
        }

        foreach (var name in files.Keys.Where(n => n.EndsWith(".tiles.json", StringComparison.Ordinal)).ToArray())
        {
            var document = System.Text.Json.Nodes.JsonNode.Parse(files[name])!;
            var tiles = TileSet.FromJson(document["Tiles"]!.GetValue<string>());
            for (var i = 0; i < tiles.Count; i++)
            {
                if (workspace is not null)
                {
                    workspace.Reduce(tiles[i], 1);
                }
                else if (sega is null)
                {
                    Reduce(platformId, tiles[i]);
                }
            }
            document["Tiles"] = tiles.ToJson();
            files[name] = document.ToJsonString();
        }
    }

    /// <summary>The same limits for the cast and the map tiles of the workshop games.</summary>
    private static IReadOnlyList<string> WorkshopProblems(string projectDirectory, string sourceFolder,
        Func<string, IndexedBitmap, int, IReadOnlyList<string>> validate)
    {
        var problems = new List<string>();
        if (GameWorkspace.FindData(projectDirectory, sourceFolder, "cast.cmsprites") is { } cast)
            foreach (var sprite in SpriteDataset.FromJson(File.ReadAllText(cast)).Sprites)
                problems.AddRange(sprite.Frames.SelectMany(frame => validate(sprite.Name, frame, 1)));
        var assets = Path.Combine(projectDirectory, GameWorkspace.AssetsFolder);
        if (!Directory.Exists(assets)) return problems;
        foreach (var path in Directory.EnumerateFiles(assets, "*.tiles.json", SearchOption.AllDirectories))
        {
            var tiles = TileSet.FromJson(System.Text.Json.Nodes.JsonNode.Parse(File.ReadAllText(path))!["Tiles"]!.GetValue<string>());
            for (var i = 0; i < tiles.Count; i++)
                problems.AddRange(validate(Path.GetFileName(path) + " tile " + i, tiles[i], 1));
        }

        return problems;
    }

    /// <summary>The games whose art, tables and rules are kept in sprite datasets named after them.</summary>
    private static readonly string[] ArtStems =
        ["depot", "touchline", "harbor", "watershed", "maze", "arcade", "ledge", "canyon", "crypt", "comet", "race", "pinball", "flip", "twentyone", "reels"];

    /// <summary>
    /// Rewrites the headers made from the documents just saved (art, rules, map, track and sound) on a machine that shows the art
    /// as drawn (DOS, Amiga, ...); <see cref="Refresh"/> does it, with the art reduced and checked, on the machines that
    /// need that.
    /// </summary>
    public static IReadOnlyList<string> RefreshSaved(string projectDirectory, string sourceFolder, string platformId,
        IEnumerable<string> savedAssets)
    {
        var source = Path.Combine(projectDirectory, sourceFolder);
        if (Handles(platformId) || platformId == MegaDrive.Id) return [];
        bool Has(string name) => File.Exists(Path.Combine(source, name));
        string? Read(string name) => Has(name) ? File.ReadAllText(Path.Combine(source, name)) : null;
        var written = new List<string>();
        void Write(string name, string text)
        {
            if (MacProjectSourceWriter.WriteIfChanged(Path.Combine(source, name), text)) written.Add(name);
        }

        foreach (var saved in savedAssets)
        {
            var stem = Path.GetFileNameWithoutExtension(saved);
            var extension = Path.GetExtension(saved).ToLowerInvariant();
            if (GameWorkspace.FindData(projectDirectory, sourceFolder, stem + extension) is not { } path) continue;
            if (extension == SpriteDataset.FileExtension && ArtStems.Contains(stem) && Has("retro_gfx.h"))
                WriteArtHeader(stem, SpriteDataset.FromJson(File.ReadAllText(path)), Read, Write);
            else if (extension == ".cmrules" && stem is "flip" or "twentyone" && Has(stem + "_rules.h"))
                Write(stem + "_rules.h", RulesPack.FromJson(File.ReadAllText(path)).ToC("mac"));
            else if (extension == ".cmhex" && stem == "watershed" && Has("watershed_map.h"))
                Write("watershed_map.h", HexMapExporters.ToC(HexMap.FromJson(File.ReadAllText(path)), "mac"));
            else if (extension == ".cmtrack" && stem == "race" && Has(RaceTrackExporter.HeaderName))
                Write(RaceTrackExporter.HeaderName, RaceTrackExporter.ToHeader(TrackDocument.FromJson(File.ReadAllText(path)),
                    Has("retro_gfx_c64.c") ? "c64" : Has("retro_gfx_apple2.c") ? "apple2" : "generic"));
            else if (extension == ".cmsound" && Has(GameSoundExporter.FileName) && !Has("expedition_data.h") &&
                GameSoundLibrary.Games.Any(game => GameSoundLibrary.Stem(game) == stem))
            {
                // A silent edition keeps the header without data it was made with.
                var backends = Directory.EnumerateFiles(source, "retro_gfx_*.c").ToArray();
                if (backends.Any(file => File.ReadAllText(file).Contains("#define RETRO_NO_SOUND 1", StringComparison.Ordinal))) continue;
                var project = SoundProject.FromJson(File.ReadAllText(path));
                EditorAssetExport.RequireValid(GameSoundExporter.Problems(project));
                var header = GameSoundExporter.Header(project);
                Write(GameSoundExporter.FileName, header);
                // The backend must agree with the header about the multi-voice (full music) edition.
                foreach (var file in backends)
                    Write(Path.GetFileName(file), GameSoundExporter.ApplyBackendPrefix(File.ReadAllText(file), header));
            }
        }

        return written;
    }

    [GeneratedRegex("\\{\\s*\"[^\"]{8}\"(?:\\s*,\\s*\"[^\"]{8}\"){7}\\s*\\}")]
    private static partial Regex ArtRows();

    /// <summary>Rewrites the tiles of <c>art_&lt;game&gt;</c> in the game's art header from its sprite dataset.</summary>
    private static void WriteArtHeader(string stem, SpriteDataset set, Func<string, string?> read, Action<string, string> write)
    {
        var header = stem switch { "flip" => "flip_art.h", "twentyone" => "cards_art.h", "reels" => "reels_art.h", _ => "retro_art.h" };
        var array = "art_" + (stem == "twentyone" ? "cards" : stem) + "[";
        if (read(header) is not { } text) return;
        var start = text.IndexOf(array, StringComparison.Ordinal);
        if (start < 0) return; // the maze and HCM art have their own exporters
        var end = text.IndexOf("};", start, StringComparison.Ordinal);
        var block = text[start..end];
        var count = ArtRows().Count(block);
        if (count != set.Sprites.Count)
            throw new InvalidDataException($"{stem}{SpriteDataset.FileExtension}: keep the {count} tiles of the game, in order.");
        var next = 0;
        block = ArtRows().Replace(block, _ => ArtTile(set.Sprites[next++]));
        write(header, text[..start] + block + text[end..]);
    }

    private static string ArtTile(DatasetSprite sprite)
    {
        if (sprite.Width != 8 || sprite.Height != 8 || sprite.Frames.Count == 0)
            throw new InvalidDataException($"{sprite.Name}: game art tiles are 8 x 8.");

        const string digits = "0123456789abcdef";
        var bitmap = sprite.Frames[0];
        var text = new CodeWriter("\n").Append('{');
        for (var y = 0; y < 8; y++)
        {
            if (y != 0) text.Append(", ");
            text.Append('"');
            for (var x = 0; x < 8; x++)
            {
                var colour = bitmap.Get(x, y);
                text.Append(colour < Key ? digits[colour] : '.');
            }
            text.Append('"');
        }
        return text.Append('}').ToString();
    }

    /// <summary>
    /// The editors of an Atari 8-bit, Spectrum or VIC-20 game workspace (recognised by its backend source): one for each
    /// document that reaches the program. Null for any other project.
    /// </summary>
    public static IReadOnlyList<string>? CompiledEditors(string projectDirectory, string sourceFolder)
    {
        var source = Path.Combine(projectDirectory, sourceFolder);
        bool Has(string file) => File.Exists(Path.Combine(source, file));
        var graphics = Has("retro_gfx_atari.c") || Has("retro_gfx_spectrum.c") || Has("retro_gfx_sega.c") ||
            Has(MegaDrive.Backend) || SourceRetroPlatform.Registered.Any(platform =>
                platform.PortableGame is { Art: not null } game && Has(game.Backend));
        if (!graphics && !Has("retro_game_atari.c") && !Has("retro_game_spectrum.c") && !Has("retro_game_vic20.c")) return null;
        bool Asset(string file) => GameWorkspace.FindData(projectDirectory, sourceFolder, file) is not null;
        bool Any(string extension) => new[] { GameWorkspace.AssetsFolder, sourceFolder }.Any(folder =>
            Directory.Exists(Path.Combine(projectDirectory, folder)) &&
            Directory.EnumerateFiles(Path.Combine(projectDirectory, folder), "*" + extension, SearchOption.AllDirectories).Any());

        string[] art = ["depot", "touchline", "harbor", "watershed", "maze", "arcade", "ledge", "canyon", "crypt", "comet", "race", "pinball", "flip", "twentyone", "reels"];
        var editors = new List<string>();
        void Add(string editor, bool when)
        {
            if (when) editors.Add(editor);
        }

        var paletteEditors = SourceRetroPlatform.Registered.Select(platform => platform.PortableGame?.Art)
            .OfType<ClassicGameArt>().Where(palette => Has(palette.PaletteHeader) && Asset(palette.PaletteFile))
            .Select(palette => palette.PaletteEditor).ToHashSet(StringComparer.Ordinal);
        Add(EditorIds.Sprites, graphics && (art.Any(stem => Asset(stem + SpriteDataset.FileExtension)) || Has("expedition_art.h")));
        Add(EditorIds.Tiles, graphics && Has("expedition_maps.h"));
        Add(EditorIds.Data, Has("expedition_data.h") || art.Any(stem => Has(stem + "_data.h") && Asset(stem + ".cmdata")) ||
            Has(MegaDrivePalette.HeaderFile) && Asset(MegaDrivePalette.PaletteFile) || paletteEditors.Contains(EditorIds.Data));
        Add(EditorIds.Palette, Has(SegaArt.HeaderFile) && Asset(SegaArt.PaletteFile));
        Add(EditorIds.Level, Has("maze_level.h") && Any(LevelDocument.FileExtension));
        Add(EditorIds.Rules, Has("flip_rules.h") || Has("twentyone_rules.h"));
        Add(EditorIds.Hex, Has("watershed_map.h"));
        Add(EditorIds.Sound, graphics && Has(GameSoundExporter.FileName) && Any(".cmsound"));
        Add(EditorIds.Track, Has(RaceTrackExporter.HeaderName));
        Add(EditorIds.Scene, Has("expedition_story.h"));
        Add(EditorIds.Entities, Has("expedition_patrols.h"));
        Add(EditorIds.Animation, Has("expedition_fight.h"));
        Add(EditorIds.Config, Has("cfg_controls.c") || Has("cfg_options.c"));
        Add(EditorIds.Mesh, Has("retro_mesh_tables.c"));
        Add(EditorIds.Generator, Has("gen_crypt.c"));
        Add(EditorIds.Palette, paletteEditors.Contains(EditorIds.Palette));
        return editors;
    }

    /// <summary>
    /// Writes the headers of a saved project from its editor documents (art, data tables, rules, map, sound and track).
    /// Throws <see cref="InvalidDataException"/> when the art breaks the machine's limits.
    /// </summary>
    public static IReadOnlyList<string> Refresh(string projectDirectory, string sourceFolder, string platformId)
    {
        if (!ClassicComputers.Includes(platformId) && !Handles(platformId) && platformId != MegaDrive.Id) return [];
        var source = Path.Combine(projectDirectory, sourceFolder);
        var written = new List<string>();
        string? Asset(string name) => GameWorkspace.FindData(projectDirectory, sourceFolder, name) is { } path ? File.ReadAllText(path) : null;
        bool Has(string name) => File.Exists(Path.Combine(source, name));
        void Write(string name, string text)
        {
            if (MacProjectSourceWriter.WriteIfChanged(Path.Combine(source, name), text)) written.Add(name);
        }

        var moduleArt = SourceRetroPlatform.Find(platformId)?.PortableGame?.Art;
        ClassicGamePalette? workspacePalette = null;
        IReadOnlyList<string> ValidateArt(string name, IndexedBitmap bitmap, int scale) =>
            moduleArt is null ? Problems(platformId, name, bitmap, scale) :
            (workspacePalette ??= moduleArt.PaletteForWorkspace(Asset)).Problems(name, bitmap, scale);

        foreach (var stem in new[] { "depot", "touchline", "harbor", "watershed", "maze", "arcade", "ledge", "canyon", "crypt", "comet", "race", "pinball", "flip", "twentyone", "reels" })
        {
            if ((Handles(platformId) || platformId == MegaDrive.Id) && Has("retro_gfx.h") && Asset(stem + SpriteDataset.FileExtension) is { } art)
            {
                var set = SpriteDataset.FromJson(art);
                if (!Sega.Includes(platformId) && platformId != MegaDrive.Id)
                {
                    var problems = set.Sprites.SelectMany((sprite, i) => sprite.Frames.SelectMany(frame =>
                        ValidateArt(sprite.Name, frame, ScaleOf(stem, i)))).ToArray();
                    EditorAssetExport.RequireValid(problems);
                }
                WriteArtHeader(stem, set, name => Has(name) ? File.ReadAllText(Path.Combine(source, name)) : null, Write);
            }

            if (Has(stem + "_data.h") && Asset(stem + ".cmdata") is { } data)
                Write(stem + "_data.h", stem == "depot" ? DepotLevelPack.Export(DataSet.FromJson(data)) : DataTableExporters.ToC(DataSet.FromJson(data)));
        }

        if (platformId == MegaDrive.Id && Asset(MegaDrivePalette.PaletteFile) is { } mdColours)
            Write(MegaDrivePalette.HeaderFile, MegaDrivePalette.Header(DataSet.FromJson(mdColours)));

        if (Sega.Includes(platformId) && Asset(SegaArt.PaletteFile) is { } segaColours)
            Write(SegaArt.HeaderFile, SegaArt.Header(platformId, PaletteDocument.FromJson(segaColours)));

        if (Handles(platformId) && !Sega.Includes(platformId) && moduleArt?.ValidateWorkshop != false &&
            Has("retro_gfx.h") && Has("expedition_data.h"))
        {
            EditorAssetExport.RequireValid(WorkshopProblems(projectDirectory, sourceFolder, ValidateArt));
        }

        if (moduleArt is not null && Asset(moduleArt.PaletteFile) is { } colours)
        {
            Write(moduleArt.PaletteHeader, moduleArt.ExportPalette(colours));
        }

        foreach (var stem in new[] { "flip", "twentyone" })
            if (Has(stem + "_rules.h") && Asset(stem + ".cmrules") is { } rules)
                Write(stem + "_rules.h", RulesPack.FromJson(rules).ToC("mac"));
        if (Has("watershed_map.h") && Asset("watershed.cmhex") is { } map) Write("watershed_map.h", HexMapExporters.ToC(HexMap.FromJson(map), "mac"));
        if (Has(RaceTrackExporter.HeaderName) && Asset("race.cmtrack") is { } track)
            Write(RaceTrackExporter.HeaderName, RaceTrackExporter.ToHeader(TrackDocument.FromJson(track), "generic"));
        // The workshop games export their sound with the rest of their tables (WorkshopGameAssets.Refresh).
        if (Has(GameSoundExporter.FileName) && !Has("expedition_data.h"))
            foreach (var game in GameSoundLibrary.Games)
                if (Asset(GameSoundLibrary.Stem(game) + ".cmsound") is { } sound)
                {
                    var project = SoundProject.FromJson(sound);
                    EditorAssetExport.RequireValid(GameSoundExporter.Problems(project));
                    Write(GameSoundExporter.FileName, GameSoundExporter.Header(project, null));
                    break;
                }

        return written;
    }
}
