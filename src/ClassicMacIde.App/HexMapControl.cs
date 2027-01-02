using ClassicMacIde.Core.Platforms;
using System.Globalization;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using ClassicMacIde.Core.Assets;

namespace ClassicMacIde.App;

/// <summary>What a click on the strategy map canvas does.</summary>
internal enum HexTool
{
    Terrain,
    Fill,
    Road,
    River,
    Border,
    Owner,
    Counter,
    Objective,
    Province,
    Link,
}

/// <summary>Draws and edits a <see cref="HexMap"/>: hex (or square) outlines, terrain colours, overlays, counters and provinces.</summary>
internal sealed class HexMapControl : FrameworkElement
{
    private static readonly Color[] TerrainColors =
    [
        Color.FromRgb(0xC8, 0xDC, 0x9A), Color.FromRgb(0x4E, 0x8F, 0x4E), Color.FromRgb(0xB8, 0x9B, 0x6A), Color.FromRgb(0x8A, 0x8A, 0x8A),
        Color.FromRgb(0x4A, 0x7E, 0xC8), Color.FromRgb(0xD8, 0x8A, 0x6A), Color.FromRgb(0xE6, 0xD8, 0x7A), Color.FromRgb(0x9A, 0x6A, 0xB8),
    ];

    private static readonly Color[] SideColors = [Color.FromRgb(0x20, 0x50, 0xC0), Color.FromRgb(0xC0, 0x30, 0x30), Color.FromRgb(0x30, 0x90, 0x30), Color.FromRgb(0xA0, 0x70, 0x00)];

    private HexMap _map = new("map1", MapGrid.HexPointy, 8, 6);
    private double _size = 20;
    private Cell? _linkFrom;

    public HexMap Map
    {
        get => _map;
        set
        {
            _map = value;
            InvalidateMeasure();
            InvalidateVisual();
        }
    }

    public double CellSize
    {
        get => _size;
        set
        {
            _size = Math.Clamp(value, 6, 60);
            InvalidateMeasure();
            InvalidateVisual();
        }
    }

    public HexTool Tool { get; set; }

    public int TerrainIndex { get; set; }

    public int UnitTypeIndex { get; set; }

    public int Side { get; set; }

    public int ScenarioIndex { get; set; }

    public event EventHandler? Edited;

    private static readonly double Root3 = Math.Sqrt(3);

    private Point Centre(int col, int row) => _map.Grid switch
    {
        MapGrid.HexPointy => new Point((_size * Root3 * (col + (0.5 * (row & 1)))) + (_size * Root3 / 2), (_size * 1.5 * row) + _size),
        MapGrid.HexFlat => new Point((_size * 1.5 * col) + _size, (_size * Root3 * (row + (0.5 * (col & 1)))) + (_size * Root3 / 2)),
        _ => new Point((_size * 2 * col) + _size, (_size * 2 * row) + _size),
    };

    protected override Size MeasureOverride(Size availableSize)
    {
        var far = Centre(_map.Columns, _map.Rows);
        return new Size(far.X + _size, far.Y + _size);
    }

    private StreamGeometry Outline(Point centre, double size)
    {
        var geometry = new StreamGeometry();
        using var context = geometry.Open();
        if (_map.Grid == MapGrid.Square)
        {
            context.BeginFigure(new Point(centre.X - size, centre.Y - size), true, true);
            context.LineTo(new Point(centre.X + size, centre.Y - size), true, false);
            context.LineTo(new Point(centre.X + size, centre.Y + size), true, false);
            context.LineTo(new Point(centre.X - size, centre.Y + size), true, false);
        }
        else
        {
            var offset = _map.Grid == MapGrid.HexPointy ? 30.0 : 0.0;
            for (var corner = 0; corner < 6; corner++)
            {
                var angle = (Math.PI / 180) * ((60 * corner) + offset);
                var point = new Point(centre.X + (size * Math.Cos(angle)), centre.Y + (size * Math.Sin(angle)));
                if (corner == 0)
                {
                    context.BeginFigure(point, true, true);
                }
                else
                {
                    context.LineTo(point, true, false);
                }
            }
        }

        geometry.Freeze();
        return geometry;
    }

    private static Brush Solid(Color color) => new SolidColorBrush(color);

