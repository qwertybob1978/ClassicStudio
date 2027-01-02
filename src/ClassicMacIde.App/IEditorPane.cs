using System.Windows.Controls;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.App;

/// <summary>An asset editor in a class of its own. It reaches the window only through <see cref="IEditorHost"/>.</summary>
internal interface IEditorPane
{
    /// <summary>The <see cref="EditorIds"/> value; saved dock layouts use it.</summary>
    string Id { get; }

    /// <summary>The asset file extensions the pane opens, with the dot.</summary>
    IReadOnlyList<string> Extensions { get; }

    /// <summary>The pane's tab. Its header must be the title that <c>DockWorkspace</c> maps to <see cref="Id"/>.</summary>
    TabItem Tab { get; }

    bool Shows(EditorLayout layout);

    /// <summary>
    /// Called each time the editor layout is applied (a project, platform or editor choice changed), before the tab's
    /// visibility is set: follow the project's platform, and stop what a hidden editor must not keep running.
    /// </summary>
    void LayoutApplied(EditorLayout layout)
    {
    }

    void Open(string path);

    /// <summary>Called after a project's assets were loaded: track a document the project has no file for.</summary>
    void WorkspaceLoaded()
    {
    }
}
