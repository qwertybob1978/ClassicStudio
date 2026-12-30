using ClassicMacIde.Core.Data;

namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// What a NES project holds besides the shared game sources: the hardware header, the colour data set and the header
/// made from it, and the controller mapping of the game.
/// </summary>
internal static class NesProject
{
    /// <summary>The files of a program that is not one of the games: the backend and its headers.</summary>
    public static void AddRuntime(Dictionary<string, string> files)
    {
        foreach (var (name, text) in PortableGameTemplate.Resources("retro_gfx.h", "retro_gfx_nes.c", "retro_nes.h", "retro_hgr_font.h"))
        {
            files[name] = text;
        }

        AddPalette(files, "");
    }

    public static void Add(Dictionary<string, string> files, string game)
    {
        foreach (var (name, text) in PortableGameTemplate.Resources("retro_nes.h", "retro_hgr_font.h"))
        {
            files[name] = text;
        }

        AddPalette(files, game);
        // Static locals make cc65 code far faster on the 1.8 MHz CPU. Flip Fields searches moves recursively, so it keeps
        // its locals on the stack; a program of your own is left alone.
        if (game != PortableGameTemplate.FlipId)
        {
            files["main.c"] = "#pragma static-locals (on)\n" + files["main.c"];
        }

        var defines = string.Concat(Keys(game).Select(key => $"#define RETRO_NES_KEY_{key.Button} {key.Value}\n"));
        if (game == PortableGameTemplate.BellrootId)
        {
            defines += "#define RETRO_NES_SHIFT_A 'f'\n#define RETRO_NES_SHIFT_B 'n'\n";
        }

        files["retro_gfx_nes.c"] = defines + files["retro_gfx_nes.c"];
    }

    private static void AddPalette(Dictionary<string, string> files, string game)
    {
        var data = NesArt.DefaultData(game);
        files[NesArt.PaletteFile] = data.ToJson();
        files[NesArt.HeaderFile] = NesArt.Header(data);
    }

    /// <summary>The characters the controller sends where they differ from A = space, B = e, Start = p, Select = r.</summary>
    private static (string Button, string Value)[] Keys(string game) => game switch
    {
        PortableGameTemplate.ArcadeBaseId => [("STOP", "'s'")],
        PortableGameTemplate.LedgeBaseId => [("STOP", "'s'"), ("A", "'w'")],
        PortableGameTemplate.CanyonBaseId or PortableGameTemplate.CryptBaseId => [("STOP", "'x'")],
        PortableGameTemplate.CometBaseId => [("STOP", "'s'"), ("A", "'w'"), ("B", "' '")],
        PortableGameTemplate.DepotId => [("B", "'u'"), ("START", "'n'")],
        PortableGameTemplate.FlipId => [("B", "'h'"), ("START", "'2'"), ("SELECT", "'m'")],
        PortableGameTemplate.TwentyOneId => [("B", "'h'")],
        PortableGameTemplate.ReelsId => [("B", "'s'"), ("LEFT", "'1'"), ("DOWN", "'2'"), ("RIGHT", "'3'"), ("START", "'p'")],
        PortableGameTemplate.BellrootId => [("B", "'k'"), ("START", "'i'")],
        PortableGameTemplate.FloodplainId => [("B", "'n'")],
        PortableGameTemplate.KilnId => [("B", "'f'"), ("START", "'h'"), ("SELECT", "'m'")],
        _ => [],
    };
}