    protected override void OnRender(DrawingContext dc)
    {
        var dpi = VisualTreeHelper.GetDpi(this).PixelsPerDip;
        dc.DrawRectangle(Brushes.White, null, new Rect(RenderSize));
        var edge = new Pen(Brushes.Black, 0.8);
        for (var row = 0; row < _map.Rows; row++)
        {
            for (var col = 0; col < _map.Columns; col++)
            {
                var centre = Centre(col, row);
                var terrain = _map.TerrainAt(col, row);
                var fill = Solid(TerrainColors[terrain % TerrainColors.Length]);
                dc.DrawGeometry(fill, edge, Outline(centre, _size));
                var owner = _map.Owner[_map.Index(col, row)];
                if (owner > 0)
                {
                    dc.DrawGeometry(null, new Pen(Solid(SideColors[(owner - 1) % SideColors.Length]), 2), Outline(centre, _size * 0.82));
                }

                var overlay = _map.OverlayAt(col, row);
                if (overlay.HasFlag(HexOverlay.Road))
                {
                    dc.DrawLine(new Pen(Brushes.SaddleBrown, 3), new Point(centre.X - (_size * 0.5), centre.Y), new Point(centre.X + (_size * 0.5), centre.Y));
                }

                if (overlay.HasFlag(HexOverlay.River))
                {
                    dc.DrawLine(new Pen(Brushes.DeepSkyBlue, 3), new Point(centre.X, centre.Y - (_size * 0.5)), new Point(centre.X, centre.Y + (_size * 0.5)));
                }

                if (overlay.HasFlag(HexOverlay.Border))
                {
                    dc.DrawGeometry(null, new Pen(Brushes.Magenta, 2) { DashStyle = DashStyles.Dash }, Outline(centre, _size * 0.95));
                }

                if (_size >= 16)
                {
                    Text(dc, _map.Terrain[terrain].Glyph, new Point(centre.X - (_size * 0.55), centre.Y - (_size * 0.55)), Brushes.Black, _size * 0.45, dpi);
                }
            }
        }

        DrawProvinces(dc);
        if (_map.Scenarios.Count > 0)
        {
            var scenario = _map.Scenarios[Math.Clamp(ScenarioIndex, 0, _map.Scenarios.Count - 1)];
            foreach (var objective in scenario.Objectives.Where(o => _map.InBounds(o.Col, o.Row)))
            {
                var centre = Centre(objective.Col, objective.Row);
                dc.DrawEllipse(null, new Pen(Solid(SideColors[objective.Side % SideColors.Length]), 2), centre, _size * 0.6, _size * 0.6);
            }

            var stacks = new Dictionary<Cell, int>();
            foreach (var counter in scenario.Units.Where(u => _map.InBounds(u.Col, u.Row) && u.Type >= 0 && u.Type < _map.UnitTypes.Count))
            {
                var key = new Cell(counter.Col, counter.Row);
                var depth = stacks.GetValueOrDefault(key);
                stacks[key] = depth + 1;
                var centre = Centre(counter.Col, counter.Row);
                var box = new Rect(centre.X - (_size * 0.45) + (depth * 3), centre.Y - (_size * 0.3) - (depth * 3), _size * 0.9, _size * 0.6);
                dc.DrawRectangle(Solid(SideColors[counter.Side % SideColors.Length]), new Pen(counter.Hidden ? Brushes.Yellow : Brushes.White, 1.2), box);
                Text(dc, _map.UnitTypes[counter.Type].Glyph + counter.Strength.ToString(CultureInfo.InvariantCulture), new Point(box.X + 1, box.Y + 1), Brushes.White, Math.Max(7, _size * 0.38), dpi);
            }
        }
    }

    private void DrawProvinces(DrawingContext dc)
    {
        var linkPen = new Pen(Brushes.DarkSlateGray, 1.5);
        for (var index = 0; index < _map.Provinces.Count; index++)
        {
            var province = _map.Provinces[index];
            foreach (var neighbour in province.Neighbours.Where(n => n >= 0 && n < _map.Provinces.Count && n > index))
            {
                dc.DrawLine(linkPen, Centre(province.Col, province.Row), Centre(_map.Provinces[neighbour].Col, _map.Provinces[neighbour].Row));
            }
        }

        foreach (var province in _map.Provinces.Where(p => _map.InBounds(p.Col, p.Row)))
        {
            var brush = province.Owner > 0 ? Solid(SideColors[(province.Owner - 1) % SideColors.Length]) : Brushes.Gray;
            dc.DrawEllipse(brush, new Pen(Brushes.White, 1.5), Centre(province.Col, province.Row), _size * 0.3, _size * 0.3);
        }
    }

    private void Text(DrawingContext dc, string text, Point at, Brush brush, double size, double dpi) =>
        dc.DrawText(new FormattedText(text, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, new Typeface("Consolas"), size, brush, dpi), at);

    /// <summary>The cell whose centre is nearest to the point, or null outside the map.</summary>
    public Cell? HitTest(Point point)
    {
        Cell? best = null;
        var bestDistance = double.MaxValue;
        var approxCol = (int)(point.X / (_size * 1.2));
        var approxRow = (int)(point.Y / (_size * 1.2));
        for (var col = Math.Max(0, approxCol - 4); col <= Math.Min(_map.Columns - 1, approxCol + 4); col++)
        {
            for (var row = Math.Max(0, approxRow - 4); row <= Math.Min(_map.Rows - 1, approxRow + 4); row++)
            {
                var centre = Centre(col, row);
                var distance = ((centre.X - point.X) * (centre.X - point.X)) + ((centre.Y - point.Y) * (centre.Y - point.Y));
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = new Cell(col, row);
                }
            }
        }

