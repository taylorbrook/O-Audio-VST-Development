#!/usr/bin/env python3
# This file is part of O-AmbiComp, an Ouaricon Audio plugin.
# Copyright (C) 2026  Ouaricon Audio
# SPDX-License-Identifier: AGPL-3.0-or-later
"""
gen-overrides.py -- writes tests/ui-stub/generic-overrides.json (Stage 3 plan, T9).
Port of plugins/O-ParametricEQ/tests/ui-stub/gen-overrides.py.

The generic UI stub (scripts/ui-stub/generic-juce-stub.js) seeds slider ranges
from .planning/params.tsv, which carries no skew and no step (the stub then
uses skew 1 and interval 0), gives every combo four one-character choices, and
invents a value for a native function it does not model. This file supplies
what the TSV cannot:

  sliders   the 12 float parameters' start / end / skew / interval / default
            (skew 0.3 on sc_hpf and sc_lpf; the interval is what the page's
            wheel and arrow step floor reads);
  toggles   the 4 bool defaults (limiter_enabled is ON);
  combos    the 3 choice lists and default indices (8 entries for
            detector_order);
  natives   getParamDefaults (id -> engineering default of the 12 floats, the
            shape PluginEditor.cpp returns), pageReady, getPresetList (the
            factory names of Source/FactoryPresets.h plus the stub's two
            other names), loadPreset = true and isFactoryPreset = false.

The stub models the ten preset functions with a three-name list (Default,
Preset A, Preset B). Since Stage 4 the plugin has factory presets whose names
the page shows translated, so the list the page receives is overridden: the
factory names, read from Source/FactoryPresets.h, and Preset A / Preset B as
user presets, sorted without regard to case as getPresetList() sorts them.
loadPreset answers true for any name, so a click on a factory row puts that
name in the bar: the last state of tests/i18n-states.json shows the widest
factory face there and in the open list, and check-ui-labels measures it in
three languages.

An override is one value for every call, so isFactoryPreset cannot answer by
name. It stays false: the dropdown's delete row (shown for a user preset
only) is then rendered in the "preset dropdown open" state and measured.
In this stub a factory preset therefore shows a delete row too. That is the
stub, not the page: no delete row on a factory preset, the translated faces,
save, load, delete and prev / next against a list that changes are
tests/ui_preset_probe.js, which brings its own preset model.

Nothing here is typed by hand. The sources:

  the param-dump binary      O-AmbiComp-param-dump (getParameters() walk on a
                             constructed processor): the ID set and order,
                             numSteps, defaultNorm, getText at 0 / 1 and at
                             the default. With --dump <binary> it is run live
                             and must equal .planning/params.tsv byte for
                             byte; without it the committed TSV is read.
  .planning/parameter-spec.md  the contract table (it restates kParams): type,
                             min, max, step, skew, default, choices.
  Source/AmbiCompParamIds.h  kParams itself: cross-check only (every numeric
                             field and every choice string of the spec row).
  Source/FactoryPresets.h    the factory preset names (the quoted names of
                             the table; 8 to 10, unique, none a parameter ID).

Floats are rounded to float32 and written as that float's double value: what
WebSliderRelay sends the page (a float range converted to a JSON double, e.g.
skew 0.30000001192092896).

Every cross-check failure exits 1 and writes nothing. Two runs on the same
inputs produce the same bytes.

Usage: python3 tests/ui-stub/gen-overrides.py [--dump <param-dump binary>]
"""

import hashlib
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
PLUGIN = HERE.parent.parent
DUMP_TSV = PLUGIN / ".planning" / "params.tsv"
SPEC_MD = PLUGIN / ".planning" / "parameter-spec.md"
PARAM_IDS_H = PLUGIN / "Source" / "AmbiCompParamIds.h"
FACTORY_H = PLUGIN / "Source" / "FactoryPresets.h"
STUB_USER_PRESETS = ["Preset A", "Preset B"]   # the generic stub's own two non-default names
OUT = HERE / "generic-overrides.json"

