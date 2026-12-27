#!/usr/bin/env python3

import argparse
import re
from pathlib import Path
from typing import Literal


ROOT = Path(__file__).resolve().parent.parent
INCLUDE_DIR = ROOT / "include"
SOURCE_DIR = ROOT / "src"
SINGLE_OUTPUT_FILE = ROOT / "dist" / "single" / "rlgui.h"
DUAL_OUTPUT_DIR = ROOT / "dist" / "dual"

SYSTEM_INCLUDE_RE = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]*<(?P<header>[^>]+)>[^\r\n]*(?:\r?\n)?$',
    re.MULTILINE,
)
PROJECT_INCLUDE_RE = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]*"(?P<path>[^"\r\n]+)"'
    r'[ \t]*(?://[^\r\n]*)?(?:\r?\n)?$',
    re.MULTILINE,
)
INCLUDE_GUARD_RE = re.compile(
    r'\A(?P<leading>\s*)#[ \t]*ifndef[ \t]+(?P<guard>[A-Za-z_]\w*)[ \t]*\r?\n'
    r'[ \t]*#[ \t]*define[ \t]+(?P=guard)\b[^\r\n]*\r?\n'
    r'(?P<body>.*?)^[ \t]*#[ \t]*endif'
    r'(?:[ \t]*/\*[ \t]*(?P=guard)[ \t]*\*/)?[ \t]*\r?\n?\s*\Z',
    re.MULTILINE | re.DOTALL,
)
CONDITIONAL_DIRECTIVE_RE = re.compile(
    r'^[ \t]*#[ \t]*(?P<directive>if|ifdef|ifndef|elif|else|endif)\b'
    r'(?P<expression>[^\r\n]*)(?:\r?\n)?$'
)
PRAGMA_ONCE_RE = re.compile(r'^[ \t]*#[ \t]*pragma[ \t]+once\b[^\r\n]*(?:\r?\n)?$')


def project_files(directory: Path, suffixes: set[str]) -> list[Path]:
    """Return source files in stable path order."""
    if not directory.exists():
        return []
    return sorted(
        (path for path in directory.rglob("*") if path.is_file() and path.suffix.lower() in suffixes),
        key=lambda path: path.relative_to(ROOT).as_posix().casefold(),
    )


class Amalgamator:
    def __init__(self, excluded_files: set[Path] | None = None) -> None:
        self.visited: set[Path] = set()
        self.active: set[Path] = set()
        self.seen_system_includes: set[tuple[str, tuple[str, ...]]] = set()
        self.excluded_files = {
            file_path.resolve() for file_path in (excluded_files or set())
        }

    def resolve_include(self, including_file: Path, include_name: str) -> Path:
        include_path = Path(include_name)
        candidates = [including_file.parent / include_path]
        if not include_path.is_absolute():
            candidates.extend((INCLUDE_DIR / include_path, SOURCE_DIR / include_path))

        for candidate in candidates:
            resolved = candidate.resolve()
            if resolved.is_file():
                return resolved

        searched = ", ".join(str(candidate) for candidate in candidates)
        raise FileNotFoundError(
            f"Could not resolve project include {include_name!r} in {including_file}; "
            f"searched: {searched}"
        )

    @staticmethod
    def unwrap_include_guard(content: str) -> str:
        match = INCLUDE_GUARD_RE.match(content)
        return match.group("leading") + match.group("body") if match else content

    def expand(
        self, file_path: Path, condition_context: tuple[str, ...] = ()
    ) -> str:
        file_path = file_path.resolve()
        if (
            file_path in self.excluded_files
            or file_path in self.visited
            or file_path in self.active
        ):
            return ""

        self.active.add(file_path)
        self.visited.add(file_path)
        content = self.unwrap_include_guard(file_path.read_text(encoding="utf-8"))
        expanded_lines: list[str] = []
        conditional_stack: list[tuple[str, int, str]] = []

        try:
            for line in content.splitlines(keepends=True):
                conditional = CONDITIONAL_DIRECTIVE_RE.fullmatch(line)
                if conditional is not None:
                    directive = conditional.group("directive")
                    expression = conditional.group("expression").strip()
                    if directive in {"if", "ifdef", "ifndef"}:
                        condition = f"{directive} {expression}"
                        conditional_stack.append((condition, 0, condition))
                    elif directive in {"elif", "else"} and conditional_stack:
                        condition, branch_number, _ = conditional_stack[-1]
                        branch = f"{directive} {expression}"
                        conditional_stack[-1] = (condition, branch_number + 1, branch)
                    elif directive == "endif" and conditional_stack:
                        conditional_stack.pop()
                    expanded_lines.append(line)
                    continue

                # Preserve pragma once: it is meaningful for consumers of the generated header.
                if PRAGMA_ONCE_RE.fullmatch(line):
                    expanded_lines.append(line)
                    continue

                # Keep duplicates in distinct conditional branches so their original semantics survive.
                system_include = SYSTEM_INCLUDE_RE.fullmatch(line)
                if system_include is not None:
                    include_context = condition_context + tuple(
                        f"{condition}:branch {branch_number}:{branch}"
                        for condition, branch_number, branch in conditional_stack
                    )
                    include_key = (system_include.group("header"), include_context)
                    if include_key not in self.seen_system_includes:
                        self.seen_system_includes.add(include_key)
                        expanded_lines.append(line)
                    continue

                project_include = PROJECT_INCLUDE_RE.fullmatch(line)
                if project_include is None:
                    expanded_lines.append(line)
                    continue

                target = self.resolve_include(file_path, project_include.group("path"))
                # Expand included dependencies at the include site, before the dependent's remainder.
                replacement = self.expand(
                    target,
                    condition_context
                    + tuple(
                        f"{condition}:branch {branch_number}:{branch}"
                        for condition, branch_number, branch in conditional_stack
                    ),
                )
                if replacement and line.endswith(("\n", "\r")) and not replacement.endswith(("\n", "\r")):
                    replacement += "\n"
                expanded_lines.append(replacement)
        finally:
            self.active.remove(file_path)

        return "".join(expanded_lines)


