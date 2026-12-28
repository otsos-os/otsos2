# sh for OTSOS

## First commands

```lua
local files = glob("/usr/bin/*")
print("Programs", #files)
local directory = $(pwd)
print("Directory", directory)
ps | cat
drm list
color 89B4FA
color reset
```

Commands use the usual name-and-arguments form. Function calls with
expressions require parentheses. A line can contain multiple statements
separated by `;`. Comments begin with `--` or `#` at the start of a statement.
A command must be followed by a newline or `;` before `end`.

```lua
function inspect(path)
    if exists(path) then
        ls "$path"
        return status
    else
        print("File not found", path)
        return 1
    end
end

inspect /usr/bin/sh
local result = inspect("/usr/bin/apt")
if result ~= 0 then
    exit 1
end
```

In command form, function arguments are passed as strings. A returned number
from 0 to 255 becomes the exit status; false gives status 1. Functions, `cd`,
and `exit` run in the current shell. Pipelines and redirections launch
external programs.

## Commands and data

- `sh` opens the console editor when run interactively; otherwise it reads
  a script from standard input. `sh -` forces reading from standard input.
- `sh file [arguments]` and `sh -c 'code' [arguments]` populate the `arg`
  list. The first argument is available as `arg[1]`.
- `sh -n file` checks syntax without executing the script. `source("file")`
  executes code in the current scope. `sh --help` displays a short reference.
- Programs are looked up through PATH, which defaults to `/usr/bin`.
  `export("NAME", value)` changes the environment for subsequent processes.
  `getenv("NAME")` returns a list of strings or nil if the name is absent.
- Commands support `$name`, `${arg[1]}`, and `$(command | command)`.
  Single quotes preserve literal text; double quotes allow substitutions.
  A backslash escapes the next character outside quotes; double-quoted
  escapes are described below. Values are never parsed again as code.
  A list used as a separate word expands into multiple arguments. A one-item
  list also works inside a word or as a redirection path. Use `join` to embed
  a longer list in a single string.
- `*` and `?` match names in the final path component. Hidden files require
  an explicit leading dot. A command wildcard with no matches is an error;
  `glob` returns an empty list instead.
- `<`, `>`, and `>>` redirect input, overwrite a file, and append to a file.
  `|` connects processes through a pipe. `&&` and `||` test the last process's
  exit status, available as `status` in expressions and `$?` in commands.
- `run("ls", path)` returns an exit status. `capture("ls", path)` and `$(ls)`
  return text with trailing newlines removed. Text helpers include
  `read(path)`, `write(path, s)`, `append(path, s)`, `input()`, `cwd()`, and
  `exists(path)`. A NUL byte in a text stream is an error. Pipes between
  external processes can carry binary data.

## Environment lists

Environment variables are lists by default, accessible directly by name or
through `getenv`. `PATH` and other names ending in `PATH` split on `:`.
Other inherited values become one-item lists; spaces and colons within them
remain literal. Empty path components and empty strings are preserved.
If PATH is absent at startup, it defaults to `{"/usr/bin"}`.

```lua
for directory in PATH do
    print(directory)
end
print(PATH[1])
print(#PATH)
export("PATH", {"/usr/bin", "/usr/games/bin"})
export("EDITOR", {"notepad", "--new-window"})
print(join(getenv("EDITOR"), " "))
```

`export` accepts a scalar or a flat list of scalars, converting items to
strings. Use it to update the exported environment; an ordinary variable
assignment affects shell variables. `getenv` always reads the exported
value, even when a shell variable has the same name.

Child programs receive standard environment strings: path lists are joined
with `:`, other lists with spaces. The current shell retains each list's
items. A child shell imports ordinary environment strings as one item again;
only path variables retain their item boundaries through this string format.
An empty list exports an empty string. To use an environment value in a
string expression, select an item with `[1]` or combine items with `join`.

## Expressions

The dialect supports nil, booleans, signed 64-bit integers, strings, lists
with one-based indexing, and functions with lexical scope. Only false and nil
are falsy. Integer division truncates toward zero. `#` returns a list's length
or a string's byte count. Operators include
`+ - * / % .. == ~= < <= > >= and or not`.
Strings in expressions do not perform substitutions; use `..` to concatenate.

Double quotes support `\a`, `\b`, `\f`, `\n`, `\r`, `\t`, `\v`, `\\`, `\"`,
`\'`, `\$`, `\xHH`, and decimal escapes of one to three digits. `\z` skips
subsequent whitespace. These escapes work in both expression strings and
double-quoted command arguments. Single quotes preserve their contents
literally. Unknown escapes, NUL bytes, and values greater than 255 are errors.
For example, a function can clear the screen using ANSI escape sequences:

```lua
function clear() print("\x1b[2J\x1b[H") end
```

```lua
function square(x)
    return x * x
end
function even(x)
    return x % 2 == 0
end
local values = {1, 2, 3, 4}
local squares = map(filter(values, even), square)
print(join(squares, ", "))

for i = 3, 1, -1 do
    print(i)
end
for name in split("ps,cpus,time", ",") do
    if exists("/usr/bin/" .. name) then
        run(name)
    end
end
```

The language includes `if / elseif / else`, `while ... do`, `break`, `return`,
`local`, `tonumber`, and `tostring`. Assignment updates the nearest variable
or creates a global. Zero is truthy, so test `status == 0` explicitly.

## Editor

Commands found in PATH, `cd`, `exit`, and defined functions appear in green;
unknown commands appear in red. Keywords are purple, strings yellow,
variables pink, function calls cyan, and command options blue. Suggestions
and comments use muted colors. Highlighting affects only the editor display
and does not change arguments passed to programs.

Up and Down browse the last 128 lines of the session. Lines beginning with
a space are not saved in history. Ctrl-R searches using the entered text;
pressing it again finds an older match. Right at the end of the line accepts
the suggestion. Tab completes program names, paths, user-defined functions,
and built-in functions at the cursor. It also completes function names in
expressions, including nested calls. Multiple matches extend the common
prefix and display the available names without duplicates. A built-in
completed as a statement receives an opening parenthesis; user functions
can also use command syntax. Existing parentheses and later text are kept.
Only functions already defined in the session are offered; completion
never executes the input. For example, after defining `inspect`, typing
`insp` and pressing Tab completes its name. Inside `print(ton)`, placing
the cursor after `ton` and pressing Tab completes `tonumber`.
Home, End, Delete, Ctrl-A/E/B/F, Ctrl-W/U/K, and Ctrl-L are available while
editing. Ctrl-C cancels the entire input; Ctrl-D on an empty line closes the
session. Incomplete blocks receive a `...` continuation prompt.
