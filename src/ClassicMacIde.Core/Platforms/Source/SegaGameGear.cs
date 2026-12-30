namespace ClassicMacIde.Core.Platforms.Source;

/// <summary>
/// The Game Gear layouts: each game's board and text placed on the 20 x 18 tiles the console shows. The game rules and
/// the art are the shared ones; only the positions, the camera of Comet Courier and the wording change.
/// </summary>
internal static partial class SegaProject
{
    private static (string File, string From, string To)[] GameGearLayout(string game) => game switch
    {
        _ => [],
    };

    // The 9 x 7 board of 16 x 16 cells fills 18 x 14 tiles.
    // The 8 x 8 board of 16 x 16 squares fills 16 x 16 tiles.
    // The view narrows to 20 x 16 tiles and the camera follows the courier inside it.
}
