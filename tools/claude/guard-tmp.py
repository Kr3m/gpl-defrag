#!/usr/bin/env python3
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
"""Claude Code PreToolUse hook: the project's tmp/ folder is read-only.

tmp/ (git-ignored) holds links to other repositories and data used as references. Nothing in it, and
nothing a link in it leads to, may be written, deleted, moved, built in or committed unless the user says so
in words, and then each change is confirmed by the user. This hook never lets Write, Edit, MultiEdit,
NotebookEdit or a Bash command that would change tmp/ run silently: it answers "ask", so the user sees the call
and allows or refuses it, every time. Read-only is the only rule (user, 2026-12-19): reading, and any program
given a path in tmp/ to read (make, python3, the game reading data there), passes without asking; only programs
that change the paths they are given (WRITERS), redirections into tmp/, builds pointed at it and any program run
inside it are asked about. It is wired up in .claude/settings.json:

    "hooks": {"PreToolUse": [{"matcher": "Write|Edit|MultiEdit|NotebookEdit|Bash",
      "hooks": [{"type": "command", "command": "python3 \"$CLAUDE_PROJECT_DIR/tools/claude/guard-tmp.py\""}]}]}

The Bash check reads the command, so it is a guard, not a sandbox: a refused command says why, and the rule
in CLAUDE.md still applies to anything it cannot see. When unsure it asks. Input it cannot read is refused
(exit code 2). In a run with nobody to answer (auto mode, Hank's worker) an ask is a refusal.
"""

import json
import os
import re
import shlex
import sys

TOOLS = {"Write": "file_path", "Edit": "file_path", "MultiEdit": "file_path", "NotebookEdit": "notebook_path"}
SEPARATORS = {";", "&&", "||", "|", "&", "|&", ";;", "(", ")", "{", "}", "\n"}
REDIRECTS = {">", ">>", ">|", "&>", "&>>", "<>"}
KEYWORDS = {"do", "then", "else", "elif", "if", "while", "until", "!", "{", "}", "done", "fi"}
WRAPPERS = {"env", "command", "builtin", "time", "nice", "nohup", "stdbuf", "timeout", "exec", "sudo", "doas"}
# commands that only read, as long as their arguments say nothing else (see writes_anyway)
READERS = {
    "cat", "head", "tail", "less", "more", "ls", "tree", "wc", "file", "stat", "du", "grep", "egrep", "fgrep",
    "rg", "ag", "diff", "cmp", "md5sum", "sha1sum", "sha256sum", "sha512sum", "b2sum", "cksum", "readlink",
    "realpath", "basename", "dirname", "echo", "printf", "true", "false", "test", "[", "find", "sed", "awk",
    "gawk", "jq", "xxd", "hexdump", "od", "strings", "sort", "cut", "tr", "column", "nl", "pwd", "cd", "pushd",
    "popd", "git", "type", "which", "fold", "fmt", "tac", "rev", "zcat", "bat", "comm", "join", "paste",
}
GIT_READERS = {
    "log", "show", "diff", "status", "blame", "ls-files", "ls-tree", "rev-parse", "grep", "cat-file",
    "describe", "shortlog", "rev-list", "name-rev", "whatchanged", "for-each-ref", "show-ref", "merge-base",
    "cherry", "range-diff", "annotate", "count-objects", "check-ignore", "help", "version",
}
# commands that copy out of tmp/: only their destination must stay outside it
COPIERS = {"cp", "rsync", "install", "ln", "scp"}
# recursive changes that reach tmp/ through a folder above it
RECURSIVE = {"rm", "rmdir", "chmod", "chown", "chgrp", "mv", "shred", "trash", "trash-put", "gio"}
# programs that change the paths they are given; any other program only reads a path in tmp/ it is given
# (make, python3, the game reading data from tmp/ or a link target is a read: user, 2026-12-19)
WRITERS = RECURSIVE | COPIERS | {
    "touch", "mkdir", "tee", "truncate", "dd", "unlink", "patch", "tar", "unzip", "7z", "7za", "zip", "gzip",
    "gunzip", "bzip2", "xz", "zstd", "setfacl", "chattr", "mkfifo", "mknod", "rename", "ed", "ex", "vi", "vim",
    "nvim", "nano", "emacs", "code", "sqlite3", "npm", "pip", "pip3", "cargo", "go", "cmake", "ninja", "meson",
}
# build tools that write into the folder they are pointed at
DIR_FLAGS = {"make": ("-C", "--directory"), "gmake": ("-C", "--directory"), "cmake": ("-B", "-S"),
             "ninja": ("-C",), "meson": ("-C",)}


