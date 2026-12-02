#!/usr/bin/env python3
"""Checks that the ASIO SDK files in third_party/asiosdk are Steinberg's, byte for byte.

They were taken from a copy of ASIO SDK 2.3.4 on GitHub (jcelerier/asio-2, commit 496a076, "initial commit of
version 2.3.4"), because steinberg.net could not be reached when they were added; that copy had LF line endings
where Steinberg's files have CRLF, which were then restored. This downloads the SDK from Steinberg
(https://www.steinberg.net/asiosdk, which redirects to the current zip) and compares every file byte for byte,
line endings included: a difference of any kind fails.

  python3 tools/check_asiosdk.py [--zip path/to/downloaded.zip]
"""
import argparse, hashlib, io, os, sys, urllib.request, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.path.join(HERE, "..", "third_party", "asiosdk")
URL = "https://www.steinberg.net/asiosdk"
# the zip the files were checked against: ASIO-SDK_2.3.4_2025-10-15.zip, as downloaded by the build on 2026-12-03
PINNED_SHA256 = "d5ebf0c20dd2c5f43771fd0c1418f4b361bf52434ee670097cfa6b3a335e2eca"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--zip", help="use this zip instead of downloading")
    ap.add_argument("--save", help="keep the downloaded zip here")
    a = ap.parse_args()
    if a.zip:
        data = open(a.zip, "rb").read()
    else:
        req = urllib.request.Request(URL, headers={"User-Agent": "opus17-ci"})
        with urllib.request.urlopen(req, timeout=60) as r:
            print("downloaded", r.geturl())
            data = r.read()
    sha = hashlib.sha256(data).hexdigest()
    print("zip sha256", sha, len(data), "bytes", "(the zip checked before)" if sha == PINNED_SHA256 else "(NOT the zip checked before: a new SDK?)")
    if a.save:
        open(a.save, "wb").write(data)
    z = zipfile.ZipFile(io.BytesIO(data))
    names = [n for n in z.namelist() if not n.endswith("/")]
    # the SDK's top folder in the zip (if any), found from a file that is only there once
    anchors = [n for n in names if n == "common/asio.h" or n.endswith("/common/asio.h")]
    if len(anchors) != 1:
        print("common/asio.h is not in the zip once:", anchors)
        return 1
    top = anchors[0][: -len("common/asio.h")]
    print("SDK folder in the zip:", top or "(top level)")
    ok = True
    for root, _, files in os.walk(SDK):
        for f in sorted(files):
            rel = os.path.relpath(os.path.join(root, f), SDK).replace(os.sep, "/")
            match = [n for n in names if n == top + rel]
            if not match:
                print(f"{rel}: not in the zip")
                ok = False
                continue
            ours = open(os.path.join(root, f), "rb").read()
            theirs = z.read(match[0])
            same = ours == theirs
            how = ""
            if not same:
                norm = lambda b: b.replace(b"\r\n", b"\n")
                if norm(ours) == norm(theirs):
                    how = ": line endings only"
                else:
                    ol, tl = norm(ours).split(b"\n"), norm(theirs).split(b"\n")
                    k = next((i for i in range(min(len(ol), len(tl))) if ol[i] != tl[i]), min(len(ol), len(tl)))
                    how = f": first difference at line {k + 1}: ours {ol[k][:80] if k < len(ol) else b'(end)'!r} / Steinberg's {tl[k][:80] if k < len(tl) else b'(end)'!r}"
            print(f"{rel}: {'identical' if same else 'DIFFERENT'} ({match[0]}){how}")
            ok = ok and same
    print("ASIO SDK FILES MATCH STEINBERG'S" if ok else "ASIO SDK FILES DO NOT MATCH")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
