namespace ClassicMacIde.Core.Ide;

public enum FloppyDriveType
{
    Auto,
    ThreeAndHalfDd,
    ThreeAndHalfHd,
    FiveAndQuarterDd,
    FiveAndQuarterHd,
}

public sealed record FloppyHardwareSettings
{
    public string GreaseweazlePort { get; init; } = "";
    public string GreaseweazleDrive { get; init; } = "A";
    public int GreaseweazleRetries { get; init; } = 3;
    public bool GreaseweazleDoubleStep { get; init; }
    public bool GreaseweazlePreErase { get; init; }
    public bool GreaseweazleVerify { get; init; } = true;
    public bool GreaseweazleCheckSpeed { get; init; } = true;
    public int GreaseweazleExpectedRpm { get; init; } = 300;
    public IReadOnlyDictionary<string, FloppyDriveType> GreaseweazleDriveTypes { get; init; } = new Dictionary<string, FloppyDriveType>();
    public string GreaseweazleDensitySelect { get; init; } = "";
    public int CommodoreDevice { get; init; } = 8;
    public string CommodoreTransfer { get; init; } = "auto";
    public bool CommodoreVerify { get; init; } = true;
    public int CommodoreRetries { get; init; } = 3;
    public bool CommodoreReset { get; init; }
    public bool CommodoreFormat { get; init; }

    public static IReadOnlyList<string> Drives { get; } = ["A", "B", "0", "1", "2"];
    public static IReadOnlyList<string> TransferModes { get; } = ["auto", "original", "serial1", "serial2"];

    public FloppyHardwareSettings Normalized() => this with
    {
        GreaseweazlePort = GreaseweazlePort?.Trim() ?? "",
        GreaseweazleDrive = Drives.Contains(GreaseweazleDrive) ? GreaseweazleDrive : "A",
        GreaseweazleRetries = Math.Clamp(GreaseweazleRetries, 0, 10),
        GreaseweazleExpectedRpm = GreaseweazleExpectedRpm == 360 ? 360 : 300,
        GreaseweazleDriveTypes = (GreaseweazleDriveTypes ?? new Dictionary<string, FloppyDriveType>())
            .Where(item => Drives.Contains(item.Key) && Enum.IsDefined(item.Value))
            .ToDictionary(item => item.Key, item => item.Value, StringComparer.Ordinal),
        GreaseweazleDensitySelect = GreaseweazleDensitySelect is "H" or "L" ? GreaseweazleDensitySelect : "",
        CommodoreDevice = Math.Clamp(CommodoreDevice, 8, 11),
        CommodoreRetries = Math.Clamp(CommodoreRetries, 0, 10),
        CommodoreTransfer = TransferModes.Contains(CommodoreTransfer) ? CommodoreTransfer : "auto",
    };
}
