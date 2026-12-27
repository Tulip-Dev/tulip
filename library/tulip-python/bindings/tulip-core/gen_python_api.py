import builtins
import inspect
import keyword
import sys

STDLIB_MODULES = [
    "os", "os.path", "sys", "math", "cmath", "statistics", "random",
    "json", "csv", "re", "collections", "itertools", "functools",
    "operator", "datetime", "time", "pathlib", "shutil", "glob",
    "subprocess", "io", "copy", "typing", "enum", "dataclasses",
    "urllib", "urllib.parse", "urllib.request", "sqlite3", "zipfile",
]

entries = set(keyword.kwlist)

def first_doc_line(obj):
    doc = inspect.getdoc(obj)
    if not doc:
        return ""
    line = doc.splitlines()[0].strip()
    return f" {line}" if line else ""

def extract_symbols(obj, prefix="", recurse_classes=True):
    for name in dir(obj):
        if name.startswith("_") and not (name.startswith("__") and name.endswith("__")):
            continue
        try:
            attr = getattr(obj, name)
        except Exception:
            continue

        full_name = f"{prefix}.{name}" if prefix else name
        doc_suffix = first_doc_line(attr)

        if callable(attr):
            try:
                sig = str(inspect.signature(attr))
            except (ValueError, TypeError):
                sig = "()"
            entries.add(f"{full_name}{sig}{doc_suffix}")
        else:
            entries.add(f"{full_name}{doc_suffix}")

        if recurse_classes and inspect.isclass(attr):
            extract_symbols(attr, full_name, recurse_classes=False)

extract_symbols(builtins)

for mod_name in STDLIB_MODULES:
    try:
        mod = __import__(mod_name, fromlist=["*"])
        extract_symbols(mod, mod_name)
    except Exception:
        pass

output_path = sys.argv[1]
with open(output_path, "w", encoding="utf-8") as f:
    for line in sorted(entries):
        f.write(line + "\n")