def protected_roots(root):
    """tmp/ itself, where it really is, and where each link in it leads."""
    tmp = os.path.join(root, "tmp")
    roots = {os.path.normpath(tmp), os.path.realpath(tmp)}
    try:
        for entry in os.scandir(tmp):
            roots.add(os.path.realpath(entry.path))
    except OSError:
        pass
    return roots


def inside(path, roots):
    return any(path == r or path.startswith(r.rstrip(os.sep) + os.sep) for r in roots)


def resolve(word, cwd):
    p = os.path.expanduser(os.path.expandvars(word))
    p = os.path.normpath(os.path.join(cwd, p))
    return p, os.path.realpath(p)


def touches(word, cwd, roots, root, loose=False):
    """Whether a word of a command names something in tmp/. loose: also tmp/ inside a quoted script."""
    for w in (word, word.split("=", 1)[-1]):
        if not w:
            continue
        p, real = resolve(w, cwd)
        if inside(p, roots) or inside(real, roots):
            return True
    if any(r in word for r in roots if len(r) > 1):
        return True
    return bool(loose and os.path.realpath(cwd) == os.path.realpath(root)
                and re.search(r"(?<![\w./~$-])(\./)?tmp(/|$|(?=[\s'\")]))", word))


def above(word, cwd, roots):
    """Whether a word names a folder that tmp/ is in (rm -r . removes tmp/ too)."""
    p, real = resolve(word, cwd)
    return any(r.startswith(x.rstrip(os.sep) + os.sep) for r in roots for x in (p, real) if x != os.sep)


def split(command):
    lex = shlex.shlex(command.replace("\n", " ; "), posix=True, punctuation_chars=";&|()<>")
    lex.whitespace_split = True
    lex.commenters = ""
    return list(lex)


def simple_commands(tokens):
    cmd = []
    for t in tokens:
        if t in SEPARATORS:
            if cmd:
                yield cmd
            cmd = []
        else:
            cmd.append(t)
    if cmd:
        yield cmd


def program(words):
    """The program a simple command runs, its arguments and its VAR=value prefixes, past wrappers."""
    i, env = 0, {}
    while i < len(words):
        w = words[i]
        base = os.path.basename(w)
        if re.match(r"^[A-Za-z_][A-Za-z0-9_]*=", w):
            k, v = w.split("=", 1)
            env[k] = v
            i += 1
        elif w in KEYWORDS:  # "do rm x": the program comes after the shell's keyword
            i += 1
        elif base in WRAPPERS:
            i += 1
            while i < len(words) and words[i].startswith("-"):
                i += 1
            if base == "timeout" and i < len(words):
                i += 1  # the duration
        else:
            break
    rest = words[i:]
    return (os.path.basename(rest[0]) if rest else ""), rest[1:], env


def git_sub(args):
    i = 0
    while i < len(args) and args[i].startswith("-"):
        i += 2 if args[i] in ("-C", "-c", "--git-dir", "--work-tree", "--namespace") else 1
    return (args[i] if i < len(args) else ""), args[i + 1:]


def writes_anyway(name, args):
    """Readers that write when given certain options."""
    joined = " ".join(args)
    if name in ("sed", "perl") and re.search(r"(^|\s)(-[a-zA-Z]*i|--in-place)", joined):
        return True
    if name in ("awk", "gawk") and ("inplace" in joined or re.search(r"print[^|]*>", joined) or "system(" in joined):
        return True
    if name == "find" and re.search(r"(^|\s)-(delete|exec|execdir|ok|okdir|fprint|fprint0|fprintf|fls)\b", joined):
        return True
    if name == "sort" and re.search(r"(^|\s)(-[a-zA-Z]*o|--output)", joined):
        return True
    return False


def recursive(args):
    return any(re.match(r"^-[a-zA-Z]*[rR]|^--recursive$", a) for a in args)


