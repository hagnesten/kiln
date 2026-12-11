# Add-ons

An add-on is a text file ending in `.addon` in Kiln's add-ons folder (`addons` inside Kiln's settings folder; Help > Reload add-ons reads it again). Each one becomes a command of its own: the finder lists it as "Add-on: name" with a form for its inputs, the console runs it as `addon_<name>`, and `model_addons` runs it over MCP. One run is one undo step.

The file starts with a few header lines, then one command per line:

| Line | Meaning |
|---|---|
| `name: Light ring` | The add-on's name. Required. |
| `about: ...` | One sentence shown in the finder. |
| `menu: Add` | Where it belongs. |
| `input: count 6 How many lights` | An input: its name, its default and a description. The finder shows it as a field. |

Command lines are any `model_` tool with `key=value` arguments, or any script command from the console. Inside a line, `$count` is an input's value, `{cos(i*6.2832/count)*radius}` works out a number (inputs by bare name), and `repeat N command` runs a command N times with `$i` (or `i` in braces) counting from 0. Lines starting with `#` are skipped.

[light-ring.addon](light-ring.addon) puts a ring of lights around the model, aimed at its center.