# Add-ons

An add-on is a text file ending in `.addon` in Kiln's add-ons folder (`addons` inside Kiln's settings folder; Help > Reload add-ons reads it again). Each one becomes a command of its own: the finder lists it as "Add-on: name" with a form for its inputs, the console runs it as `addon_<name>`, and `model_addons` runs it over MCP. One run is one undo step.

The file starts with a few header lines, then one command per line:

| Line | Meaning |
|---|---|
| `name: Light ring` | The add-on's name. Required. |
| `about: ...` | One sentence shown in the finder. |
| `menu: Add` | Where it belongs. |
| `input: count 6 How many lights` | An input: its name, its default and a description. The finder shows it as a field. |

Command lines are any `model_` tool with `key=value` arguments, any script command from the console, or another add-on as `addon_<name>`. Inside a line, `$count` is an input's or a value's text, and `{cos(i*6.2832/count)*radius}` works out a number (inputs and values by bare name). Lines starting with `#` are skipped, and leading spaces are ignored, so blocks can be indented.

The same language runs in console scripts (`run file.txt`) and in the `model_script` tool:

| Line | Meaning |
|---|---|
| `set name expression` | Keeps a value. A number is worked out; anything else is kept as text. Setting a name that exists changes it. |
| `repeat N command` | Runs one command N times with `$i` counting from 0. |
| `repeat N` ... `end` | Runs the lines up to `end` N times; `repeat N as k` names the counter `k`. |
| `while condition` ... `end` | Runs the lines while the condition holds, at most 10000 times. |
| `if condition` ... `elif condition` ... `else` ... `end` | Runs the first branch whose condition holds. `else if` works like `elif`. |
| `break` | Leaves the innermost `repeat` or `while`. |
| `function name a b` ... `end` | Makes a function with inputs `a` and `b`. Functions are made at the top level and can be called before the line that makes them. |
| `return expression` | Leaves the function with a value. |
| `call name 1 2` or `name 1 2` | Runs a function as a command. |
| `{name(1, 2)}` | Uses a function's returned value inside any line or expression; functions may call themselves, 64 deep. |
| `echo text` | Prints a line. |

Conditions take comparisons (`==`, `!=`, `<`, `<=`, `>`, `>=`), `and`, `or` and `not` (or `&&`, `||`, `!`), and the maths functions (`sin`, `cos`, `abs`, `min`, `max`, `clamp`, `lerp`, `noise` and the rest). When both sides of `==` or `!=` are words rather than numbers, they are compared as text, ignoring case: `if $kind == box`.

[light-ring.addon](light-ring.addon) puts a ring of lights around the model, aimed at its center. [captures-in/flow.txt](../models/captures/captures-in/flow.txt) is a console script with a function, a loop and a condition.