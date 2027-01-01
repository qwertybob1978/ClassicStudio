namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The two-machine editions of the games: each machine runs the game, linked by a null-modem cable. An edition is the
/// ordinary game plus the cslink library (platforms/link): the game's main file becomes <c>link_game.h</c> unchanged and
/// a small link main file wraps it. Without a cable the same program plays on one machine.
/// </summary>
public static class LinkEditions
{
    /// <summary>Put in front of the template id of the game, for example <c>link-pong-duel+gfx</c>.</summary>
    public const string Prefix = "link-";

    /// <summary>The game main file of an edition, renamed from <c>main.c</c>.</summary>
    public const string GameFile = "link_game.h";

    /// <summary>The library sources every edition carries.</summary>
    public static IReadOnlyList<string> Library { get; } = ["cslink.h", "cslink.c", "cslink_port.h", "cslink_port.c", "cslink_game.h"];

    private static readonly Dictionary<string, string> Games = new(StringComparer.Ordinal)
    {
        [PortableGameTemplate.PongDuelId] = "pong_link.c",
        [PortableGameTemplate.KilnId] = "kiln_link.c",
        [PortableGameTemplate.FlipId] = "flip_link.c",
        [PortableGameTemplate.MarsId] = "mars_link.c",
        [FordProjectAssets.Id] = "ford_link.c",
    };

    /// <summary>The base ids of the games with a two-machine edition.</summary>
    public static IReadOnlyCollection<string> GameIds => Games.Keys;

    /// <summary>The platforms with a serial driver in cslink_port.c.</summary>
    public static bool Supports(string platformId) =>
        SourceRetroPlatform.Find(platformId)?.Link is not null ||
        DesignerModules.Find(platformId)?.Link is not null ||
        platformId is "mac";

    public static bool Handles(string templateId) =>
        templateId.StartsWith(Prefix, StringComparison.Ordinal) && Games.ContainsKey(PortableGameTemplate.BaseId(templateId[Prefix.Length..]));

    /// <summary>The template an edition is made from; any other template id is returned as it is.</summary>
    public static string BaseTemplate(string templateId) => Handles(templateId) ? templateId[Prefix.Length..] : templateId;

    /// <summary>The editions of the games in <paramref name="offered"/>, for a platform and hardware profile.</summary>
    public static IEnumerable<RetroProjectTemplate> Variants(string platformId, string hardwareId, IEnumerable<RetroProjectTemplate> offered) =>
        !Supports(platformId) || AmigaWorkbench.IsWorkbench(hardwareId) || DualScreenEditions.IsDual(hardwareId) ||
        Petwin.C128Native.IsNative(hardwareId)
            ? []
            : offered.Where(template => Games.ContainsKey(PortableGameTemplate.BaseId(template.Id)) && Fits(platformId, template.Id))
                .Select(template => new RetroProjectTemplate(
                    Prefix + template.Id,
                    template.DisplayName.Replace(" (graphics)", "", StringComparison.Ordinal) + ", two machines" +
                    (PortableGameTemplate.IsGraphics(template.Id) ? " (graphics)" : ""),
                    "One player per machine over a null-modem cable (see docs/serial-link.md); without a cable it plays " +
                    "on this machine as before. " + template.Description,
                    template.SoftwareType));

    /// <summary>
    /// What is left out: Kiln Circuit's text editions are self-contained programs without the input layer the link needs;
    /// the Apple II graphics editions have no room for the library; Mars Conquest is linked on the 16 and 32 bit
    /// machines only.
    /// </summary>
    private static bool Fits(string platformId, string templateId)
    {
        var game = PortableGameTemplate.BaseId(templateId);
        var graphics = PortableGameTemplate.IsGraphics(templateId);
        if (game == FordProjectAssets.Id) return FordProjectAssets.Offers(platformId, "c64-pal") && !graphics;
        if (game == PortableGameTemplate.KilnId && !graphics) return false;
        if (graphics && SourceRetroPlatform.Find(platformId)?.Link is { Graphics: false }) return false;
        return game != PortableGameTemplate.MarsId || SourceRetroPlatform.Find(platformId)?.HasFullMarsConquest == true || DesignerModules.Find(platformId)?.RunsMarsConquest == true ||
            platformId is "mac";
    }

    /// <summary>Turns the files of the game into the files of its two-machine edition.</summary>
    public static Dictionary<string, string> Apply(IReadOnlyDictionary<string, string> gameFiles, string templateId)
    {
        var files = gameFiles.ToDictionary(file => file.Key, file => file.Value);
        if (files.ContainsKey("mars_engine.h")) MarsProjectAssets.MakeLinked(files);
        if (!files.Remove("main.c", out var game))
        {
            throw new InvalidOperationException($"'{templateId}' has no main.c to link two machines to.");
        }

        files[GameFile] = game;
        if (files.ContainsKey("mars_engine.h")) files["mars_link.h"] = Read("mars_link.h");
        files["main.c"] = Read(Games[PortableGameTemplate.BaseId(BaseTemplate(templateId))]);
        // The library needs about 4 KB, and on the 6502 machines the program and its data must stay below the video
        // memory. The C64 moves its tile tables to the free RAM at $9000 and keeps a smaller sprite save pool; a game
        // that sets no tile count of its own gets one that fits.
        if (files.TryGetValue("retro_gfx_c64.c", out var c64))
        {
            var tiles = SetsItself(c64, "RETRO_C64_MAX_TILES") ? "" : "#define RETRO_C64_MAX_TILES 80\n";
            var pool = SetsItself(c64, "SAVE_POOL") ? "" : "#define SAVE_POOL 48\n";
            files["retro_gfx_c64.c"] = "#define RETRO_C64_TILES_AT 0x9000u\n" + pool + tiles + c64;
        }

        foreach (var name in Library)
        {
            files[name] = Read(name);
        }

        return files;
    }

    /// <summary>Whether the project wrote its own value in front of the backend's header comment.</summary>
    private static bool SetsItself(string backend, string symbol)
    {
        var comment = backend.IndexOf("/* Graphics backend", StringComparison.Ordinal);
        return comment > 0 && backend[..comment].Contains("#define " + symbol + " ", StringComparison.Ordinal);
    }

    private static string Read(string name)
    {
        using var stream = typeof(LinkEditions).Assembly.GetManifestResourceStream("ClassicMacIde.Link." + name)
            ?? throw new InvalidOperationException($"Missing link resource '{name}'.");
        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }
}
