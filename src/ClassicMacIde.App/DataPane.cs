using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using ClassicMacIde.Core.Data;
using ClassicMacIde.Core.Platforms;

namespace ClassicMacIde.App;

/// <summary>
/// The Data tab: spreadsheet-like game data tables (monsters, items, quiz questions, pay tables) with a typed schema,
/// enums, references and flags, exported as portable C structs, binary blobs, CSV or Mac resources.
/// </summary>
internal sealed class DataPane : IEditorPane
{
    private bool BigEndianData => (ClassicMacIde.Core.Platforms.RetroPlatformCatalog.FindBuiltIn(_host.AssetPlatformId)
        as ClassicMacIde.Core.Platforms.Source.SourceRetroPlatform)?.BigEndianData == true ||
        ClassicMacIde.Core.Platforms.RetroPlatformCatalog.FindBuiltIn(_host.AssetPlatformId) is ClassicMacIde.Core.Platforms.IMacShell;

    private readonly IEditorHost _host;

    public string Id => EditorIds.Data;

    public IReadOnlyList<string> Extensions { get; } = [".cmdata"];

    public TabItem Tab { get; }

    public bool Shows(EditorLayout layout) => layout.Data;

    /// <summary>False when the project has game data that the editor did not load.</summary>
    public bool GameDataLoaded => GameDataPath is not { } path ||
        string.Equals(path, _loadedPath, StringComparison.OrdinalIgnoreCase);

    /// <summary>Called before a project's assets are read: no game data is loaded yet.</summary>
    public void Forget() => _loadedPath = null;

    /// <summary>A grid row; WPF binds cells through the indexer onto the model row.</summary>
    private sealed class DataRowView(List<string> cells)
    {
        public string this[int index]
        {
            get => cells[index];
            set => cells[index] = value;
        }
    }

    private DataSet _document = DataSet.CreateSample();
    private string? _loadedPath;
    private readonly ComboBox _tableBox;
    private readonly DataGrid _grid;
    private readonly ListBox _columnList;
    private readonly ListBox _enumList;
    private readonly TextBox _tableNameBox;
    private readonly TextBox _status;
    private readonly TextBox _colName;
    private readonly ComboBox _colType;
    private readonly TextBox _colMin;
    private readonly TextBox _colMax;
    private readonly TextBox _colExtra;
    private readonly CheckBox _colKey;
    private readonly TextBox _enumName;
    private readonly TextBox _enumMembers;
    private bool _updating;

