"""Regenerate the reviewed GNU Wget source subsets from the pinned checkout."""
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent
rev = "8775506f632f14404e4755dbae679dea07abf12a"
for module in ("http", "url"):
    src = subprocess.check_output(["git", "-C", root / "upstream", "show",
                                   f"{rev}:src/{module}.c"]).decode()
    lines = src.splitlines(True)

    def part(first, last):
        return "".join(lines[first - 1:last])

    text = src[:src.index("*/")+2] + """
/* Modified 2026-12-28 for EFI64-DOS. Only HTTPS client routines retained.
   See extract.py for the exact changes and source revision. */

"""
    if module == "http":
        text += part(140,153) + "\nstatic char *serialize(const struct request *req)\n"
        text += part(332,369).replace(", write_error", "") + "  return request_string;\n}\n\n"
        text += part(587,739) + "\n" + part(785,841)
    else:
        text += part(480,494) + """
static const char *path_end(const char *url)
{
    while (*url && *url != '?' && *url != '#') url++;
    return url;
}

""" + part(2014,2207)
    (root / "src" / (module + ".h")).write_text(text)
