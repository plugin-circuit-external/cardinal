#!/usr/bin/env python3
"""components.py <folder>: knobs, ports, switches and rails for Rack's componentlibrary.hpp, drawn from scratch.

Rack's own files (src/Rack/res/ComponentLibrary) are CC-BY-NC-4.0 and can't be in a bundle that anyone may pass on.
Module panels depend on the names and sizes, so those are the same; the drawings are new and CC0, like Cardinal's own.
"""
import os
import sys

SIZES = """
    ADAT 29.52341 30.23832, BefacoBigKnob 73.7008 73.70403, BefacoBigKnob_bg 73.7008 73.70403, BefacoPush_0 28 28,
    BefacoPush_1 28 28, BefacoSlidePot 8.59132 104, BefacoSlidePotHandle 11.7 19.27,
    BefacoSwitch 27.993454 31.564199, BefacoSwitch_0 27.99345 31.5642, BefacoSwitch_1 27.99345 31.5642,
    BefacoSwitch_2 27.99345 31.5642, BefacoTinyKnobWhite_bg 25.51182 25.51204,
    BefacoTinyPointBlack 25.51182 25.51204, CKD6_0 28 27.99588, CKD6_1 28 27.99588,
    CKSSThreeHorizontal_0 28.34766 13.457, CKSSThreeHorizontal_1 28.34766 13.457,
    CKSSThreeHorizontal_2 28.34766 13.457, CKSSThree_0 13.457 28.34766, CKSSThree_1 13.457 28.34766,
    CKSSThree_2 13.457 28.34766, CKSS_0 14 20.64111, CKSS_1 14 20.64111, CL1362 35 35,
    Davies1900hBlack 36 36.0015, Davies1900hBlack_bg 36 36.0015, Davies1900hLargeBlack 54 54.00225,
    Davies1900hLargeBlack_bg 54 54.00225, Davies1900hLargeRed 54 54.0024, Davies1900hLargeRed_bg 54 54.0024,
    Davies1900hLargeWhite 54 54.0024, Davies1900hLargeWhite_bg 54 54.0024, Davies1900hRed 36 36.0016,
    Davies1900hRed_bg 36 36.0016, Davies1900hWhite 36 36.0016, Davies1900hWhite_bg 36 36.0016, LargeLight 5mm 5mm,
    MIDI_DIN 48.1875 48.19141, MediumLight 3mm 3mm, NKK_0 31.99986 43.88251, NKK_1 31.99986 43.88251,
    NKK_2 31.99986 43.88251, PB61303 28.3477 28.3476, PJ301M-dark 23.7 23.7, PJ301M 23.7 23.7,
    PJ3410 29.3532 29.35706, Plug 33 33, PlugPort 15.8003 15.8003, Rail-hcdark 304 380, Rail-light 304 380,
    Rail 304 380, Rogan1PBlue 31.3984 31.39844, Rogan1PBlue_fg 31.3984 31.39844, Rogan1PGreen 31.3984 31.39844,
    Rogan1PGreen_fg 31.3984 31.39844, Rogan1PRed 31.3984 31.39844, Rogan1PRed_fg 31.3984 31.39844,
    Rogan1PSBlue 39.6836 39.68359, Rogan1PSBlue_fg 39.6836 39.68359, Rogan1PSGreen 39.6836 39.68359,
    Rogan1PSGreen_fg 39.6836 39.68359, Rogan1PSRed 39.6836 39.68359, Rogan1PSRed_fg 39.6836 39.68359,
    Rogan1PSWhite 39.6836 39.68359, Rogan1PSWhite_fg 39.6836 39.68359, Rogan1PS_bg 39.6836 39.68359,
    Rogan1PWhite 31.3984 31.39844, Rogan1PWhite_fg 31.3984 31.39844, Rogan1P_bg 31.3984 31.39844,
    Rogan2PBlue 34.29297 34.29298, Rogan2PBlue_fg 34.29297 34.29298, Rogan2PGreen 34.29297 34.29298,
    Rogan2PGreen_fg 34.29297 34.29298, Rogan2PRed 34.29297 34.29298, Rogan2PRed_fg 34.29297 34.29298,
    Rogan2PSBlue 43.34375 43.34759, Rogan2PSBlue_fg 43.34375 43.34759, Rogan2PSGreen 43.34375 43.34759,
    Rogan2PSGreen_fg 43.34375 43.34759, Rogan2PSRed 43.34375 43.34759, Rogan2PSRed_fg 43.34375 43.34759,
    Rogan2PSWhite 43.34375 43.34759, Rogan2PSWhite_fg 43.34375 43.34759, Rogan2PS_bg 43.34375 43.34759,
    Rogan2PWhite 34.29297 34.29298, Rogan2PWhite_fg 34.29297 34.29298, Rogan2P_bg 34.29297 34.29298,
    Rogan2SGray 43.34375 43.34759, Rogan2SGray_fg 43.34375 43.34759, Rogan2S_bg 43.34375 43.34759,
    Rogan3PBlue 41.76172 41.76172, Rogan3PBlue_fg 41.76172 41.76172, Rogan3PGreen 41.76172 41.76172,
    Rogan3PGreen_fg 41.76172 41.76172, Rogan3PRed 41.76172 41.76172, Rogan3PRed_fg 41.76172 41.76172,
    Rogan3PSBlue 51.84375 51.83984, Rogan3PSBlue_fg 51.84375 51.83984, Rogan3PSGreen 51.84375 51.83984,
    Rogan3PSGreen_fg 51.84375 51.83984, Rogan3PSRed 51.84375 51.83984, Rogan3PSRed_fg 51.84375 51.83984,
    Rogan3PSWhite 51.84375 51.83984, Rogan3PSWhite_fg 51.84375 51.83984, Rogan3PS_bg 51.84375 51.83984,
    Rogan3PWhite 41.76172 41.76172, Rogan3PWhite_fg 41.76172 41.76172, Rogan3P_bg 41.76172 41.76172,
    Rogan5PSGray 59.52734 59.52736, Rogan5PSGray_fg 59.52734 59.52736, Rogan5PS_bg 59.52734 59.52736,
    Rogan6PSWhite 89.11328 89.12107, Rogan6PSWhite_fg 89.11328 89.12107, Rogan6PS_bg 89.11328 89.12107,
    RoundBigBlackKnob 45 45.00001, RoundBigBlackKnob_bg 45 45.00001, RoundBlackKnob 28.34759 28.34768,
    RoundBlackKnob_bg 28.34759 28.34768, RoundHugeBlackKnob 53.85929 53.85937,
    RoundHugeBlackKnob_bg 53.85929 53.85937, RoundLargeBlackKnob 35.99997 36, RoundLargeBlackKnob_bg 35.99997 36,
    RoundSmallBlackKnob 22.67578 22.67581, RoundSmallBlackKnob_bg 22.67578 22.67581, ScrewBlack 15 14.99889,
    ScrewSilver 15 14.9989, SmallLight 2mm 2mm, SynthTechAlco 44.80079 44.79687,
    SynthTechAlco_bg 44.80079 44.79687, TL1105_0 15.36 15.35774, TL1105_1 15.36 15.35774, TinyLight 1mm 1mm,
    Trimpot 17.85552 17.85938, Trimpot_bg 17.85552 17.85938, USB_B 30.8984 34.58212, VCVBezel 21.26028 21.25987,
    VCVButton_0 17.9996 18, VCVButton_1 17.9996 18, VCVSlider 19.84258 76.53516, VCVSliderHandle 4.3204 11.74218,
    VCVSliderLight 4.3202701 6.00001
"""

