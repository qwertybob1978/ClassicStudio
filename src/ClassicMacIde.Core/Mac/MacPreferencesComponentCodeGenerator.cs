using System.Globalization;
using System.Text;
using System.Text.RegularExpressions;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Generation;

namespace ClassicMacIde.Core.Mac;

/// <summary>
/// The Preferences component: a struct of typed settings that is loaded from and
/// saved to a file in the System Folder's Preferences folder (the application's
/// folder on System 6). Settings are declared as <c>name:type:default</c> entries
/// separated by semicolons, where type is <c>int</c>, <c>bool</c> or <c>string</c>.
/// </summary>
public sealed partial class MacPreferencesComponentCodeGenerator : MacNonVisualComponentCodeGenerator
{
    private const int StringCapacity = 64;

    public override string ComponentTypeId => "preferences";

    /// <summary>One declared setting.</summary>
    public sealed record Setting(string Name, string Type, string Default);

    /// <summary>Parses and validates the <c>settings</c> property.</summary>
    public static IReadOnlyList<Setting> ParseSettings(string? text)
    {
        var settings = new List<Setting>();
        foreach (var entry in (text ?? string.Empty).Split(';', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries))
        {
            var parts = entry.Split(':', 3, StringSplitOptions.TrimEntries);
            if (parts.Length < 2 || !IdentifierPattern().IsMatch(parts[0]))
            {
                throw new ArgumentException($"Preference setting '{entry}' must look like name:type[:default].");
            }

            var type = parts[1].ToLowerInvariant();
            var value = parts.Length == 3 ? parts[2] : string.Empty;
            switch (type)
            {
                case "int":
                    if (value.Length == 0)
                    {
                        value = "0";
                    }

                    if (!int.TryParse(value, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out _))
                    {
                        throw new ArgumentException($"Preference '{parts[0]}' needs an integer default.");
                    }

                    break;
                case "bool":
                    if (value.Length == 0)
                    {
                        value = "false";
                    }

                    if (!bool.TryParse(value, out _))
                    {
                        throw new ArgumentException($"Preference '{parts[0]}' needs a true or false default.");
                    }

                    break;
                case "string":
                    if (value.Length >= StringCapacity || value.Any(c => c < 0x20 || c > 0x7e || c == '"' || c == '\\'))
                    {
                        throw new ArgumentException(
                            $"Preference '{parts[0]}' default must be printable ASCII without quotes or backslashes, under {StringCapacity} characters.");
                    }

                    break;
                default:
                    throw new ArgumentException($"Preference '{parts[0]}' has unknown type '{parts[1]}' (use int, bool or string).");
            }

            if (settings.Any(setting => setting.Name == parts[0]))
            {
                throw new ArgumentException($"Preference '{parts[0]}' is declared twice.");
            }

            settings.Add(new Setting(parts[0], type, value));
        }

        if (settings.Count == 0)
        {
            throw new ArgumentException("A Preferences component needs at least one setting.");
        }

        return settings;
    }

    private static string FileName(MacNonVisualComponentCodeGenerationContext context)
    {
        var name = context.Component.Properties.GetValueOrDefault("fileName");
        return string.IsNullOrWhiteSpace(name) ? "Application Prefs" : name.Trim();
    }

    /// <summary>Validates the component's properties; called by the form generator.</summary>
    public static void Validate(DesignerNonVisualComponent component)
    {
        ParseSettings(component.Properties.GetValueOrDefault("settings"));
        var name = component.Properties.GetValueOrDefault("fileName") ?? "Application Prefs";
        if (name.Length is 0 or > 31 || name.Any(c => c < 0x20 || c > 0x7e || c is ':' or '"' or '\\'))
        {
            throw new ArgumentException("The preferences file name must be 1 to 31 printable characters without colons or quotes.");
        }
    }

    private static string Fields(IReadOnlyList<Setting> settings)
    {
        var text = new CodeWriter(Environment.NewLine);
        foreach (var setting in settings)
        {
            text.AppendInvariantLine(setting.Type switch
            {
                "int" => $"    long {setting.Name};",
                "bool" => $"    unsigned char {setting.Name};",
                _ => $"    char {setting.Name}[{StringCapacity}];",
            });
        }

        return text.ToString();
    }