EXPECTED = 19
EXPECTED_COUNTS = {"float": 12, "bool": 4, "choice": 3}
errors = []


def fail(msg):
    errors.append(msg)


def f32(value):
    """The float32 nearest `value`, as its double value."""
    return struct.unpack("<f", struct.pack("<f", float(value)))[0]


def rel_path(p):
    return str(p.relative_to(PLUGIN))


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def read_dump(text):
    cols, rows = None, []
    for line in text.split("\n"):
        line = line.rstrip("\r")
        if not line.strip():
            continue
        if line.startswith("#"):
            maybe = [c.strip() for c in line.lstrip("#").strip().split("\t")]
            if "id" in maybe and "defaultNorm" in maybe:
                cols = maybe
            continue
        if cols is None:
            continue
        cells = line.split("\t")
        rows.append({c: (cells[i] if i < len(cells) else "") for i, c in enumerate(cols)})
    return rows


def read_spec(text):
    """Rows of the parameter table, in order: dicts keyed by the header cells."""
    rows, cols = [], None
    for line in text.split("\n"):
        if not line.startswith("|"):
            if cols is not None and rows:
                break
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if cols is None:
            if cells and cells[0] == "ID":
                cols = cells
            continue
        if set(cells[0]) <= set("-: "):
            continue
        row = dict(zip(cols, cells))
        row["ID"] = row["ID"].strip("`")
        rows.append(row)
    return rows


def read_factory_names(text, param_ids):
    """The quoted preset names of FactoryPresets.h, in table order.

    Comments and preprocessor lines are removed; a string literal that is a
    parameter ID is not a name. The same rule as tests/ui_preset_probe.js.
    """
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    text = "\n".join(line for line in text.split("\n") if not line.lstrip().startswith("#"))
    names = []
    for lit in re.findall(r'"((?:[^"\\]|\\.)*)"', text):
        if lit in param_ids or lit in names:
            continue
        names.append(lit)
    return names


def read_kparams(text):
    """Rows of kParams: id, type, min, max, step, skew, default, choices."""
    ids = dict(re.findall(r'inline constexpr const char\* (\w+)\s*=\s*"([^"]+)";', text))
    body = text[text.index("kParams\n{{"):]
    rows = []
    pattern = re.compile(
        r'\{ ParamIDs::(\w+),\s*"[^"]*",\s*ParamType::(\w+),\s*'
        r'(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*'
        r'"[^"]*",\s*(\d+),\s*\{([^}]*)\}\s*\}')
    for m in pattern.finditer(body):
        rows.append({
            "id": ids.get(m.group(1), "?" + m.group(1)),
            "type": m.group(2).lower(),
            "min": float(m.group(3)), "max": float(m.group(4)),
            "step": float(m.group(5)), "skew": float(m.group(6)),
            "default": float(m.group(7)),
            "choices": re.findall(r'"([^"]*)"', m.group(9)),
            "numChoices": int(m.group(8)),
        })
    return rows


def text_matches(text, value):
    """True when a host text ("-18.0", "120") names `value` to its own display
    precision: within half a unit of its last printed decimal."""
    m = re.search(r"(-?\d+)(?:\.(\d+))?", text or "")
    if not m:
        return False
    shown = float(m.group(0))
    tol = 0.5 * 10.0 ** -(len(m.group(2) or ""))
    return abs(shown - value) <= tol * (1.0 + 1e-9) + 1e-6 * max(1.0, abs(value))


