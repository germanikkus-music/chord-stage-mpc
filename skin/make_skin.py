"""Builds Chord Stage's skins/ folder: the ui.json layout from the SDK's tools/gen_ui.py, plus a
big Now / Next display across the top half of the PLAY page, which ui.json cannot express.

The PLAY page in ui.json leaves its first two rows empty; this script puts there:
    NOW   the chord you just played        (parameter "Now",  large)
    NEXT  the chord to play next            (parameter "Next", very large, accent colour)
    STEP  where you are in the progression  (parameter "Step")
    STYLE the preset's style                 (parameter "Style", small, in the NEXT panel)
    PART  the Song Form part you're in       (parameter "Part", small, in the NEXT panel)
The SONG page gets PART and NEXT the same way, large, beside its two controls. The FREE page gets
NOW, PART and SONG BPM, and the chord of each white key on a drawn keyboard.
Each is a Label of type "Value" bound to its parameter, so the MPC redraws it whenever the
plugin reports the parameter changed.

Run after changing ui.json, after one normal build (it needs build/params.json):

    python3 skin/make_skin.py          (from the project folder)
    python3 ../mpc-plugin-builder-sdk/tools/build.py .

build.py then copies skins/ verbatim instead of generating the UI.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
SDK = os.environ.get("MPC_SDK") or os.path.join(os.path.dirname(PROJECT), "mpc-plugin-builder-sdk")

FONT = "Titillium Web"
WHITE, MUTED, ACCENT = "ffffffff", "ff8a8a8e", "ff9b63ff"   # ACCENT = the violet UI kit


def label(name, kind, bounds, height, colour, style="Regular", justification="left verticallyCentred",
          param_handle=None, text=None, case="Original"):
    data = {"version": 1,
            "textStyle": {"version": 1, "font": {"version": 1, "name": FONT, "style": style, "height": float(height)},
                          "colour": colour, "justification": justification, "case": case},
            "type": kind, "handleName": "Data"}
    if text is not None:
        data["text"] = text
    return {"version": 2,
            "componentData": {"version": 1, "name": name, "type": "Label", "data": data},
            "handle remapping": {"version": 1, "map": [{"key": "Data", "value": param_handle}] if param_handle else []},
            "bounds": {"version": 1, "acceptsHWFocus": "No", "showWhenDataModelInvalid": "Show",
                       "whenVisible": "Always", "boundsType": "Absolute", "bounds": bounds}}


def restart_button(param_handle, bounds="248 236 168 56"):
    data = {"version": 2, "onImage": "restart_on.png", "offImage": "restart_off.png", "buttonId": 1,
            "numButtonsInGroup": 1, "handleName": "Data", "gestureBehaviour": "Instant"}
    return {"version": 2,
            "componentData": {"version": 1, "name": "restart", "type": "Button", "data": data},
            "handle remapping": {"version": 1, "map": [{"key": "Data", "value": param_handle}]},
            "bounds": {"version": 1, "acceptsHWFocus": "No", "showWhenDataModelInvalid": "Show",
                       "whenVisible": "Always", "boundsType": "Absolute", "bounds": bounds}}


def main():
    params_path = os.path.join(PROJECT, "build", "params.json")
    if not os.path.isfile(params_path):
        sys.exit("build/params.json is missing: run tools/build.py once first")
    params = json.load(open(params_path))["params"]
    handle = {p["name"]: "Parameter %d" % p["index"] for p in params}
    for need in ("Now", "Next", "Step", "Restart", "Style", "Part", "Prog Chords", "File Chords", "Song BPM", "Next Key", "Key 1", "Key 12"):
        if need not in handle:
            sys.exit("parameter %s not found in build/params.json" % need)

    tmp = tempfile.mkdtemp()
    try:
        subprocess.check_call([sys.executable, os.path.join(SDK, "tools", "gen_ui.py"), "--params", params_path,
                               "--ui", os.path.join(PROJECT, "ui.json"), "--out", tmp,
                               "--kit-cache", os.path.join(PROJECT, "build"),
                               "--assets-dir", os.path.join(PROJECT, "assets")])
        tui_path = os.path.join(tmp, "TUI.json")
        tui = json.load(open(tui_path))
        # These two show names that depend on the Style: the skin must not replace the plugin's own text
        baked = {r["key"] for r in tui["pageData"].get("replacementStrings", [])}
        for name in ("Progression", "Prog File", "Section"):
            if handle[name] in baked:
                sys.exit("%s has a fixed list of names in the skin; it must show the plugin's text" % name)
        play = next(t for t in tui["pageData"]["tabs"] if t["tabName"] == "PLAY")
        comps = play["componentDefinition"]["componentsData"]
        # Rows 1-2 of the grid (y 45..303) are free: NOW + STEP on the left, NEXT big on the right
        comps += [
            # Headings are "Name" labels (the parameter's name in capitals): fixed "Text" labels do
            # not draw on the MPC (seen on a Live III, OS 3.10.1)
            label("now heading", "Name", "40 40 380 34", 26, MUTED, param_handle=handle["Now"], case="Upper Case"),
            # The MPC draws label text at about 2/3 of font.height (Live III, OS 3.10.1), so sizes are set high
            label("now value", "Value", "40 74 400 120", 110, WHITE, "SemiBold", param_handle=handle["Now"]),
            label("step heading", "Name", "40 200 380 34", 26, MUTED, param_handle=handle["Step"], case="Upper Case"),
            label("step value", "Value", "40 232 200 64", 44, WHITE, param_handle=handle["Step"]),
            label("next heading", "Name", "450 40 810 34", 26, ACCENT, "SemiBold", "horizontallyCentred verticallyCentred", param_handle=handle["Next"], case="Upper Case"),
            label("next value", "Value", "450 70 810 230", 200, ACCENT, "Bold", "horizontallyCentred verticallyCentred",
                  param_handle=handle["Next"]),   # about 130 px on screen: "A#maj9#11/C" still fits
            # The preset's Style, small in the NEXT panel's bottom-left corner: it decides which
            # progressions and files the Progression / Prog File dials offer
            label("style heading", "Name", "474 266 90 30", 24, MUTED, param_handle=handle["Style"], case="Upper Case"),
            label("style value", "Value", "552 266 360 30", 26, WHITE, param_handle=handle["Style"]),
            label("part heading", "Name", "930 266 80 30", 24, MUTED, param_handle=handle["Part"], case="Upper Case"),
            label("part value", "Value", "1000 266 250 30", 26, WHITE, param_handle=handle["Part"]),
            # The actual chords, in the gap under the Progression and Prog File dials' descriptive names
            label("prog chords", "Value", "352 456 264 28", 28, ACCENT, param_handle=handle["Prog Chords"]),
            label("file chords", "Value", "672 456 264 28", 28, ACCENT, param_handle=handle["File Chords"]),
            # Restart: a one-button group bound to the Restart switch. Tapping sets it On; the plugin goes
            # back to step 1 and sets it Off again, so the picture pops back. Last, so nothing covers its taps.
            restart_button(handle["Restart"]),
        ]
        song = next(t for t in tui["pageData"]["tabs"] if t["tabName"] == "SONG")
        song["componentDefinition"]["componentsData"] += [
            label("song part heading", "Name", "370 50 400 34", 26, MUTED, param_handle=handle["Part"], case="Upper Case"),
            label("song part value", "Value", "370 90 440 120", 84, WHITE, "SemiBold", param_handle=handle["Part"]),
            label("song step heading", "Name", "370 222 80 34", 26, MUTED, param_handle=handle["Step"], case="Upper Case"),
            label("song step value", "Value", "450 214 200 50", 40, WHITE, param_handle=handle["Step"]),
            label("song next heading", "Name", "820 50 420 34", 26, ACCENT, "SemiBold", param_handle=handle["Next"], case="Upper Case"),
            label("song next value", "Value", "820 90 430 120", 100, ACCENT, "Bold", param_handle=handle["Next"]),
        ]
        # FREE: the chord you played, the next one, the song's tempo, and each key's chord on the drawn keyboard
        free = next(t for t in tui["pageData"]["tabs"] if t["tabName"] == "FREE")
        kw = 1218 / 7.0
        whites = {0: 0, 2: 1, 4: 2, 5: 3, 7: 4, 9: 5, 11: 6}     # a black key sits on the line after the white one below it
        cell = lambda i: (33 + whites[i] * kw, 540, kw) if i in whites else (33 + (whites[i - 1] + 0.7) * kw, 436, kw * 0.6)
        free["componentDefinition"]["componentsData"] += [
            label("free now heading", "Name", "690 50 300 34", 26, MUTED, param_handle=handle["Now"], case="Upper Case"),
            label("free now value", "Value", "690 90 270 110", 84, WHITE, "Bold", param_handle=handle["Now"]),
            label("free next heading", "Name", "970 50 270 34", 26, ACCENT, "SemiBold", param_handle=handle["Next"], case="Upper Case"),
            label("free next value", "Value", "970 90 280 110", 84, ACCENT, "Bold", param_handle=handle["Next"]),
            label("free step heading", "Name", "690 236 80 34", 26, MUTED, param_handle=handle["Step"], case="Upper Case"),
            label("free step value", "Value", "766 230 190 46", 38, WHITE, param_handle=handle["Step"]),
            label("free bpm heading", "Name", "970 236 130 34", 26, MUTED, param_handle=handle["Song BPM"], case="Upper Case"),
            label("free bpm value", "Value", "1104 230 140 46", 38, WHITE, param_handle=handle["Song BPM"]),
        ] + [
            label("key %d" % (i + 1), "Value", "%d %d %d 40" % (round(cell(i)[0]), cell(i)[1], round(cell(i)[2])), 32, WHITE, "SemiBold",
                  "horizontallyCentred verticallyCentred", param_handle=handle["Key %d" % (i + 1)]) for i in range(12)
        ] + [
            restart_button(handle["Restart"], "398 84 168 56"),   # where column 2's first knob would be; last, so it gets the taps
        ]
        for img in ("restart_on.png", "restart_off.png"):
            shutil.copy(os.path.join(PROJECT, "assets", img), os.path.join(tmp, img))
        json.dump(tui, open(tui_path, "w"), indent=4)
        out = os.path.join(PROJECT, "skins")
        if os.path.isdir(out):
            shutil.rmtree(out)
        shutil.copytree(tmp, out)
        print("wrote", out)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
