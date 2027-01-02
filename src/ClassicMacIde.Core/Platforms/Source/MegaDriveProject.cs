namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// What a Mega Drive project holds besides the shared game sources: the hardware header, the colour data set and the header
/// made from it, and the controller mapping of the game.
/// </summary>
internal static class MegaDriveProject
{
    /// <summary>The files of a program that is not one of the games: the backend and its headers.</summary>
    public static void AddRuntime(Dictionary<string, string> files)
    {
        foreach (var (name, text) in PortableGameTemplate.Resources("retro_gfx.h", MegaDrive.Backend, "retro_md.h", "retro_hgr_font.h"))
        {
            files[name] = text;
        }

        MegaDrive.AddPalette(files);
    }

    public static void Add(Dictionary<string, string> files, string game)
    {
        foreach (var (name, text) in PortableGameTemplate.Resources("retro_md.h", "retro_hgr_font.h"))
        {
            files[name] = text;
        }

        MegaDrive.AddPalette(files);

        var defines = string.Concat(Keys(game).Select(key => $"#define RETRO_MD_KEY_{key.Button} {key.Value}\n"));
        if (game == PortableGameTemplate.BellrootId) defines += "#define RETRO_MD_SHIFT_A 'f'\n#define RETRO_MD_SHIFT_B 'n'\n";
        if (game == PortableGameTemplate.RaceBaseId) defines += "#define RETRO_MD_REHOLD_A 1\n";
        files[MegaDrive.Backend] = defines + files[MegaDrive.Backend];
    }

    /// <summary>The characters the controller sends where they differ from A = space, B = e, C = r, Start = p.</summary>
    private static (string Button, string Value)[] Keys(string game) => game switch
    {
        PortableGameTemplate.ArcadeBaseId => [("STOP", "'s'")],
        PortableGameTemplate.LedgeBaseId => [("STOP", "'s'"), ("A", "'w'")],
        PortableGameTemplate.CanyonBaseId or PortableGameTemplate.CryptBaseId => [("STOP", "'x'")],
        PortableGameTemplate.CometBaseId => [("STOP", "'s'"), ("A", "'w'"), ("B", "' '")],
        PortableGameTemplate.DepotId => [("B", "'u'"), ("START", "'n'")],
        PortableGameTemplate.FlipId => [("B", "'h'"), ("START", "'2'"), ("C", "'m'")],
        PortableGameTemplate.TwentyOneId => [("B", "'h'")],
        PortableGameTemplate.ReelsId => [("B", "'s'"), ("LEFT", "'1'"), ("DOWN", "'2'"), ("RIGHT", "'3'")],
        PortableGameTemplate.BellrootId => [("B", "'k'"), ("START", "'i'")],
        PortableGameTemplate.FloodplainId => [("B", "'n'")],
        PortableGameTemplate.KilnId => [("B", "'f'"), ("START", "'h'"), ("C", "'m'")],
        PortableGameTemplate.RaceBaseId => [("STOP", "'x'"), ("A", "'w'"), ("B", "'s'")],
        PortableGameTemplate.PinballBaseId => [("B", "'d'")],
        _ => [],
    };
}
