#!/usr/bin/env python3
"""Checks that the ASIO SDK files in third_party/asiosdk are Steinberg's, byte for byte.

They were taken from a copy of ASIO SDK 2.3.4 on GitHub (jcelerier/asio-2, commit 496a076, "initial commit of
version 2.3.4"), because steinberg.net could not be reached when they were added. This downloads the SDK from
Steinberg (https://www.steinberg.net/asiosdk, which redirects to the current zip) and compares every file.
Line endings are compared as they are: a difference of any kind fails.

  python3 tools/check_asiosdk.py [--zip path/to/downloaded.zip]
"""
import argparse, hashlib, io, os, sys, urllib.request, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.path.join(HERE, "..", "third_party", "asiosdk")
URL = "https://www.steinberg.net/asiosdk"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--zip", help="use this zip instead of downloading")
    a = ap.parse_args()
    if a.zip:
        data = open(a.zip, "rb").read()
    else:
        req = urllib.request.Request(URL, headers={"User-Agent": "opus17-ci"})
        with urllib.request.urlopen(req, timeout=60) as r:
            print("downloaded", r.geturl())
            data = r.read()
    print("zip sha256", hashlib.sha256(data).hexdigest(), len(data), "bytes")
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
            print(f"{rel}: {'identical' if same else 'DIFFERENT'} ({match[0]})")
            ok = ok and same
    print("ASIO SDK FILES MATCH STEINBERG'S" if ok else "ASIO SDK FILES DO NOT MATCH")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