def section_content(amalgamator: Amalgamator, files: list[Path]) -> str:
    return "\n".join(
        content.rstrip()
        for file_path in files
        if (content := amalgamator.expand(file_path)).strip()
    )


def collect_project_files() -> tuple[list[Path], list[Path], list[Path]]:
    public_files = project_files(INCLUDE_DIR, {".h", ".hpp"})
    internal_files = project_files(SOURCE_DIR, {".h", ".hpp"})
    implementation_files = project_files(SOURCE_DIR, {".c", ".cc", ".cpp"})
    return public_files, internal_files, implementation_files


def public_header(public_files: list[Path], amalgamator: Amalgamator) -> str:
    public_content = section_content(amalgamator, public_files)
    return "\n".join(
        [
            "#ifndef RLGUI_H",
            "#define RLGUI_H",
            "",
            "/* Public declarations */",
            public_content,
            "",
            "#endif /* RLGUI_H */",
            "",
        ]
    )


def implementation_sections(
    amalgamator: Amalgamator, implementation_files: list[Path]
) -> list[str]:
    sections: list[str] = []
    for file_path in implementation_files:
        content = amalgamator.expand(file_path).strip()
        if content:
            sections.append(f"/* Implementation of {file_path.name} */\n{content}")
    return sections


def write_output(file_path: Path, content: str) -> None:
    file_path.parent.mkdir(parents=True, exist_ok=True)
    file_path.write_text(content, encoding="utf-8", newline="\n")
    print(f"[INFO] Wrote {file_path.relative_to(ROOT).as_posix()}")


def amalgamate_single(
    public_files: list[Path],
    internal_files: list[Path],
    implementation_files: list[Path],
) -> None:
    print("[INFO] Amalgamating into single header file")
    amalgamator = Amalgamator()
    public_content = section_content(amalgamator, public_files)
    internal_content = section_content(amalgamator, internal_files)
    source_sections = implementation_sections(amalgamator, implementation_files)

    output = [
        "#ifndef RLGUI_H",
        "#define RLGUI_H",
        "",
        "/* Public declarations */",
        public_content,
        "",
        "#endif /* RLGUI_H */",
        "",
        "#ifdef RLGUI_IMPLEMENTATION",
        "",
        "#ifndef RLGUI_IMPLEMENTATION_INCLUDED",
        "#define RLGUI_IMPLEMENTATION_INCLUDED",
        "",
        "/* Internal declarations */",
        internal_content,
        "",
        *source_sections,
        "",
        "#endif",
        "#endif",
        "",
    ]
    write_output(SINGLE_OUTPUT_FILE, "\n".join(output))


def amalgamate_dual(
    public_files: list[Path],
    internal_files: list[Path],
    implementation_files: list[Path],
) -> None:
    print("[INFO] Amalgamating into separate header and source files")

    # Keep the header and source as separate translation units. The source includes
    # the generated public header, so original public headers are not expanded again.
    header_amalgamator = Amalgamator()
    generated_header = public_header(public_files, header_amalgamator)

    source_amalgamator = Amalgamator(excluded_files=set(public_files))
    internal_content = section_content(source_amalgamator, internal_files)
    source_sections = implementation_sections(
        source_amalgamator, implementation_files
    )
    generated_source = "\n".join(
        [
            '#include "rlgui.h"',
            "",
            "/* Internal declarations */",
            internal_content,
            "",
            *source_sections,
            "",
        ]
    )

    write_output(DUAL_OUTPUT_DIR / "rlgui.h", generated_header)
    write_output(DUAL_OUTPUT_DIR / "rlgui.c", generated_source)


def amalgamate(mode: Literal["single", "dual"]) -> None:
    print(f"[INFO] Running in mode: {mode}")
    public_files, internal_files, implementation_files = collect_project_files()

    if mode == "single":
        amalgamate_single(public_files, internal_files, implementation_files)
    else:
        amalgamate_dual(public_files, internal_files, implementation_files)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Amalgamate C/C++ source and header files.")
    parser.add_argument(
        "--mode",
        choices=["single", "dual"],
        default="single",
        help="Output mode: 'single' produces one header; 'dual' produces a header and source file",
    )
    arguments = parser.parse_args()
    amalgamate(arguments.mode)