    public DataPane(IEditorHost host)
    {
        _host = host;
        _tableBox = new ComboBox { MinWidth = 140, Margin = new Thickness(4) };
        _tableNameBox = new TextBox { Width = 110, Margin = new Thickness(4), ToolTip = "Table name (a C identifier)" };
        _grid = new DataGrid { AutoGenerateColumns = false, CanUserAddRows = false, CanUserDeleteRows = false, SelectionUnit = DataGridSelectionUnit.FullRow, Margin = new Thickness(8) };
        _status = new TextBox { IsReadOnly = true, BorderThickness = new Thickness(0), Margin = new Thickness(8, 2, 8, 2), Background = System.Windows.Media.Brushes.Transparent };
        _status.SetResourceReference(Control.ForegroundProperty, "Theme.MutedText");

        Button Make(string text, RoutedEventHandler handler)
        {
            var button = new Button { Content = text, Margin = new Thickness(2), Padding = new Thickness(8, 2, 8, 2) };
            button.Click += handler;
            return button;
        }

        var toolbar = new WrapPanel { Margin = new Thickness(4) };
        foreach (UIElement element in new UIElement[]
        {
            _tableBox, _tableNameBox,
            Make("Rename", (_, _) => RenameDataTable()),
            Make("New table", (_, _) => { var t = new DataTable { Name = UniqueName("table", _document.Tables.Select(x => x.Name)) }; t.Columns.Add(new DataColumn { Name = "id", Type = DataColumnType.Int16 }); _document.Tables.Add(t); BindDataSet(t); }),
            Make("Delete table", (_, _) => { if (CurrentDataTable is { } t) { _document.Tables.Remove(t); BindDataSet(null); } }),
            Make("Add row", (_, _) => { if (CurrentDataTable is { } t) { t.AddRow(_document); RebindGrid(); } }),
            Make("Delete row", (_, _) => DataRowOp((t, i) => t.RemoveRow(i), keep: false)),
            Make("Row up", (_, _) => DataRowOp((t, i) => t.MoveRow(i, i - 1), -1)),
            Make("Row down", (_, _) => DataRowOp((t, i) => t.MoveRow(i, i + 1), 1)),
            Make("Validate", async (sender, _) => await ValidateDataAsync((Button)sender)),
            Make("Save", (_, _) => DataFile(".cmdata", path => { _document.Save(path); _host.MarkAssetSaved(path, Id, () => _document.ToJson()); return "Saved " + Path.GetFileName(path); }, useGameSource: true)),
            Make("Load", (_, _) => LoadData()),
            Make("Sample", (_, _) => { _loadedPath = null; _document = DataSet.CreateSample(); BindDataSet(null); }),
            Make("Import CSV", (_, _) => DataFile(".csv", path => { DataTableExporters.ImportCsv(_document, CurrentDataTable!, File.ReadAllText(path)); RebindGrid(); return "Imported " + Path.GetFileName(path); }, CurrentDataTable?.Name)),
            Make("Export CSV", (_, _) => DataFile(".csv", path => { File.WriteAllText(path, DataTableExporters.ToCsv(CurrentDataTable!)); return "Wrote " + Path.GetFileName(path); }, CurrentDataTable?.Name)),
            Make("Export C", (_, _) => DataFile(".data.h", path => { File.WriteAllText(path, IsDepotData ? DepotLevelPack.Export(_document) : DataTableExporters.ToC(_document, DataCExportOptions.For(_host.AssetPlatformId))); return "Wrote " + Path.GetFileName(path); }, "data", useGameSource: true)),
            Make("Export binary", (_, _) => DataFile(".bin", path => { File.WriteAllBytes(path, DataTableExporters.ToBinary(_document, CurrentDataTable!.Name, bigEndian: BigEndianData)); return "Wrote " + Path.GetFileName(path) + (BigEndianData ? " (big endian)" : " (little endian)"); }, CurrentDataTable?.Name)),
            Make("Export Mac resource", (_, _) => DataFile(".r", path => { var n = CurrentDataTable!.Name; File.WriteAllText(path, DataTableExporters.ToMacTemplate(_document, n, 128) + "\r\n" + DataTableExporters.ToMacResourceData(_document, n, "DATA", 128)); return "Wrote " + Path.GetFileName(path); }, CurrentDataTable?.Name)),
        })
        {
            toolbar.Children.Add(element);
        }

        _tableBox.SelectionChanged += (_, _) => { if (!_updating) { BindTable(); } };

        // schema panel
        _columnList = new ListBox { MinHeight = 110, MaxHeight = 200 };
        _columnList.SelectionChanged += (_, _) => LoadColumnForm();
        _colName = new TextBox { Margin = new Thickness(0, 2, 0, 2) };
        _colType = new ComboBox { ItemsSource = Enum.GetValues<DataColumnType>(), Margin = new Thickness(0, 2, 0, 2) };
        _colMin = new TextBox { Margin = new Thickness(0, 2, 0, 2), ToolTip = "Minimum (integers)" };
        _colMax = new TextBox { Margin = new Thickness(0, 2, 0, 2), ToolTip = "Maximum (integers)" };
        _colExtra = new TextBox { Margin = new Thickness(0, 2, 0, 2), ToolTip = "String: length (0 = pointer). Enum: enum name. Reference: table name. Flags: names separated by commas." };
        _colKey = new CheckBox { Content = "Key column (#define names)", Margin = new Thickness(0, 2, 0, 2) };
        var schema = new StackPanel { Width = 250, Margin = new Thickness(8) };
        schema.Children.Add(new TextBlock { Text = "Columns", FontWeight = FontWeights.SemiBold });
        schema.Children.Add(_columnList);
        var columnButtons = new WrapPanel();
        foreach (var button in new[]
        {
            Make("Add", (_, _) => { if (CurrentDataTable is { } t) { t.AddColumn(new DataColumn { Name = UniqueName("col", t.Columns.Select(c => c.Name)), Type = DataColumnType.Int16 }, _document); BindTable(t.Columns.Count - 1); } }),
            Make("Remove", (_, _) => { if (CurrentDataTable is { } t && _columnList.SelectedIndex >= 0) { t.RemoveColumn(_columnList.SelectedIndex); BindTable(); } }),
            Make("Up", (_, _) => MoveDataColumn(-1)),
            Make("Down", (_, _) => MoveDataColumn(1)),
            Make("Apply", (_, _) => ApplyColumnForm()),
        })
        {
            columnButtons.Children.Add(button);
        }

        schema.Children.Add(columnButtons);
        foreach (var (label, box) in new (string, UIElement)[] { ("Name", _colName), ("Type", _colType), ("Min", _colMin), ("Max", _colMax), ("Length / enum / table / flags", _colExtra) })
        {
            schema.Children.Add(new TextBlock { Text = label, Margin = new Thickness(0, 4, 0, 0) });
            schema.Children.Add(box);
        }

        schema.Children.Add(_colKey);

        _enumList = new ListBox { MinHeight = 70, MaxHeight = 120 };
        _enumName = new TextBox { Margin = new Thickness(0, 2, 0, 2) };
        _enumMembers = new TextBox { Margin = new Thickness(0, 2, 0, 2), ToolTip = "Members separated by commas; the value of a member is its position." };
        _enumList.SelectionChanged += (_, _) =>
        {
            if (_enumList.SelectedItem is DataEnum item)
            {
                _enumName.Text = item.Name;
                _enumMembers.Text = string.Join(", ", item.Members);
            }
        };
        schema.Children.Add(new TextBlock { Text = "Enums", FontWeight = FontWeights.SemiBold, Margin = new Thickness(0, 10, 0, 0) });
        schema.Children.Add(_enumList);
        schema.Children.Add(_enumName);
        schema.Children.Add(_enumMembers);
        var enumButtons = new WrapPanel();
        enumButtons.Children.Add(Make("Set enum", (_, _) => SetDataEnum()));
        enumButtons.Children.Add(Make("Remove enum", (_, _) => { if (_enumList.SelectedItem is DataEnum item) { _document.Enums.Remove(item); BindTable(); } }));
        schema.Children.Add(enumButtons);

        var layout = new DockPanel();
        DockPanel.SetDock(toolbar, Dock.Top);
        layout.Children.Add(toolbar);
        DockPanel.SetDock(_status, Dock.Bottom);
        layout.Children.Add(_status);
        var side = new ScrollViewer { Content = schema, VerticalScrollBarVisibility = ScrollBarVisibility.Auto };
        DockPanel.SetDock(side, Dock.Left);
        layout.Children.Add(side);
        layout.Children.Add(_grid);

        Tab = new TabItem { Header = "Data", Content = layout };
        BindDataSet(null);
    }

