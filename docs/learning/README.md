# Finding your way

Everything in Kiln can be found from inside the app; nothing has to be remembered.

**Find a command** (Ctrl+K, F3 or the search box in the title bar) searches every command in plain words. With nothing typed it suggests the commands that fit the current workspace, then recent and pinned ones. Each result explains itself in a sentence and opens a form with a labeled field for every input, so a command runs without typing any syntax. The pin keeps a command at the top.

![The finder with nothing typed: suggestions for the Layout workspace, and the starter command's form](../media/kiln-finder-suggestions.png)

**The tour** runs the first time Kiln starts: a strip at the bottom with nine steps, Back, Next and Skip. Help > Take the tour shows it again.

![The tour strip at its second step](../media/kiln-tour.png)

**What can I do here?** (F2, top of the inspector) names what is picked and lists the actions that fit it, each with its shortcut; a click runs one.

**Adjust Last Operation** appears after a command that changed the model: its inputs stay editable in the corner, and Apply undoes the command and runs it again with the new values.

![Adjust Subdivide after subdividing a box](../media/kiln-adjust-last.png)

**Keyboard shortcuts** (F1 or Help > Keyboard shortcuts) lists every command with its menu and up to two shortcuts. Click a shortcut and press new keys to change it; Backspace removes it, and a shortcut taken from another command is cleared there.

![The shortcuts tab](../media/kiln-shortcuts.png)

**Collapsing panes.** The outliner, inspector and history can fold away completely, not just shrink. Hovering a divider between a side pane and the viewport shows a small arrow button in its middle; clicking it collapses that side. A collapsed pane leaves its icon on a slim rail at that edge of the window, and clicking the icon brings it back at its old size. View > Collapse or reopen the outliner (Ctrl+[), the inspector (Ctrl+]) or the history (Ctrl+Alt+]) do the same, Ctrl+\ folds every side pane for a clear view and brings them back, `panes <name>` toggles one from the console and `model_panes` from MCP. Each workspace keeps its own arrangement.

![The outliner collapsed to its icon on the left rail, with the collapse button showing on the inspector's divider](../media/kiln-panes.png)

Menus list every command per workspace with its shortcut, every control has a tip, the status bar says what the mouse does in the current view, and empty views say what to do next.