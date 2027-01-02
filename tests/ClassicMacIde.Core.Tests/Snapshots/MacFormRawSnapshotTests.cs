using System.Security.Cryptography;
using System.Text;
using ClassicMacIde.Core.Designer;
using ClassicMacIde.Core.Mac;
using ClassicMacIde.Core.Platforms.Source;
using ClassicMacIde.Core.Profiles;

namespace ClassicMacIde.Core.Tests.Snapshots;

public sealed class MacFormRawSnapshotTests
{
    [Fact]
    public void MacintoshFormFilesMatchRawRecord()
    {
        var folder = Environment.GetEnvironmentVariable("CMS_MAC_RAW");
        if (string.IsNullOrWhiteSpace(folder))
            return;

        var work = Directory.CreateTempSubdirectory("cms-mac-raw-");
        try
        {
            var components = ClassicMacNonVisualComponentCatalog.CreateRegistry();
            var lines = Cases(components)
                .SelectMany(testCase => GenerateRecords(work.FullName, components, testCase.Name, testCase.Components))
                .Order(StringComparer.Ordinal)
                .ToArray();

            var record = Path.Combine(folder, "mac-form.raw.txt");
            if (!File.Exists(record))
            {
                Directory.CreateDirectory(folder);
                File.WriteAllText(record, string.Join('\n', lines) + "\n", Encoding.UTF8);
                return;
            }

            var expected = File.ReadAllLines(record);
            Assert.Equal(expected, lines);
        }
        finally
        {
            work.Delete(recursive: true);
        }
    }

    private static IEnumerable<(string Name, DesignerNonVisualComponent[] Components)> Cases(
        DesignerNonVisualComponentRegistry registry)
    {
        var file = registry.CreateComponent("TextFile", "file-access").WithEvent("OnError", "FileError");
        var customFile = registry.CreateComponent("DataFile", "file-access")
            .WithProperty("openPrompt", "Open \"data\":")
            .WithProperty("savePrompt", "Write \\backup:")
            .WithProperty("defaultName", "New data")
            .WithProperty("fileType", "DATA")
            .WithEvent("OnError", "DataFileError");
        var modem = registry.CreateComponent("ModemPort", "serial-port")
            .WithEvent("OnDataAvailable", "ModemDataAvailable");
        var printer = registry.CreateComponent("PrinterPort", "serial-port")
            .WithProperty("port", "Printer")
            .WithProperty("baud", "19200")
            .WithProperty("dataBits", "7")
            .WithProperty("parity", "Even")
            .WithProperty("stopBits", "2")
            .WithProperty("flowControl", "Hardware")
            .WithEvent("OnError", "PrinterError");
        var defaultTransfer = registry.CreateComponent("SendText", "protocol-transfer")
            .WithProperty("serialPortId", modem.Id)
            .WithEvent("OnError", "TransferError");
        var customTransfer = registry.CreateComponent("SendData", "protocol-transfer")
            .WithProperty("serialPortId", printer.Id)
            .WithProperty("protocol", "Zmodem")
            .WithProperty("timeoutSeconds", "28")
            .WithProperty("fileName", "BACKUP.DAT")
            .WithEvent("OnProgress", "TransferProgress")
            .WithEvent("OnComplete", "TransferComplete");
        var menu = registry.CreateComponent("FileMenuOpen", "menu-item")
            .WithProperty("caption", "Open")
            .WithProperty("shortcut", "O")
            .WithEvent("OnClick", "OpenMenuItem");
        var alert = registry.CreateComponent("Confirm", "alert")
            .WithProperty("kind", "Caution")
            .WithProperty("buttons", "OkCancel");
        var timer = registry.CreateComponent("Poll", "timer")
            .WithProperty("intervalMs", "250")
            .WithEvent("OnTimer", "PollTimer");
        var preferences = registry.CreateComponent("Options", "preferences")
            .WithProperty("settings", "volume:int:5;name:string:Guest;sound:bool:true");

        yield return ("empty", []);
        yield return ("file-only", [file]);
        yield return ("one-port", [modem, defaultTransfer, file]);
        yield return ("two-ports", [customFile, modem, menu, printer, customTransfer, defaultTransfer, file, alert, timer, preferences]);
        yield return ("standard-menus", [registry.CreateComponent("Menus", "standard-menus"), alert]);
    }

    private static string[] GenerateRecords(
        string root,
        DesignerNonVisualComponentRegistry components,
        string name,
        DesignerNonVisualComponent[] formComponents)
    {
        var widgets = ClassicMacWidgetCatalog.CreateRegistry();
        var profile = MacTargetProfiles.All.Single(p => p.Id == "mac-se-68k");
        GeneratedMacForm Generate() => MacFormCodeGenerator.Generate(
            profile, "RawForm", "Raw form", "MainForm",
            name == "empty" ? [] : [widgets.CreateControl("button1", "button", 12, 12)],
            widgets, formComponents, components);

        var directory = Path.Combine(root, name);
        var written = MacProjectSourceWriter.WriteGeneratedFiles(Generate(), directory);
        Assert.Equal(["designer_form.c", "designer_form.h", "designer_form.r", "CMakeLists.txt"], written);

        var fresh = RecordFiles(directory, name + "/fresh");
        File.AppendAllText(Path.Combine(directory, "main.c"), "\n/* preserve main */\n");
        File.AppendAllText(Path.Combine(directory, "user_events.c"), "\n/* preserve events */\n");
        var beforeRepeat = RecordFiles(directory, name + "/repeat");

        Assert.Empty(MacProjectSourceWriter.WriteGeneratedFiles(Generate(), directory));
        var repeat = RecordFiles(directory, name + "/repeat");
        Assert.Equal(beforeRepeat, repeat);
        return [.. fresh, .. repeat];
    }

    private static string[] RecordFiles(string directory, string prefix) =>
        Directory.EnumerateFiles(directory)
            .Order(StringComparer.Ordinal)
            .Select(path =>
            {
                var bytes = File.ReadAllBytes(path);
                return FormattableString.Invariant(
                    $"{prefix}/{Path.GetFileName(path)} {bytes.Length} {Convert.ToHexString(SHA256.HashData(bytes))}");
            })
            .ToArray();
}