    private DataTable? CurrentDataTable => _tableBox?.SelectedItem as DataTable;

    private static string UniqueName(string stem, IEnumerable<string> existing)
    {
        var used = existing.ToHashSet();
        for (var i = 1; ; i++)
        {
            if (!used.Contains(stem + i))
            {
                return stem + i;
            }
        }
    }

    private void SetDataStatus(string text) => _status.Text = text;

    private void BindDataSet(DataTable? select)
    {
        _updating = true;
        _tableBox.ItemsSource = null;
        _tableBox.DisplayMemberPath = nameof(DataTable.Name);
        _tableBox.ItemsSource = _document.Tables;
        _tableBox.SelectedItem = select ?? _document.Tables.FirstOrDefault();
        _updating = false;
        BindTable();
    }

    private void BindTable(int selectColumn = -1)
    {
        var table = CurrentDataTable;
        _tableNameBox.Text = table?.Name ?? "";
        _enumList.ItemsSource = null;
        _enumList.DisplayMemberPath = nameof(DataEnum.Name);
        _enumList.ItemsSource = _document.Enums;
        _columnList.ItemsSource = table?.Columns.Select(column => $"{column.Name} : {column.Type}").ToList();
        if (table is not null && table.Columns.Count > 0)
        {
            _columnList.SelectedIndex = Math.Clamp(selectColumn, 0, table.Columns.Count - 1);
        }

        RebindGrid();
        LoadColumnForm();
    }

    private void RebindGrid()
    {
        var grid = _grid;
        grid.CommitEdit(DataGridEditingUnit.Row, true);
        grid.Columns.Clear();
        grid.ItemsSource = null;
        if (CurrentDataTable is not { } table)
        {
            return;
        }

        for (var c = 0; c < table.Columns.Count; c++)
        {
            var column = table.Columns[c];
            var binding = new Binding($"[{c}]") { Mode = BindingMode.TwoWay, UpdateSourceTrigger = UpdateSourceTrigger.LostFocus };
            IEnumerable<string>? choices = column.Type switch
            {
                DataColumnType.Bool => ["false", "true"],
                DataColumnType.Enum => _document.FindEnum(column.EnumName)?.Members,
                _ => null,
            };
            DataGridColumn gridColumn = choices is null
                ? new DataGridTextColumn { Binding = binding }
                : new DataGridComboBoxColumn { ItemsSource = choices.ToList(), SelectedItemBinding = binding };
            gridColumn.Header = column.Name;
            grid.Columns.Add(gridColumn);
        }

        grid.ItemsSource = table.Rows.Select(row => new DataRowView(row)).ToList();
        SetDataStatus($"{table.Name}: {table.Rows.Count} rows, {table.Columns.Count} columns.");
    }

