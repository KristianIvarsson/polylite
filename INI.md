INI has no specification, so this is a dialect of its own. It reads ordinary INI as usual, follows git-config for values, and adds paths and arrays, so that any `poly::node` can be written and parsed back.

## Object

A path that starts with a name refers to the root, so the root becomes a `poly::node::object`

```ini
; comments start with ; or #
name = Black Sabbath        # root[ "name"] = "Black Sabbath";
color = "#000000"           # root[ "color"] = "#000000"; // quoted, since # starts a comment
sound = "  doom  "          # root[ "sound"] = "  doom  "; // quoted to keep the spaces
path = C:\\music\\sabbath   # root[ "path"] = R"(C:\music\sabbath)"; // since \ starts an escape
genre = heavy \
metal                       # root[ "genre"] = "heavy metal"; // since \ at the end continues the line

[origin]
city = Birmingham           # root[ "origin"][ "city"] = "Birmingham";
aliases[] = Earth           # root[ "origin"][ "aliases"][ 0] = "Earth";
aliases[] = Polka Tulk      # root[ "origin"][ "aliases"][ 1] = "Polka Tulk";
tags[]                      # root[ "origin"][ "tags"] = node::array{};

[origin.label]
  name=Vertigo              # root[ "origin"][ "label"][ "name"] = "Vertigo";

[members[]]
name = Ozzy Osbourne        # root[ "members"][ 0][ "name"] = "Ozzy Osbourne";

[members[]]
name = Tony Iommi           # root[ "members"][ 1][ "name"] = "Tony Iommi";
```

## Array

A path that starts with an index refers to the root, so the root becomes a `poly::node::array`

```ini
[] = Black Sabbath          # root[ 0] = "Black Sabbath";
[] = Paranoid               # root[ 1] = "Paranoid";
```

```ini
[[]]
title = Black Sabbath       # root[ 0][ "title"] = "Black Sabbath";

[[]]
title = Paranoid            # root[ 1][ "title"] = "Paranoid";
```

## Trivial

An empty path refers to the root itself, so the root becomes a `poly::node::string`

```ini
= Paranoid                  # root = "Paranoid";
```

## Rules

- `[path]` starts a section, and `path = value` sets a value within it
- A path is names separated by `.`, each optionally followed by `[n]` (an index) or `[]` (append once something is added)
- `[path[]]` makes path an array, and the first line below it appends the element that the section refers to, so `[path[]]` alone is an empty array
- `path[]` without `=` is an empty array, and any other path without `=` is an empty object, such as `a[0]`, without starting a section
- A line that starts with `[` is a section, unless there are only digits up to the first `]`, such as `[0]`, `[0][]` or `[0].k`
- An empty path is the current node itself, so `= value` before any section becomes the whole root, and `[]` alone an empty root array
- Values are strings, with git-config's quotes, escapes (`\n`, `\t`, `\b`, `\\`, `\"`) and trailing comments
- A repeated key keeps every value, as in git-config, and repeated sections are merged, so repeated keys holding objects or arrays come back merged (`poly::ini::check()` rejects them)
- Otherwise, such as for explicit array indices (a[0]), a later line replaces an earlier one
- Names cannot contain `.`, `[`, `]`, `=`, `;`, `#` or control characters, or be only digits

## Other dialects

Plain `[section]` and `key = value` reads the same as in Windows, Python and inih. Node also shares `[a.b]` sections and `key[] = value`, and git shares quotes, escapes and `[section.sub]`.

The differences: `\` is always an escape (`C:\\dir`), `;` and `#` start a comment anywhere, and a line without `=` is an empty object or array rather than a key without a value.
