using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.App;

/// <summary>
/// What the art editors borrow from the window on top of <see cref="IEditorHost"/>: the artwork they share, its
/// history and the editors that show it.
/// </summary>
internal interface IArtHost : IEditorHost
{
    ArtDocument Art { get; }

    /// <summary>The colours the artwork is shown in: the dataset palette, else the tile format's.</summary>
    RetroPalette ArtPalette { get; }

    /// <summary>Keeps the art as it is now for undo. Call it before a change.</summary>
    void RecordArt();

    void UndoArt();

    void RedoArt();

    /// <summary>The workspace save, without the project's code and design. Returns its warning.</summary>
    string? SaveArt();

    /// <summary>Shows the artwork again in every art editor.</summary>
    void RefreshArtEditors();

    /// <summary>Shows the artwork again in the Tiles and Level editors.</summary>
    void RebindTiles();

    /// <summary>Makes these the artwork's colours, as one step of the art history.</summary>
    void ImportPalette(IEnumerable<ClassicMacRgbColor> colors, bool overrideLegacy = true);

    /// <summary>Takes an edited colour of the artwork's palette to the project's palette file too.</summary>
    void MirrorPaletteEntry(int index, ClassicMacRgbColor before);

    /// <summary>Shows the sprite in the artwork's colours again.</summary>
    void RefreshSpritePalette();

    /// <summary>The .cmmap file of the map shown, or null.</summary>
    string? OpenMapPath { get; }

    /// <summary>Reads a .cmmap into the map, as a document of the workspace.</summary>
    void OpenGeneratedMap(string path);

    /// <summary>Shows the artwork again in the Level editor.</summary>
    void RefreshLevelArt();

    /// <summary>True for a machine whose screen has 1 bit, where tiles are previewed dithered.</summary>
    bool MonochromeArt { get; }

    /// <summary>The artwork's tiles in the order the Tiles editor shows them.</summary>
    IReadOnlyList<DatasetSprite> MatrixTiles { get; }

    /// <summary>Saves the project: its workspace assets, code and design.</summary>
    void SaveProject();

    /// <summary>True for a file inside the project's folder.</summary>
    bool IsWorkspaceFile(string path);

    /// <summary>Opens an asset file in the editor for it.</summary>
    void OpenAsset(string path);

    /// <summary>The workspace's entities document with the level's name, or null.</summary>
    string? EntitiesPath(string level);

    /// <summary>The entities of that document with their unsaved changes, or null.</summary>
    EntityDocument? EntitiesAt(string path);
}