    private void DataRowOp(Action<DataTable, int> operation, int shift = 0, bool keep = true)
    {
        var index = _grid.SelectedIndex;
        if (CurrentDataTable is not { } table || index < 0)
        {
            return;
        }

        _grid.CommitEdit(DataGridEditingUnit.Row, true);
        operation(table, index);
        RebindGrid();
        if (keep && index + shift >= 0 && index + shift < table.Rows.Count)
        {
            _grid.SelectedIndex = index + shift;
        }
    }

    private void RenameDataTable()
    {
        if (CurrentDataTable is not { } table)
        {
            return;
        }

        var name = _tableNameBox.Text.Trim();
        if (!DataSet.IsIdentifier(name) || _document.Tables.Any(other => other != table && other.Name == name))
        {
            SetDataStatus("A table name must be a unique C identifier.");
            return;
        }

        foreach (var column in _document.Tables.SelectMany(t => t.Columns).Where(c => c.Type == DataColumnType.Reference && c.TargetTable == table.Name))
        {
            column.TargetTable = name;
        }

        table.Name = name;
        BindDataSet(table);
    }

    private void MoveDataColumn(int delta)
    {
        var index = _columnList.SelectedIndex;
        if (CurrentDataTable is { } table && index >= 0 && index + delta >= 0 && index + delta < table.Columns.Count)
        {
            table.MoveColumn(index, index + delta);
            BindTable(index + delta);
        }
    }

    private void LoadColumnForm()
    {
        var index = _columnList.SelectedIndex;
        if (CurrentDataTable is not { } table || index < 0 || index >= table.Columns.Count)
        {
            _colName.Text = _colMin.Text = _colMax.Text = _colExtra.Text = "";
            return;
        }

        var column = table.Columns[index];
        _colName.Text = column.Name;
        _colType.SelectedItem = column.Type;
        _colMin.Text = column.Min?.ToString() ?? "";
        _colMax.Text = column.Max?.ToString() ?? "";
        _colKey.IsChecked = table.KeyColumn == column.Name;
        _colExtra.Text = column.Type switch
        {
            DataColumnType.String => column.StringLength.ToString(),
            DataColumnType.Enum => column.EnumName ?? "",
            DataColumnType.Reference => column.TargetTable ?? "",
            DataColumnType.Flags => string.Join(", ", column.FlagNames),
            _ => "",
        };
    }

    private void ApplyColumnForm()
    {
        var index = _columnList.SelectedIndex;
        if (CurrentDataTable is not { } table || index < 0)
        {
            return;
        }

        var column = table.Columns[index];
        var wasKey = table.KeyColumn == column.Name;
        var newType = (DataColumnType)_colType.SelectedItem;
        column.Name = _colName.Text.Trim();
        column.Min = DataSet.TryParseInteger(_colMin.Text, out var min) ? min : null;
        column.Max = DataSet.TryParseInteger(_colMax.Text, out var max) ? max : null;
        var extra = _colExtra.Text.Trim();
        column.StringLength = newType == DataColumnType.String && int.TryParse(extra, out var length) ? Math.Max(0, length) : 0;
        column.EnumName = newType == DataColumnType.Enum ? extra : null;
        column.TargetTable = newType == DataColumnType.Reference ? extra : null;
        column.FlagNames = newType == DataColumnType.Flags ? extra.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries).ToList() : [];
        if (newType != column.Type)
        {
            column.Type = newType;
            foreach (var row in table.Rows)
            {
                row[index] = DataTable.DefaultCell(column, _document);
            }
        }

        if (_colKey.IsChecked == true)
        {
            table.KeyColumn = column.Name;
        }
        else if (wasKey)
        {
            table.KeyColumn = null;
        }