COLORS = {"Blue": "#2f6fb4", "Green": "#3b9a52", "Red": "#c0392b", "White": "#e8e8e8", "Gray": "#8d9196", "Black": "#2a2b2e"}


def circle(x, y, r, fill, extra=""):
    return f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{r:.3f}" fill="{fill}" {extra}/>'


def rect(x, y, w, h, fill, rx=0.0, extra=""):
    return f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}" rx="{rx:.3f}" fill="{fill}" {extra}/>'


def color_of(name, default):
    return next((value for key, value in COLORS.items() if key in name), default)


def knob(name, w, h):
    x, y, r = w / 2, h / 2, min(w, h) / 2
    if name.endswith("_bg"):
        # does not turn: a shadow and the rim
        return [circle(x, y, r, "#000000", 'fill-opacity="0.35"'), circle(x, y, r * 0.94, "#17181a")]
    if name.endswith("_fg"):
        return [circle(x, y, r * 0.52, color_of(name, "#8d9196")), circle(x, y, r * 0.42, "#ffffff", 'fill-opacity="0.12"')]
    body = "#2a2b2e" if name.startswith("Rogan") else color_of(name, "#d9d9d9" if name in ("SynthTechAlco", "BefacoBigKnob") else "#2a2b2e")
    pointer = "#1b1c1e" if body in ("#e8e8e8", "#d9d9d9") else "#f2f2f2"
    shapes = [circle(x, y, r * 0.88, body), circle(x, y, r * 0.72, "#ffffff", 'fill-opacity="0.07"')]
    if name.startswith("Rogan") and "P" not in name[5:8]:
        pointer = "#f2f2f2"
    width = max(1.1, r * 0.11)
    return shapes + [rect(x - width / 2, y - r * 0.86, width, r * 0.5, pointer, width / 2)]


