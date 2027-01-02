    Rect listData/*@ITEM@*/ = { 0, 0, 0, 1 };
    Point cellSize/*@ITEM@*/;
/*@CELL_WIDTH@*/    cellSize/*@ITEM@*/.v = 16;
    gList/*@ITEM@*/ = LNew(&listView/*@ITEM@*/, &listData/*@ITEM@*/, cellSize/*@ITEM@*/, 0, (WindowPtr)dialog, true, false, false, true);
    if (gList/*@ITEM@*/ != NULL)
    {
        Cell listCell/*@ITEM@*/;
        listCell/*@ITEM@*/.h = 0;
/*@ROWS@*/    }