    public override void AppendHeaderDeclarations(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        var id = context.Component.Id;
        var settings = ParseSettings(context.Component.Properties.GetValueOrDefault("settings"));
        var writer = new CodeWriter(Environment.NewLine);
        writer.AppendInvariantLine($"/** Settings of preferences component '{id}'. Change fields directly, then call MacStudioPrefsSave{id}(). */");
        writer.AppendLine("typedef struct");
        writer.AppendLine("{");
        writer.Append(Fields(settings));
        writer.AppendInvariantLine($"}} MacStudioPrefs{id}Data;");
        writer.AppendInvariantLine($"extern MacStudioPrefs{id}Data gMacStudioPrefs{id};");
        writer.AppendInvariantLine($"/** Resets every setting of '{id}' to its designed default. */");
        writer.AppendInvariantLine($"void MacStudioPrefsDefaults{id}(void);");
        writer.AppendInvariantLine($"/** Loads '{id}' from its preferences file; returns noErr, or an error with the settings left at their defaults. */");
        writer.AppendInvariantLine($"short MacStudioPrefsLoad{id}(void);");
        writer.AppendInvariantLine($"/** Saves '{id}' to its preferences file; returns noErr or an error. */");
        writer.AppendInvariantLine($"short MacStudioPrefsSave{id}(void);");
        writer.AppendLine();
        source.Append(writer.ToString());
    }

    public override void AppendSource(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        var id = context.Component.Id;
        var settings = ParseSettings(context.Component.Properties.GetValueOrDefault("settings"));
        var file = FileName(context);
        var writer = new CodeWriter(Environment.NewLine);
        writer.AppendInvariantLine($"MacStudioPrefs{id}Data gMacStudioPrefs{id};");
        writer.AppendLine();
        writer.AppendInvariantLine($"void MacStudioPrefsDefaults{id}(void)");
        writer.AppendLine("{");
        writer.AppendInvariantLine($"    memset(&gMacStudioPrefs{id}, 0, sizeof(gMacStudioPrefs{id}));");
        foreach (var setting in settings)
        {
            switch (setting.Type)
            {
                case "int":
                    writer.AppendInvariantLine($"    gMacStudioPrefs{id}.{setting.Name} = {setting.Default};");
                    break;
                case "bool":
                    writer.AppendInvariantLine($"    gMacStudioPrefs{id}.{setting.Name} = {(setting.Default.Equals("true", StringComparison.OrdinalIgnoreCase) ? 1 : 0)};");
                    break;
                default:
                    writer.AppendInvariantLine($"    strcpy(gMacStudioPrefs{id}.{setting.Name}, \"{setting.Default}\");");
                    break;
            }
        }

        writer.AppendLine("}");
        writer.AppendLine();
        source.Append(writer.ToString());

        const string resourceName = "ClassicMacIde.Mac.Runtime.mac_form_preferences.c";
        using var stream = EmbeddedSource.Open(typeof(MacPreferencesComponentCodeGenerator).Assembly, resourceName);
        using var reader = new StreamReader(stream, Encoding.UTF8, detectEncodingFromByteOrderMarks: false);
        source.Append(StrictTemplate.Render(resourceName, reader.ReadToEnd().ReplaceLineEndings(Environment.NewLine),
            new Dictionary<string, string>(StringComparer.Ordinal)
            {
                ["ID"] = id,
                ["FILE_NAME"] = file,
            }));
    }

    public override void AppendInitialization(
        StringBuilder source,
        MacNonVisualComponentCodeGenerationContext context)
    {
        var id = context.Component.Id;
        var writer = new CodeWriter(Environment.NewLine);
        writer.AppendInvariantLine($"    (void)MacStudioPrefsLoad{id}();");
        source.Append(writer.ToString());
    }

    [GeneratedRegex("^[A-Za-z][A-Za-z0-9_]{0,30}$")]
    private static partial Regex IdentifierPattern();
}
