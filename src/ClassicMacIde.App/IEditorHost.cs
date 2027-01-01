using System.Windows;
using System.Windows.Controls;
using ClassicMacIde.Core.Assets;
using ClassicMacIde.Core.Common;

namespace ClassicMacIde.App;

/// <summary>What an asset editor borrows from the window that hosts it.</summary>
internal interface IEditorHost
{
    /// <summary>The folder of the open project, or null when none is open.</summary>
    string? ProjectFolder { get; }

    /// <summary>The project's source folder, relative to <see cref="ProjectFolder"/>.</summary>
    string SourceFolder { get; }

    /// <summary>The project's platform.</summary>
    string PlatformId { get; }

    /// <summary>The platform whose asset formats the project uses (see <c>PlatformFamily.Base</c>).</summary>
    string AssetPlatformId { get; }

    /// <summary>The workspace's assets folder, or null without a project.</summary>
    string? AssetsDirectory { get; }

    /// <summary>True while a project's assets are loading: an opening editor then does not ask to be shown.</summary>
    bool ReadingWorkspace { get; }

    /// <summary>The path of an asset file in the workspace; without a project, says so in <paramref name="status"/> and returns null.</summary>
    string? AssetPath(string fileName, TextBlock status);

    /// <summary>The asset's unsaved text, else the file's. Follow it with <see cref="TrackAsset"/>.</summary>
    string ReadAsset(string path, string paneId);

    /// <summary>Makes the document just read the editor's asset, so that it is marked, saved and recovered.</summary>
    void TrackAsset(string path, string paneId, Func<string> read);

    /// <summary>After the editor's own save: the file now holds the document, and the editor works on it.</summary>
    void MarkAssetSaved(string path, string paneId, Func<string> read);

    /// <summary>
    /// Tracks a document that has no file yet, under <paramref name="stem"/> or a numbered name that is free, so that
    /// editing it marks the tab and the workspace save writes it. Does nothing while the workspace is read or when the
    /// editor already has an asset.
    /// </summary>
    void TrackNewAsset(string stem, string extension, string paneId, Func<string> read);

    /// <summary>Keeps the unsaved contents of the editor's open asset before it shows another document.</summary>
    void DetachAsset(string paneId);

    void RefreshProjectTree();

    /// <summary>
    /// The sprite dataset at <paramref name="path"/> as the Sprites editor holds it, unsaved edits included, else as the
    /// file has it; null when there is neither.
    /// </summary>
    SpriteDataset? SpriteArt(string path);

    /// <summary>Brings the pane's tab to the front.</summary>
    void Show(string paneId);

    /// <summary>Shows the pane's window, turning the editor on when the project hides it; false when there is none.</summary>
    bool ShowWindow(string paneId);

    /// <summary>The colours of the project's palette.</summary>
    IReadOnlyList<ClassicMacRgbColor> PaletteColors { get; }

    /// <summary>The tile pictures of the project's art.</summary>
    TileSet Tiles { get; }

    /// <summary>Asks for one line of text; null when cancelled.</summary>
    string? Prompt(string title, string label, string value);

    /// <summary>The window that owns the dialogs an editor opens.</summary>
    Window Window { get; }

    /// <summary>The project's target profile, or null.</summary>
    string? HardwareId { get; }

    /// <summary>Adds a docked side pane that belongs to an editor.</summary>
    void RegisterTool(string id, FrameworkElement pane);

    /// <summary>Adds tool content with its own layout to the dock.</summary>
    void RegisterTool(string id, string title, UIElement pane);

    bool IsSelected(string paneId);

    bool IsToolShown(string id);

    /// <summary>Shows a contextual tool while its editor is active or the user has pinned it.</summary>
    void SetContextToolVisible(string id, bool visible);

    void SetDocumentEmphasis(string paneId, bool on);

    void ActivateTool(string id);

    void RegisterRibbon(TabItem tab);

    /// <summary>Selects a contextual ribbon tab, or returns to the first tab if the current one is hidden.</summary>
    void SelectRibbon(TabItem? tab);

    void RefreshMusicPaneMenu();

    string? RepositoryRoot { get; }

    /// <summary>The saved preview device. Setting it persists the selection.</summary>
    string SoundOutputDevice { get; set; }

    /// <summary>
    /// Saves an editor's document to <paramref name="openPath"/>, or to the named asset when it has no file yet, and
    /// applies the editor layout again since the project's documents changed.
    /// </summary>
    void SaveAsset(string name, string extension, ref string? openPath, string document, TextBlock status);

    /// <summary>Marks changed tabs now, for an edit no mouse or key release follows.</summary>
    void RefreshDirty();

    /// <summary>Changes the platform during the sound editor smoke test.</summary>
    void ApplyPlatformForSmoke(string platformId);

    /// <summary>Selects another visible editor to exercise contextual controls in the smoke test.</summary>
    void SelectOtherEditorForSmoke(TabItem tab);
}
