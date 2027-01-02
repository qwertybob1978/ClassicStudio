                    if (gTestSession)
                    {
                        Str255 testValue;
                        Handle textItem;
                        const char *testText = "Widget Test";
                        short textLength = (short)strlen(testText);
/*@TEXT_ITEM@*/                        testValue[0] = (unsigned char)textLength;
                        memcpy(&testValue[1], testText, (size_t)textLength);
                        SetDialogItemText(textItem, testValue);
                        GetDialogItemText(textItem, testValue);
                        if (testValue[0] != (unsigned char)textLength || memcmp(&testValue[1], testText, (size_t)textLength) != 0)
                            BridgeWriteError("EDIT_TEXT", "Edit field value did not round-trip");
                    }