def main(argv):
    binary = None
    if len(argv) == 3 and argv[1] == "--dump":
        binary = Path(argv[2])
    elif len(argv) != 1:
        print(__doc__.split("Usage:")[1].strip(), file=sys.stderr)
        return 2

    dump_bytes = DUMP_TSV.read_bytes()

    if binary is not None:
        live = subprocess.run([str(binary)], check=True, capture_output=True).stdout
        if live != dump_bytes:
            fail("the live param-dump output differs from .planning/params.tsv")

    dump = read_dump(dump_bytes.decode("utf-8"))
    spec_text = SPEC_MD.read_text(encoding="utf-8")
    spec = read_spec(spec_text)
    table = read_kparams(PARAM_IDS_H.read_text(encoding="utf-8"))

    for label, rows in (("params.tsv", dump), ("parameter-spec.md", spec), ("kParams", table)):
        if len(rows) != EXPECTED:
            fail(f"{label} has {len(rows)} rows, expected {EXPECTED}")

    sliders, toggles, combos, defaults = {}, {}, {}, {}
    counts = {}

    for d, s, k in zip(dump, spec, table):
        pid = d["id"]
        if pid != s["ID"] or pid != k["id"]:
            fail(f"order differs: dump {pid} / spec {s['ID']} / kParams {k['id']}")
            continue

        kind = s["Type"]
        counts[kind] = counts.get(kind, 0) + 1
        if kind != k["type"]:
            fail(f"{pid}: type spec {kind} vs kParams {k['type']}")

        lo, hi, step, skew = float(s["Min"]), float(s["Max"]), float(s["Step"]), float(s["Skew"])
        for name, a, b in (("min", lo, k["min"]), ("max", hi, k["max"]), ("step", step, k["step"]), ("skew", skew, k["skew"])):
            if abs(a - b) > 1e-9:
                fail(f"{pid}: {name} spec {a} vs kParams {b}")

        flags = d.get("flags", "").split(",")
        norm = float(d["defaultNorm"])

        if kind == "float":
            if int(d["numSteps"]) != 2147483647 or "discrete" in flags:
                fail(f"{pid}: the dump does not list it as continuous")
            if not text_matches(d["textAtMin"], lo) or not text_matches(d["textAtMax"], hi):
                fail(f"{pid}: getText at 0 / 1 ({d['textAtMin']}, {d['textAtMax']}) vs range {lo} .. {hi}")

            default = float(s["Default"])
            if abs(default - k["default"]) > 1e-9:
                fail(f"{pid}: default spec {default} vs kParams {k['default']}")
            if not text_matches(d["defaultText"], default):
                fail(f"{pid}: defaultText {d['defaultText']} vs default {default}")

            # The dump's defaultNorm against the range: ((def - lo) / (hi - lo)) ^ skew.
            expect = ((default - lo) / (hi - lo)) ** skew if hi != lo else 0.0
            if abs(norm - expect) > 2e-6:
                fail(f"{pid}: defaultNorm {norm} vs {expect:.6f} from range and skew")

            if s["Unit"] != d.get("label", ""):
                fail(f"{pid}: unit spec '{s['Unit']}' vs dump label '{d.get('label', '')}'")

            sliders[pid] = {
                "start": f32(lo),
                "end": f32(hi),
                "skew": f32(skew),
                "interval": f32(step),
                "def": f32(default),
                "label": d.get("label", ""),
            }
            defaults[pid] = f32(default)

        elif kind == "bool":
            if "boolean" not in flags or int(d["numSteps"]) != 2:
                fail(f"{pid}: the dump does not list it as boolean")
            if s["Default"] not in ("Off", "On") or d["defaultText"] != s["Default"]:
                fail(f"{pid}: default spec {s['Default']} vs dump {d['defaultText']}")
            on = s["Default"] == "On"
            if (norm >= 0.5) != on or (k["default"] >= 0.5) != on:
                fail(f"{pid}: default {s['Default']} vs defaultNorm {norm} / kParams {k['default']}")
            toggles[pid] = on

        elif kind == "choice":
            choices = [c.strip() for c in s["Choices"].split(", ")]
            if choices != k["choices"] or len(choices) != k["numChoices"]:
                fail(f"{pid}: choices spec {choices} vs kParams {k['choices']} ({k['numChoices']})")
            if int(d["numSteps"]) != len(choices):
                fail(f"{pid}: numSteps {d['numSteps']} vs {len(choices)} choices")
            if s["Default"] not in choices:
                fail(f"{pid}: default {s['Default']} is not one of {choices}")
                continue
            index = choices.index(s["Default"])
            if index != int(round(k["default"])) or abs(norm - index / max(1, len(choices) - 1)) > 1e-6:
                fail(f"{pid}: default index {index} vs kParams {k['default']} / defaultNorm {norm}")
            if d["textAtMin"] != choices[0] or d["textAtMax"] != choices[-1] or d["defaultText"] != choices[index]:
                fail(f"{pid}: getText ({d['textAtMin']}, {d['textAtMax']}, {d['defaultText']}) vs choices {choices} / default {index}")
            combos[pid] = {"choices": choices, "def": index}

        else:
            fail(f"{pid}: unknown type {kind}")

    if counts != EXPECTED_COUNTS:
        fail(f"type counts {counts}, expected {EXPECTED_COUNTS}")
    if len(combos.get("detector_order", {}).get("choices", [])) != 8:
        fail("detector_order does not have 8 choices")
    for pid in ("sc_hpf", "sc_lpf"):
        if abs(sliders.get(pid, {}).get("skew", 1.0) - f32(0.3)) > 1e-12:
            fail(f"{pid}: skew is not 0.3")

    if errors:
        for e in errors:
            print("gen-overrides: " + e, file=sys.stderr)
        print(f"gen-overrides: {len(errors)} cross-check failure(s); nothing written", file=sys.stderr)
        return 1

    if not FACTORY_H.exists():
        print(f"gen-overrides: {rel_path(FACTORY_H)} not found; nothing written", file=sys.stderr)
        return 1
    factory_bytes = FACTORY_H.read_bytes()
    factory = read_factory_names(factory_bytes.decode("utf-8"), {r["id"] for r in table})
    if not 8 <= len(factory) <= 10:
        print(f"gen-overrides: {len(factory)} factory names parsed from {rel_path(FACTORY_H)}: {factory}; nothing written",
              file=sys.stderr)
        return 1
    preset_list = sorted(factory + [n for n in STUB_USER_PRESETS if n not in factory], key=str.lower)

    doc = {
        "_why": (
            "GENERATED by tests/ui-stub/gen-overrides.py -- do not edit; re-run it. "
            "The generic stub seeds sliders from .planning/params.tsv, which has no skew and no step "
            "(the stub uses skew 1, interval 0), gives every combo four one-character choices and "
            "invents a value for a native function it does not model. These are the 12 sliders' real "
            "ranges (skew 0.3 on sc_hpf and sc_lpf), the 4 toggle defaults, the 3 combos' choice lists "
            "and default indices, and the two page natives the stub does not model: getParamDefaults "
            "(the shape PluginEditor.cpp returns) and pageReady. getPresetList is the factory names of "
            "Source/FactoryPresets.h plus the stub's Preset A and Preset B, sorted without regard to "
            "case; loadPreset is true, so a click on a factory row puts its name in the bar. An "
            "override is one value for every call, so isFactoryPreset cannot answer by name: it is "
            "false, which renders the dropdown's delete row for measurement (in this stub under a "
            "factory preset too; the page's own rule is tests/ui_preset_probe.js). Float32 values are "
            "written as the doubles the relays send."
        ),
        "_source": {
            rel_path(DUMP_TSV): "sha256:" + sha256(dump_bytes),
            rel_path(SPEC_MD): "sha256:" + sha256(SPEC_MD.read_bytes()),
            rel_path(PARAM_IDS_H): "sha256:" + sha256(PARAM_IDS_H.read_bytes()),
            rel_path(FACTORY_H): "sha256:" + sha256(factory_bytes),
        },
        "sliders": sliders,
        "toggles": toggles,
        "combos": combos,
        "natives": {
            "getParamDefaults": defaults,
            "pageReady": True,
            "getPresetList": preset_list,
            "loadPreset": True,
            "isFactoryPreset": False,
        },
    }

    text = json.dumps(doc, indent=2, ensure_ascii=False) + "\n"
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"gen-overrides: wrote {rel_path(OUT)} ({len(sliders)} sliders, {len(toggles)} toggles, {len(combos)} combos, {len(factory)} factory + {len(preset_list) - len(factory)} stub preset names)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