        BindTable(index);
    }

    private void SetDataEnum()
    {
        var name = _enumName.Text.Trim();
        var members = _enumMembers.Text.Split(',', StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries).ToList();
        if (!DataSet.IsIdentifier(name) || members.Count == 0)
        {
            SetDataStatus("An enum needs a C identifier name and at least one member.");
            return;
        }

        var item = _document.FindEnum(name);
        if (item is null)
        {
            _document.Enums.Add(new DataEnum { Name = name, Members = members });
        }
        else
        {
            item.Members = members;
        }

        BindTable(_columnList.SelectedIndex);
    }

    private bool IsDepotData =>
        string.Equals(Path.GetFileName(_loadedPath), "depot.cmdata", StringComparison.OrdinalIgnoreCase) &&
        string.Equals(_loadedPath, GameDataPath, StringComparison.OrdinalIgnoreCase);

    private async Task ValidateDataAsync(Button button)
    {
        if (!IsDepotData)
        {
            ShowDataIssues();
            return;
        }

        _grid.CommitEdit(DataGridEditingUnit.Row, true);
        var source = _loadedPath;
        var snapshot = _document.ToJson();
        button.IsEnabled = false;
        SetDataStatus("Checking puzzle levels...");
        try
        {
            var results = await Task.Run(() => DepotLevelPack.Check(DataSet.FromJson(snapshot)).ToArray());
            if (!string.Equals(source, _loadedPath, StringComparison.OrdinalIgnoreCase)) return;

            if (!string.Equals(snapshot, _document.ToJson(), StringComparison.Ordinal))
            {
                SetDataStatus("Levels changed during the check. Validate again.");
                return;
            }

            var issue = results.FirstOrDefault(level => level.ShortestMoves is null);
            SetDataStatus(issue is null ? $"{results.Length} levels solved." :
                issue.LimitReached ? $"{issue.Name}: search limit reached." : $"{issue.Name}: no solution.");
        }
        catch (InvalidDataException error)
        {
            if (string.Equals(source, _loadedPath, StringComparison.OrdinalIgnoreCase))
                SetDataStatus(error.Message);
        }
        finally
        {
            button.IsEnabled = true;
        }
    }

    private void ShowDataIssues()
    {
        _grid.CommitEdit(DataGridEditingUnit.Row, true);
        var issues = _document.Validate();
        SetDataStatus(issues.Count == 0 ? "No problems found." : $"{issues.Count} problem(s). First: {issues[0]}  |  " + string.Join("  |  ", issues.Skip(1).Take(4)));
    }

    /// <summary>Runs a file action for the project's assets folder, reporting problems in the status line.</summary>
    public string? GameDataPath
    {
        get
        {
            if (_host.ProjectFolder is not { } directory)
            {
                return null;
            }

            return new[] { "hcm.cmdata", "depot.cmdata", "touchline.cmdata", "harbor.cmdata", "game.cmdata" }
                .Select(name => GameWorkspace.FindData(directory, _host.SourceFolder, name))
                .FirstOrDefault(path => path is not null);
        }
    }

    public void Open(string path)
    {
        _document = DataSet.FromJson(_host.ReadAsset(path, Id));
        _host.TrackAsset(path, Id, () => _document.ToJson());
        _loadedPath = path;
        BindDataSet(null);
        _host.Show(Id);
        SetDataStatus("Loaded " + Path.GetFileName(path));
    }

    private void LoadData()
    {
        var source = GameDataPath;
        DataFile(".cmdata", path =>
        {
            _document = DataSet.Load(path);
            _loadedPath = source;
            BindDataSet(null);
            return "Loaded " + Path.GetFileName(path);
        }, loadPath: source);
    }

    private void DataFile(string extension, Func<string, string> action, string? name = null, bool useGameSource = false, string? loadPath = null)
    {
        if (_host.AssetsDirectory is not { } directory)
        {
            SetDataStatus("Open or save a project first; assets are stored beside it.");
            return;
        }

        try
        {
            _grid.CommitEdit(DataGridEditingUnit.Row, true);
            string path;
            if (loadPath is not null)
            {
                path = loadPath;
            }
            else if (useGameSource && GameDataPath is { } source &&
                     string.Equals(source, _loadedPath, StringComparison.OrdinalIgnoreCase))
            {
                path = extension == ".cmdata"
                    ? source
                    : Path.Combine(Path.GetFileName(source) == "hcm.cmdata"
                        ? Path.Combine(_host.ProjectFolder!, _host.SourceFolder)
                        : Path.GetDirectoryName(source)!, Path.GetFileNameWithoutExtension(source) + "_data.h");
            }
            else
            {
                Directory.CreateDirectory(directory);
                path = GameWorkspace.ResolveAssetPath(directory, (name ?? "data") + extension);
            }
            SetDataStatus(action(path));
        }
        catch (Exception exception) when (exception is IOException or InvalidDataException or ArgumentException or NullReferenceException or UnauthorizedAccessException)
        {
            SetDataStatus("Failed: " + exception.Message);
        }
    }
}
