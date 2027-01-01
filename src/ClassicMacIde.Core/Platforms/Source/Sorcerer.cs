using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Generation;
using ClassicMacIde.Core.Platforms.Z88dk;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Platforms.Source;

internal sealed class Sorcerer() : Z88dkTextMachine(Definition, name => RetroMachines.MainSource(Definition, name))
{
    internal const string PlatformId = "sorcerer";
    internal const string CharsetName = "sorcerer_glyphs";
    internal const int MemoryReserve = SorcererMedia.MemoryReserve;
    private const string ScreenHeader = "sorcerer_screen.h";

    internal static RetroMachine Definition { get; } =
        new(PlatformId, "Exidy Sorcerer",
            "Character programs, games and a spreadsheet for the Exidy Sorcerer (64 x 30, programmable characters), built with Z88DK into a cassette file.",
            "Power-on Monitor 1.0", MachineToolchain.Z88dk, MacArchitecture.Z80, "mame-sorcerer",
            [
                new("sorcerer-48k", "Exidy Sorcerer (48 KB)", "Z80 2.1 MHz", 48, "64 x 30 characters, monochrome", 512, 240, 64, 30,
                    "srr", ".bin", ["-create-app", "-m"], ["-ramsize", "48K"], "Builds with Z88DK into a tape file; runs in MAME."),
                new("sorcerer-32k", "Exidy Sorcerer (32 KB)", "Z80 2.1 MHz", 32, "64 x 30 characters, monochrome", 512, 240, 64, 30,
                    "srr", ".bin", ["-create-app", "-m"], ["-ramsize", "32K"], "Builds with Z88DK into a tape file; runs in MAME.")
                { Excluded = [SpreadsheetApp.TemplateId] },
            ])
        {
            TextBackendOverride = "retro_game_sorcerer.c",
            SpreadsheetTerminal = "ss_term_sorcerer.c",
            ExtraEditors = [EditorIds.Charset],
            MainSource = Starter,
            Runner = new("MAME", "MAME", "mame", ["mame.exe"],
                static (exe, directory, program, args) =>
                    SorcererMedia.LaunchOptions(exe, directory, program, args, ToolDirectories.Environment("MAME_ROMS"))),
            GameResources = [ScreenHeader, CharsetName + CharsetDocument.FileExtension],
            AddGameResources = static sources => AddGlyphs(sources),
            ExtraAsset = (CharsetName + CharsetDocument.FileExtension, CharsetName + ".h", GlyphHeader),
        };

    internal static Sorcerer Create() => new();

    internal override string BasicUnsupportedReason => "RetroBASIC has no Exidy Sorcerer console yet.";

    internal override CharsetTraits Charset { get; } = new(192, 64, 8, static data => (byte[])data.Clone(),
        "/* eight bytes per glyph, leftmost pixel in bit 7; copied to the character RAM from FC00h */");

    public override (string ProfileId, string TemplateId, string File)? SmokeSample =>
        ("sorcerer-48k", ClassicComputers.TextTemplateId, "main.c");

    public override string RunInstructions =>
        "In MAME, start the `-quick.bin` with `-quik`; or load the `.srr` cassette file and type `LOG` at the monitor's prompt.";

    public override IReadOnlyList<(string Name, byte[] Data)> SelectPublishedFiles(
        string program, string slug, IReadOnlyList<(string Name, byte[] Data)> files)
    {
        var stem = Path.ChangeExtension(program, null);
        return [(slug + ".srr", File.ReadAllBytes(stem + ".srr")), (slug + "-quick.bin", File.ReadAllBytes(SorcererMedia.RunPath(program)))];
    }

    protected override void AddProgramRuntime(Dictionary<string, string> files)
    {
        files[ScreenHeader] = PortableGameTemplate.Resources(ScreenHeader)[ScreenHeader];
        AddGlyphs(files);
    }

    internal override bool SpreadsheetSelfTest => false;

    internal override void AddSpreadsheetRuntime(Dictionary<string, string> files)
    {
        files["ss_sorcerer_file.c"] = SpreadsheetApp.Read("ss_sorcerer_file.c");
        files[ScreenHeader] = PortableGameTemplate.Resources(ScreenHeader)[ScreenHeader];
    }

    internal static int MemoryTop(string profileId) => SorcererMedia.MemoryTop(Definition.Profile(profileId).RamKilobytes);

    internal static void CheckSize(string mapFile, string profileId) =>
        SorcererMedia.CheckSize(File.ReadLines(mapFile), Definition.Profile(profileId).RamKilobytes);

    internal static byte[] Quickload(string name, byte[] program) => SorcererMedia.CreateQuickload(name, program);

    protected override string Package(MachineProfile profile, string program, List<Action> post)
    {
        var quick = SorcererMedia.RunPath(program);
        post.Add(() =>
        {
            CheckSize(Path.ChangeExtension(program, ".map"), profile.Id);
            File.WriteAllBytes(quick, Quickload(Path.GetFileNameWithoutExtension(program), File.ReadAllBytes(program)));
        });
        return quick;
    }

    /// <summary>Adds the header of the Sorcerer character set (and the set itself when the project has none yet).</summary>
    private static void AddGlyphs(IDictionary<string, string> sources)
    {
        var name = CharsetName + CharsetDocument.FileExtension;
        if (!sources.TryGetValue(name, out var json))
        {
            json = PortableGameTemplate.Resources(name)[name];
            sources[name] = json;
        }

        sources[CharsetName + ".h"] = GlyphHeader(json);
    }

    /// <summary>The header of a Sorcerer character set. The C names do not follow the set's own name, so a set made
    /// anew in the editor still builds.</summary>
    private static string GlyphHeader(string json)
    {
        var document = CharsetDocument.FromJson(json);
        document.Name = "sorc";
        return document.ToC();
    }

    /// <summary>The Sorcerer starter: it loads the project's character set and draws with it.</summary>
    private static string Starter(string title) => SourceTemplate.Render("sorcerer_main.c", new Dictionary<string, string>(StringComparer.Ordinal)
    {
        ["TITLE"] = title,
    });
}
