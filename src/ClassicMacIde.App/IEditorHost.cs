using System.Windows.Controls;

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

    /// <summary>The path of an asset file in the workspace; without a project, says so in <paramref name="status"/> and returns null.</summary>
    string? AssetPath(string fileName, TextBlock status);

    /// <summary>The asset's unsaved text, else the file's. Follow it with <see cref="TrackAsset"/>.</summary>
    string ReadAsset(string path, string paneId);

    /// <summary>Makes the document just read the editor's asset, so that it is marked, saved and recovered.</summary>
    void TrackAsset(string path, string paneId, Func<string> read);

    void RefreshProjectTree();

    /// <summary>Brings the pane's tab to the front.</summary>
    void Show(string paneId);
}
