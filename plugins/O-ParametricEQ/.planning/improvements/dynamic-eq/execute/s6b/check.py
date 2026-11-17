#!/usr/bin/env python3
"""S6b check: blob012 (0.12.0 save), blob011 (0.11.0 load + save of it),
blob012b (0.12.0 load + save of blob011), blob012self (0.12.0 load + save of
blob012). JUCE copyXmlToBinary format: magic
0x21324356, uint32 size, UTF-8 XML. Exit 0 when S6b passes and its control
fails as designed."""

import struct
import sys
import xml.etree.ElementTree as ET


def read(path):
    raw = open(path, "rb").read()
    magic, size = struct.unpack("<II", raw[:8])
    assert magic == 0x21324356, "%s: not a JUCE XML blob" % path
    root = ET.fromstring(raw[8:8 + size].rstrip(b"\0").decode("utf-8"))
    params = {p.get("id"): p.get("value") for p in root.iter("PARAM")}
    return root, params


def s6b(p012, root011, p011):
    dyn012 = {k: v for k, v in p012.items() if "_dyn_" in k}
    dyn011 = {k: v for k, v in p011.items() if "_dyn_" in k}
    same = sum(1 for k, v in dyn012.items() if dyn011.get(k) == v)
    nondefault = sum(1 for k, v in dyn012.items() if float(v) not in (0.0, -30.0, 10.0, 150.0))
    ok = (len(dyn012) == 120 and len(dyn011) == 120 and same == 120
          and nondefault > 60 and root011.get("stateVersion") == "1")
    return ok, "dyn in 0.12.0 blob %d (non-default %d); kept by 0.11.0 %d, equal %d; 0.11.0 stateVersion %s" % (
        len(dyn012), nondefault, len(dyn011), same, root011.get("stateVersion"))


def main():
    root012, p012 = read(sys.argv[1])
    root011, p011 = read(sys.argv[2])
    root012b, p012b = read(sys.argv[3])
    _, pself = read(sys.argv[4])

    ok, detail = s6b(p012, root011, p011)
    print("[%s] S6b 0.12.0 blob through the 0.11.0 build: the 120 dyn children kept with their values  %s"
          % ("PASS" if ok else "FAIL", detail))

    exact = sum(1 for k, v in pself.items() if p012b.get(k) == v)
    near = sum(1 for k, v in p012.items()
               if k in p012b and abs(float(p012b[k]) - float(v)) <= 1e-6 * max(1.0, abs(float(v))))
    ulp = [k for k, v in p012.items() if p012b.get(k) != v]
    home = (exact == 316 and len(pself) == 316 and near == 316 and len(p012) == 316
            and root012b.get("stateVersion") == "2" and root012.get("stateVersion") == "2")
    print("[%s] S6b 0.12.0 -> 0.11.0 -> 0.12.0: 316 / 316 equal to a direct 0.12.0 reopen, within 1e-6 of the source, stateVersion 2  "
          "exact vs reopen %d / %d; near source %d / %d; text differs from source (one-ULP reopen drift): %s" % (
              "PASS" if home else "FAIL", exact, len(pself), near, len(p012), ", ".join(ulp) or "none"))

    # Control: the same check on a 0.11.0 save that LOST one dyn child must fail.
    lost = dict(p011)
    lost.pop("b07_dyn_threshold", None)
    ctl_ok, ctl_detail = s6b(p012, root011, lost)
    print("[%s] S6bn control: one dyn child dropped from the 0.11.0 save fails the check  %s"
          % ("PASS" if not ctl_ok else "FAIL", ctl_detail))

    sys.exit(0 if ok and home and not ctl_ok else 1)


if __name__ == "__main__":
    main()