        return best is { } cell && bestDistance <= _size * _size * 1.1 ? cell : null;
    }

    protected override void OnMouseDown(MouseButtonEventArgs e) => Apply(e.GetPosition(this), e.ChangedButton == MouseButton.Right, true);

    protected override void OnMouseMove(MouseEventArgs e)
    {
        if (e.LeftButton == MouseButtonState.Pressed || e.RightButton == MouseButtonState.Pressed)
        {
            Apply(e.GetPosition(this), e.RightButton == MouseButtonState.Pressed, false);
        }
    }

    private void Apply(Point point, bool erase, bool initial)
    {
        if (HitTest(point) is not { } cell)
        {
            return;
        }

        var scenario = _map.Scenarios.Count == 0 ? null : _map.Scenarios[Math.Clamp(ScenarioIndex, 0, _map.Scenarios.Count - 1)];
        switch (Tool)
        {
            case HexTool.Terrain:
                _map.SetTerrain(cell.Col, cell.Row, erase ? 0 : TerrainIndex);
                break;
            case HexTool.Fill when initial:
                _map.FloodFill(cell, erase ? 0 : TerrainIndex);
                break;
            case HexTool.Road:
                _map.SetOverlay(cell.Col, cell.Row, HexOverlay.Road, !erase);
                break;
            case HexTool.River:
                _map.SetOverlay(cell.Col, cell.Row, HexOverlay.River, !erase);
                break;
            case HexTool.Border:
                _map.SetOverlay(cell.Col, cell.Row, HexOverlay.Border, !erase);
                break;
            case HexTool.Owner:
                _map.Owner[_map.Index(cell.Col, cell.Row)] = (byte)(erase ? 0 : Side + 1);
                break;
            case HexTool.Counter when initial && scenario is not null && _map.UnitTypes.Count > 0:
                if (erase)
                {
                    var index = scenario.Units.FindLastIndex(u => u.Col == cell.Col && u.Row == cell.Row);
                    if (index >= 0)
                    {
                        scenario.Units.RemoveAt(index);
                    }
                }
                else
                {
                    scenario.Units.Add(new Counter { Type = Math.Clamp(UnitTypeIndex, 0, _map.UnitTypes.Count - 1), Side = Side, Col = cell.Col, Row = cell.Row });
                }

                break;
            case HexTool.Objective when initial && scenario is not null:
                scenario.Objectives.RemoveAll(o => o.Col == cell.Col && o.Row == cell.Row);
                if (!erase)
                {
                    scenario.Objectives.Add(new Objective { Side = Side, Col = cell.Col, Row = cell.Row });
                }

                break;
            case HexTool.Province when initial:
                if (erase)
                {
                    RemoveProvince(_map.Provinces.FindIndex(p => p.Col == cell.Col && p.Row == cell.Row));
                }
                else if (!_map.Provinces.Any(p => p.Col == cell.Col && p.Row == cell.Row) && _map.Provinces.Count < 255)
                {
                    _map.Provinces.Add(new Province { Name = "Province" + (_map.Provinces.Count + 1).ToString(CultureInfo.InvariantCulture), Owner = Side + 1, Col = cell.Col, Row = cell.Row });
                }

                break;
            case HexTool.Link when initial:
                LinkProvinces(cell);
                break;
            default:
                return;
        }

        InvalidateVisual();
        Edited?.Invoke(this, EventArgs.Empty);
    }

    private void RemoveProvince(int index)
    {
        if (index < 0)
        {
            return;
        }

        _map.Provinces.RemoveAt(index);
        foreach (var province in _map.Provinces)
        {
            province.Neighbours.RemoveAll(n => n == index);
            province.Neighbours = province.Neighbours.Select(n => n > index ? n - 1 : n).ToList();
        }
    }

    private void LinkProvinces(Cell cell)
    {
        var index = _map.Provinces.FindIndex(p => p.Col == cell.Col && p.Row == cell.Row);
        if (index < 0)
        {
            _linkFrom = null;
            return;
        }

        if (_linkFrom is not { } from)
        {
            _linkFrom = cell;
            return;
        }

        var other = _map.Provinces.FindIndex(p => p.Col == from.Col && p.Row == from.Row);
        _linkFrom = null;
        if (other < 0 || other == index)
        {
            return;
        }

        if (!_map.Provinces[other].Neighbours.Remove(index) & !_map.Provinces[index].Neighbours.Remove(other))
        {
            _map.Provinces[other].Neighbours.Add(index);
        }
    }
}
