static pascal void DrawGraphic/*@ITEM@*/(DialogPtr dialog, short item)
{
    short itemType;
    Handle itemHandle;
    Rect bounds;
    GrafPtr previousPort;
/*@COLOR_DECLARATIONS@*/    GetDialogItem(dialog, item, &itemType, &itemHandle, &bounds);
    (void)itemType;
    (void)itemHandle;
    GetPort(&previousPort);
    SetPort((GrafPtr)dialog);
    PenNormal();
/*@COLOR_SETUP@*/    bounds.left++;
    bounds.top++;
    bounds.right--;
    bounds.bottom--;
    if (bounds.right > bounds.left && bounds.bottom > bounds.top)
    {
/*@DRAW@*/    }
/*@COLOR_RESET@*/    SetPort(previousPort);
}