def switch(name, w, h):
    """Position 0 is at the bottom, or on the left."""
    position = int(name[-1]) if name[-1].isdigit() else 0
    steps = 3 if any(key in name for key in ("Three", "NKK", "Befaco")) else 2
    shapes = [rect(0.5, 0.5, w - 1, h - 1, "#1a1b1d", 2.5), rect(1.5, 1.5, w - 3, h - 3, "#3a3c40", 1.8)]
    if w > h:
        step = (w - 4) / steps
        return shapes + [rect(2 + step * position, 2, step, h - 4, "#e4e4e4", 1.5), rect(2 + step * (position + 0.5) - 0.5, 4, 1, h - 8, "#77797d")]
    step = (h - 4) / steps
    top = 2 + step * (steps - 1 - position)
    return shapes + [rect(2, top, w - 4, step, "#e4e4e4", 1.5), rect(4, top + step / 2 - 0.5, w - 8, 1, "#77797d")]


def button(name, w, h):
    x, y, r = w / 2, h / 2, min(w, h) / 2
    pressed = name.endswith("_1")
    return [circle(x, y, r * 0.98, "#1a1b1d"), circle(x, y, r * 0.84, "#56585d"),
            circle(x, y, r * (0.66 if pressed else 0.72), "#a9abaf" if pressed else "#d6d7d9")]


def port(name, w, h):
    x, y, r = w / 2, h / 2, min(w, h) / 2
    ring, inner = ("#4b4d52", "#6b6e74") if "dark" in name else ("#c9cacc", "#a4a6aa")
    return [circle(x, y, r * 0.98, "#000000", 'fill-opacity="0.3"'), circle(x, y, r * 0.93, ring), circle(x, y, r * 0.72, inner),
            circle(x, y, r * 0.52, "#0d0d0e")]


def rail(name, w, h):
    base, metal, hole = {"Rail": ("#2c2d30", "#a2a4a8", "#3c3e42"), "Rail-light": ("#cfcfd1", "#ececee", "#9b9da1"),
                         "Rail-hcdark": ("#000000", "#2a2b2e", "#0a0a0b")}[name]
    shapes = [rect(0, 0, w, h, base)]
    for top in (0, h - 15):
        shapes += [rect(0, top, w, 15, metal), rect(0, top + 13.5, w, 1.5, "#000000", 0, 'fill-opacity="0.25"')]
        # one thread for each of the 20 HP (15.2 px)
        shapes += [circle(7.6 + 15.2 * i, top + 7.5, 3.4, hole) for i in range(20)]
    return shapes


def light(name, w, h):
    return [circle(w / 2, h / 2, w / 2, "#3a3c40")]


def draw(name, w, h):
    x, y, r = w / 2, h / 2, min(w, h) / 2
    if name.startswith("Rail"):
        return rail(name, w, h)
    if name.endswith("Light") and name != "VCVSliderLight":
        return light(name, w, h)
    if name.startswith(("PJ", "CL1362", "ADAT", "MIDI_DIN", "USB_B")):
        return port(name, w, h)
    if name.startswith(("CKSS", "NKK", "BefacoSwitch")):
        return switch(name, w, h)
    if name.startswith(("CKD6", "TL1105", "VCVButton", "BefacoPush", "PB61303", "VCVBezel")):
        return button(name, w, h)
    if name.startswith("Screw"):
        head = "#2c2d30" if name == "ScrewBlack" else "#c4c6c9"
        slot = "#0d0d0e" if name == "ScrewBlack" else "#6b6e74"
        return [circle(x, y, 6.2, head), rect(x - 3.6, y - 0.7, 7.2, 1.4, slot), rect(x - 0.7, y - 3.6, 1.4, 7.2, slot)]
    if name == "Plug":
        # tinted with the colour of the cable
        return [circle(x, y, 10.8, "#ffffff"), circle(x, y, 10.8, "#000000", 'fill-opacity="0.18"'), circle(x, y, 9.4, "#ffffff")]
    if name == "PlugPort":
        return [circle(x, y, 6.5, "#d5d6d8"), circle(x, y, 5.6, "#8d9196"), circle(x, y, 4.8, "#0d0d0e")]
    if name in ("VCVSlider", "BefacoSlidePot"):
        return [rect(x - 2.6, 0.5, 5.2, h - 1, "#17181a", 2.6), rect(x - 0.7, 4, 1.4, h - 8, "#000000")]
    if name in ("VCVSliderHandle", "BefacoSlidePotHandle"):
        return [rect(0, 0, w, h, "#e4e4e4", 1), rect(0, y - 0.6, w, 1.2, "#3a3c40")]
    if name == "VCVSliderLight":
        return [rect(0, 0, w, h, "#3a3c40", 1)]
    return knob(name, w, h)


folder = sys.argv[1]
os.makedirs(folder, exist_ok=True)
for entry in SIZES.replace("\n", " ").split(","):
    name, width, height = entry.split()
    w, h = (float(v.removesuffix("mm")) for v in (width, height))
    with open(os.path.join(folder, name + ".svg"), "w", encoding="utf-8") as file:
        file.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {w} {h}">'
                   + "".join(draw(name, w, h)) + "</svg>\n")
