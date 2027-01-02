using System.IO;
using System.Windows.Controls;
using ClassicMacIde.Core.Platforms;
using static ClassicMacIde.App.PaneControls;

namespace ClassicMacIde.App;

/// <summary>
/// An editor pane that works on one named document at a time: its tab, its status line and the common steps to name,
/// save and open the document. The derived class builds the tab's content.
/// </summary>
internal abstract class DocumentPane(IEditorHost host, string id, string header, string extension) : IEditorPane
{
    protected IEditorHost Host { get; } = host;

    protected TextBlock Status { get; } = GameStatus();

    public string Id { get; } = id;

    public IReadOnlyList<string> Extensions { get; } = [extension];

    public TabItem Tab { get; } = new() { Header = header };

    public abstract bool Shows(EditorLayout layout);

    public virtual void LayoutApplied(EditorLayout layout)
    {
    }

    /// <summary>The name in the editor's name box, made valid and taken into the document.</summary>
    protected abstract string DocumentName();

    /// <summary>The document as its file holds it.</summary>
    protected abstract string DocumentText();

    /// <summary>Saves the document for the editor's own Save button.</summary>
    protected abstract void Write(string path);

    /// <summary>Shows the document of a file just read.</summary>
    protected abstract void Read(string text, string path);

    /// <summary>What an opened document needs once the workspace tracks it.</summary>
    protected virtual void Tracked()
    {
    }

    protected virtual void BringForward() => Host.Show(Id);

    protected virtual string FileDescription(string path) => Path.GetFileName(path);

    /// <summary>The asset path of the named document with this ending, or null without a project (the status says so).</summary>
    protected string? NamedPath(string ending) => Host.AssetPath(DocumentName() + ending, Status);

    protected void Save()
    {
        if (NamedPath(extension) is { } path)
        {
            Write(path);
            Host.MarkAssetSaved(path, Id, DocumentText);
            Status.Text = "Saved " + FileDescription(path);
            Host.RefreshProjectTree();
        }
    }

    protected void LoadNamed()
    {
        if (NamedPath(extension) is { } path)
        {
            Open(path);
        }
    }

    public void Open(string path)
    {
        Read(Host.ReadAsset(path, Id), path);
        Host.TrackAsset(path, Id, DocumentText);
        Tracked();
        BringForward();
        Status.Text = "Loaded " + FileDescription(path);
    }
}
