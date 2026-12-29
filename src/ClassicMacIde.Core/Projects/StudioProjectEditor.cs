using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.Core.Projects;

/// <summary>
/// Headless, validated edits of a <see cref="StudioProject"/>. Each method returns
/// a new project; the result is round-tripped through the serializer, so every rule the
/// loader enforces (bounds, unique IDs, schema, serial ports) also applies to edits made
/// by tools such as the MCP server.
/// </summary>
public sealed class StudioProjectEditor
{
    private readonly DesignerWidgetRegistry _widgets;
    private readonly DesignerNonVisualComponentRegistry _components;

    public StudioProjectEditor(
        DesignerWidgetRegistry? widgets = null,
        DesignerNonVisualComponentRegistry? components = null)
    {
        _widgets = widgets ?? ClassicMacWidgetCatalog.CreateRegistry();
        _components = components ?? ClassicMacNonVisualComponentCatalog.CreateRegistry();
    }

    /// <summary>Adds a widget; the ID is generated unless one is given. Returns the project and the new ID.</summary>
    public (StudioProject Project, string Id) AddControl(
        StudioProject project, string widgetTypeId, double x, double y, string? text = null, string? id = null)
    {
        ArgumentNullException.ThrowIfNull(project);
        var newId = id ?? NextId(project, widgetTypeId);
        var control = _widgets.CreateControl(newId, widgetTypeId, x, y, text);
        return (Validate(Rebuild(project, controls: [.. project.Controls, control])), newId);
    }

    public StudioProject RemoveControl(StudioProject project, string id)
    {
        FindControl(project, id);
        return Validate(Rebuild(project, controls: project.Controls.Where(c => c.Id != id).ToArray()));
    }

    public StudioProject SetControlText(StudioProject project, string id, string text) =>
        ChangeControl(project, id, control => control.WithText(text));

    public StudioProject SetControlGeometry(
        StudioProject project, string id, double? x = null, double? y = null, double? width = null, double? height = null) =>
        ChangeControl(project, id, control => control.WithGeometry(
            x ?? control.X, y ?? control.Y, width ?? control.Width, height ?? control.Height));

    public StudioProject SetControlProperty(StudioProject project, string id, string name, string value) =>
        ChangeControl(project, id, control =>
        {
            var definition = _widgets.GetRequired(control.WidgetTypeId);
            if (!definition.Properties.Any(property => property.Id == name))
            {
                throw new ArgumentException($"Widget type '{control.WidgetTypeId}' has no property '{name}'.");
            }

            return control.WithProperty(name, value);
        });

    /// <summary>Assigns (or clears, with an empty name) the handler for a control event.</summary>
    public StudioProject SetControlEvent(StudioProject project, string id, string eventId, string? handlerName) =>
        ChangeControl(project, id, control => control.WithEvent(eventId, handlerName));

    public (StudioProject Project, string Id) AddComponent(
        StudioProject project, string componentTypeId, string? id = null)
    {
        ArgumentNullException.ThrowIfNull(project);
        var newId = id ?? NextId(project, componentTypeId.Replace('-', '_'), "_0");
        var component = _components.CreateComponent(newId, componentTypeId);
        return (Validate(Rebuild(project, components: [.. project.Components, component])), newId);
    }

    public StudioProject RemoveComponent(StudioProject project, string id)
    {
        FindComponent(project, id);
        return Validate(Rebuild(project, components: project.Components.Where(c => c.Id != id).ToArray()));
    }

    public StudioProject SetComponentProperty(StudioProject project, string id, string name, string value) =>
        ChangeComponent(project, id, component =>
        {
            var definition = _components.GetRequired(component.ComponentTypeId);
            if (!definition.Properties.Any(property => property.Id == name))
            {
                throw new ArgumentException($"Component type '{component.ComponentTypeId}' has no property '{name}'.");
            }

            return component.WithProperty(name, value);
        });

    public StudioProject SetComponentEvent(StudioProject project, string id, string eventId, string? handlerName) =>
        ChangeComponent(project, id, component => component.WithEvent(eventId, handlerName));

    public StudioProject SetFormTitle(StudioProject project, string title) =>
        Validate(Rebuild(project, formTitle: title));

    private StudioProject ChangeControl(
        StudioProject project, string id, Func<DesignerControl, DesignerControl> change)
    {
        FindControl(project, id);
        return Validate(Rebuild(project, controls: project.Controls.Select(c => c.Id == id ? change(c) : c).ToArray()));
    }

    private StudioProject ChangeComponent(
        StudioProject project, string id, Func<DesignerNonVisualComponent, DesignerNonVisualComponent> change)
    {
        FindComponent(project, id);
        return Validate(Rebuild(project, components: project.Components.Select(c => c.Id == id ? change(c) : c).ToArray()));
    }

    private static DesignerControl FindControl(StudioProject project, string id) =>
        project.Controls.FirstOrDefault(c => c.Id == id) ??
        throw new KeyNotFoundException($"No control with id '{id}'.");

    private static DesignerNonVisualComponent FindComponent(StudioProject project, string id) =>
        project.Components.FirstOrDefault(c => c.Id == id) ??
        throw new KeyNotFoundException($"No component with id '{id}'.");

    private static string NextId(StudioProject project, string typeId, string separator = "-0") =>
        DesignerClipboard.NextId(
            typeId + separator,
            project.Controls.Select(c => c.Id).Concat(project.Components.Select(c => c.Id)));

    private static StudioProject Rebuild(
        StudioProject project,
        IEnumerable<DesignerControl>? controls = null,
        IEnumerable<DesignerNonVisualComponent>? components = null,
        string? formTitle = null) =>
        new(
            project.Name,
            project.TargetProfileId,
            formTitle ?? project.FormTitle,
            controls ?? project.Controls,
            project.FormTypeName,
            components ?? project.Components,
            project.FormProperties,
            project.ApplicationInfo,
            project.PlatformId);

    /// <summary>Applies the loader's full validation by saving to JSON and loading it back.</summary>
    private StudioProject Validate(StudioProject project)
    {
        try
        {
            return StudioProjectSerializer.Deserialize(
                StudioProjectSerializer.Serialize(project), _widgets, _components);
        }
        catch (InvalidDataException error)
        {
            throw new ArgumentException(error.Message, error);
        }
    }
}
