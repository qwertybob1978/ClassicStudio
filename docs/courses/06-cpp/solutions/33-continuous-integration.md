# Solutions for chapter 33

[Back to the chapter](../33-continuous-integration.md)

A script for your application can follow [`build.py`](build.py): a list of commands, each run with `check=True`, the
names of the failed steps kept in a list, and `sys.exit(1)` when the list is not empty. Start by deleting the build
folder, so that no old file can hide a fault.

The version file can be one line, such as `0.3.0`, next to the program and a text file of changes.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