def check_bash(command, cwd, root):
    """Why the command would change tmp/, or None."""
    roots = protected_roots(root)
    try:
        tokens = split(command)
    except ValueError:
        return "the command could not be read safely and names tmp" if "tmp" in command else None
    # with substitutions, variables or xargs a word can stand for a path in tmp/: then every program must only read
    strict = bool(re.search(r"[$`]|\beval\b|\bxargs\b|\bparallel\b|\bsource\b|(^|\s)\.\s", command)) and (
        any(touches(t, cwd, roots, root, loose=True) for t in tokens))
    here = cwd
    for words in simple_commands(tokens):
        plain, i = [], 0
        while i < len(words):  # redirections write; take them out of the words
            w = words[i]
            if set(w) <= set("<>&|-0123456789") and set(w) & set("<>"):
                target = words[i + 1] if i + 1 < len(words) else ""
                if ">" in w and target and touches(target, here, roots, root):
                    return f"it writes to {target} with {w}"
                i += 2
                continue
            plain.append(w)
            i += 1
        name, args, env = program(plain)
        if name in ("xargs", "parallel"):  # judge the program they run
            k = 0
            while k < len(args) and args[k].startswith("-"):
                k += 2 if args[k] in ("-I", "-n", "-P", "-L", "-d", "-s", "-E", "-a", "-j") else 1
            name, args, more = program(args[k:])
            env.update(more)
        if not name:
            continue
        loose = name not in READERS
        named = [a for a in args if touches(a, here, roots, root, loose)]
        if name == "git":
            sub, rest = git_sub(args)
            if sub == "clean" and any(re.match(r"^-[a-zA-Z]*[xX]", a) for a in rest):
                return "git clean -x/-X deletes the ignored tmp/"
            if sub == "stash" and any(a in ("-a", "--all") or re.match(r"^-[a-zA-Z]*a", a) for a in rest):
                return "git stash --all takes the ignored tmp/ away"
        if name in RECURSIVE and (name not in ("rm", "chmod", "chown", "chgrp") or recursive(args)):
            ups = [a for a in args if not a.startswith("-") and above(a, here, roots)]
            if ups:
                return f"{name} on {ups[0]} reaches into tmp/"
        if name in ("cd", "pushd"):
            here = resolve(next((a for a in args if not a.startswith("-")), "~"), here)[0]
            continue
        in_tmp = inside(os.path.normpath(here), roots) or inside(os.path.realpath(here), roots)
        if not (named or in_tmp or strict):
            continue
        if name in COPIERS and not (in_tmp or strict):
            t = next((args[k + 1] for k, a in enumerate(args)
                      if a in ("-t", "--target-directory") and k + 1 < len(args)), None)
            t = t or next((a.split("=", 1)[1] for a in args if a.startswith("--target-directory=")), None)
            dest = t if t is not None else ([a for a in args if not a.startswith("-")] or [""])[-1]
            if dest and touches(dest, here, roots, root):
                return f"{name} writes into {dest}"
            continue
        where = named[0] if named else "tmp/"
        if name not in READERS:
            if in_tmp:
                return f"{name} is not a read-only command and it runs in {here}, inside tmp/"
            flags = DIR_FLAGS.get(name, ())
            pointed = [args[k + 1] for k, a in enumerate(args[:-1]) if a in flags] + \
                [a.split("=", 1)[1] for a in args if any(a.startswith(f + "=") for f in flags if f.startswith("--"))]
            if any(touches(d, here, roots, root) for d in pointed):
                return f"{name} builds in {where}, inside tmp/"
            if name in WRITERS:
                return (f"{name} changes files, in a command that names tmp/ through a variable, substitution or "
                        "xargs" if strict and not named else f"{name} changes files and it is given {where}")
            continue  # any other program given a path in tmp/ only reads it
        if writes_anyway(name, args):
            return f"{name} with these options writes"
        if name == "git":
            sub, rest = git_sub(args)
            if sub not in GIT_READERS:
                return f"git {sub or '(no subcommand)'} is not read-only"
            if (named or in_tmp) and env.get("GIT_OPTIONAL_LOCKS") != "0" and os.environ.get("GIT_OPTIONAL_LOCKS") != "0":
                return "git in tmp/ must run as GIT_OPTIONAL_LOCKS=0 git ..., so that it writes no index"
    return None


def main():
    try:
        data = json.load(sys.stdin)
    except ValueError:
        print("guard-tmp: could not read the hook input; refusing to be safe", file=sys.stderr)
        return 2
    tool = data.get("tool_name") or ""
    inp = data.get("tool_input") or {}
    cwd = data.get("cwd") or os.getcwd()
    root = os.environ.get("CLAUDE_PROJECT_DIR") or cwd
    why = None
    if tool in TOOLS:
        path = str(inp.get(TOOLS[tool]) or "")
        if path:
            p, real = resolve(path, cwd)
            roots = protected_roots(root)
            if inside(p, roots) or inside(real, roots):
                why = f"{tool} on {path}"
    elif tool == "Bash":
        why = check_bash(str(inp.get("command") or ""), cwd, root)
    if not why:
        return 0
    json.dump({"hookSpecificOutput": {
        "hookEventName": "PreToolUse",
        "permissionDecision": "ask",
        "permissionDecisionReason":
            f"tmp/ is read-only ({why}). tmp/ holds git-ignored references (links to other repositories and data): "
            "nothing in them or where their links lead changes unless the user said so in words, and then only "
            "after the user confirms this change. Otherwise read, or copy what is needed into the project.",
    }}, sys.stdout)
    return 0


if __name__ == "__main__":
    sys.exit(main())
