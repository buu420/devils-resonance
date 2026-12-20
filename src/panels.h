#pragma once
#include "profile.h"

struct Tile {
    string state, price;
    bool locked = false, color = false;
    void observe(const Event& e, string_view p) {
        if (p.ends_with("DT_PRICE_mc")) {
            if (e.type == 'T' || e.type == 'H')
                price = clean(e.value);
            else if (e.value == "Off")
                price.clear();
        } else if (p.ends_with("Icon_State_mc")) {
            state = e.value == "Equip" ? "Equipped" : e.value == "New" ? "New" : "";
        } else if (p.ends_with("Icon_Color_mc"))
            color = e.value == "On";
        else if (e.value.starts_with("Lock"))
            locked = true;
    }
    string description() const {
        string s = state;
        if (locked)
            s = joined(s, "Locked");
        if (!price.empty())
            s = joined(s, price + " Fight Money");
        return color ? joined(s, "Color adjustable") : s;
    }
};

struct Collection {
    bool enabled = false, inside = false;
    string complete, package, label, category, total, collection;
    int panel = 0, number = 0, logo = 0;
    map<int, bool> fresh;
    Tile tiles[31];
    string line() const {
        if (!inside)
            return joined(
                joined(logo && fresh.contains(logo) && fresh.at(logo) ? "Gallery. New" : "Gallery",
                       collection),
                joined(complete, package));
        auto s = joined(category, label);
        if (unsigned(panel) < size(tiles))
            s = joined(s, tiles[panel].description());
        if (number > 0)
            s = joined(s, "Item " + to_string(number));
        if (!total.empty())
            s = joined(s, "Total " + total);
        return s;
    }
    bool observe(const Event& e, string_view p, bool& trigger) {
        if (p.starts_with("Gallery_Logo_mc.Logo_Select_mc.Logo_")) {
            int i = indexAfter(p, ".Logo_");
            if (p.ends_with("Icon_State_mc"))
                fresh[i] = e.value == "New";
            if (e.value == "Select") {
                enabled = true;
                inside = false;
                logo = i;
                trigger = true;
            }
            return true;
        }
        if (p == "Thumb_L_mc.Logo_FadeOut_mc.Logo_mc") {
            string v = e.value;
            if (v == "SP")
                collection = "Special";
            else if (v == "TTT" || v == "TTT2")
                collection = v == "TTT" ? "Tekken Tag Tournament" : "Tekken Tag Tournament 2";
            else {
                replaceAll(v, "TK", "Tekken ");
                collection = v;
            }
            return true;
        }
        if (p == "Thumb_L_mc.Percentage_mc.DT_COMPLETE_mc") {
            complete = clean(e.value);
            package.clear();
            return true;
        }
        if (p.ends_with(".DT_PRICE_PACKAGE_mc")) {
            package = clean(e.value);
            replaceAll(package, "(s)", "s");
            if (!package.empty())
                package += " Fight Money";
            return true;
        }
        if (p == "Gallery_Thumbnail_mc") {
            enabled = true;
            inside = e.value != "End";
            trigger = true;
            return true;
        }
        if (p == "MovieCursor" || p == "ArtworkCursor") {
            int tile, item;
            if (sscanf_s(e.value.c_str(), "%d %d", &tile, &item) == 2) {
                panel = tile;
                number = item;
            }
            return true;
        }
        if (p.starts_with("Gallery_Thumbnail_mc.")) {
            if (p.ends_with(".Category_Select_mc")) {
                category = e.value == "Movie" ? "Movies" : "Artworks";
                inside = enabled = true;
                trigger = true;
            }
            if (p.ends_with(".DT_ITEM_TOTAL_NUM_mc")) {
                total = clean(e.value);
                replaceAll(total, "/", " of ");
            }
            int i = indexAfter(p, ".Thumb_");
            if (i > 0 && unsigned(i) < size(tiles)) {
                if (e.value == "Lock_HideImg")
                    tiles[i] = {};
                if ((p.ends_with(".DT_PRICE_mc") && e.type == 'T') ||
                    (e.value == "Normal" && !has(p, ".Icon_")))
                    tiles[i] = {};
                tiles[i].observe(e, p);
            }
            return true;
        }
        if (enabled && p.ends_with("DT_Info_L0_mc") && !e.value.empty()) {
            if (inside) {
                label = clean(e.value);
                replaceAll(label, "??? : ", "");
                replaceAll(label, " : ", ". ");
                trigger = true;
            }
            return true;
        }
        return false;
    }
};

// Describe the actual on-screen chip rather than infer a hue from a grid
// column. These are approximate names; keep the exact cursor location too.
struct Palette {
    string swatches[72], saved[10];
    // The preview update may precede the corresponding movie cursor by a
    // frame. Keep the last two distinct coordinates, including while held.
    struct Point {
        int x = -1, y = -1;
        string name;
    } preview[2];
    static string describe(unsigned rgb) {
        int r = rgb >> 16 & 255, g = rgb >> 8 & 255, b = rgb & 255;
        int hi = (std::max)({r, g, b}), lo = (std::min)({r, g, b}), span = hi - lo;
        if (hi <= 24)
            return "Black";
        if (span < 12)
            return hi < 60    ? "Charcoal"
                   : hi < 105 ? "Dark gray"
                   : hi < 165 ? "Gray"
                   : hi < 216 ? "Light gray"
                   : hi < 239 ? "Pale gray"
                              : "White";
        float hue = hi == r   ? (g - b) * 60.f / span
                    : hi == g ? 120.f + (b - r) * 60.f / span
                              : 240.f + (r - g) * 60.f / span;
        if (hue < 0)
            hue += 360;
        if (hue >= 15 && hue < 44) {
            if (lo >= 155)
                return hue < 28 ? "Peach" : "Beige";
            if (hi < 190)
                return lo > 80 ? "Tan" : hi < 116 ? "Dark brown" : "Brown";
        }
        if (hue < 15 || hue >= 345) {
            if (lo > 150)
                return "Light pink";
            if (lo > 90)
                return "Salmon pink";
        }
        const char* family = hue < 15    ? "red"
                             : hue < 42  ? "orange"
                             : hue < 68  ? "yellow"
                             : hue < 94  ? "yellow green"
                             : hue < 152 ? "green"
                             : hue < 172 ? "turquoise"
                             : hue < 196 ? "cyan"
                             : hue < 253 ? "blue"
                             : hue < 290 ? "purple"
                             : hue < 325 ? "magenta"
                             : hue < 345 ? "pink"
                                         : "red";
        if (hi < 153)
            return string("Dark ") + family;
        if (lo >= 164)
            return string("Pale ") + family;
        if (lo >= 91)
            return string("Light ") + family;
        if (hi >= 221 && lo <= 38)
            return string("Bright ") + family;
        return family;
    }
    bool observe(string_view path, const string& data) {
        if (path == "GradientPreview") {
            int a, b;
            unsigned rgb;
            if (sscanf_s(data.c_str(), "%d %d %x", &a, &b, &rgb) == 3) {
                if (preview[0].x != a || preview[0].y != b)
                    preview[1] = std::move(preview[0]);
                preview[0] = {a, b, describe(rgb)};
            }
            return true;
        }
        if (path != "SwatchColor" && path != "SlotColor")
            return false;
        int i;
        unsigned color;
        if (sscanf_s(data.c_str(), "%d %x", &i, &color) != 2)
            return true;
        if (path == "SwatchColor" && unsigned(i) < size(swatches))
            swatches[i] = describe(color);
        if (path == "SlotColor" && unsigned(i) < size(saved))
            saved[i] = (color >> 24) ? describe(color) : "Empty";
        return true;
    }
};
struct Wardrobe {
    Palette palette;
    enum View { None, Fighters, Slots, Items, Player, Color, Viewer } view = None;
    string fighter, slots[11], states[65], category, name, total, command, colorMode;
    int portrait = 1, slot = 1, panel = 1, rarity = 0, part = 1, swatchX = 0, swatchY = 0, gx = 0,
        gy = 0, saved = 0;
    Tile tiles[32];
    map<int, int> indices;
    string awaitingPrice[32];
    bool copy = false, frame = true, guide = true;
    string viewerActions[15];
    string controls() const {
        string out;
        for (auto& entry : viewerActions)
            out = joined(out, entry);
        return out;
    }
    string line() const {
        switch (view) {
        case Viewer:
            return joined(joined("Model viewer", fighter),
                          joined(frame ? "Camera frame on" : "Camera frame off",
                                 guide ? "Help on. F7 for controls" : "Help off"));
        case Fighters:
            return fighter.empty()
                       ? ""
                       : joined("Character customization", joined(fighter, states[portrait]));
        case Slots:
            return joined(joined(fighter, (copy ? "Copy to slot " : "Slot ") + to_string(slot)),
                          slots[slot]);
        case Color: {
            string location;
            if (colorMode == "Saved colors")
                location = "Slot " + to_string(saved + 1);
            else if (colorMode == "Gradient")
                location = "X " + to_string(gx) + ", Y " + to_string(gy);
            else
                location = "Row " + to_string(swatchY + 1) + ", column " + to_string(swatchX + 1);
            string chip;
            if (colorMode == "Swatches" && unsigned(swatchX) < 8 && unsigned(swatchY) < 9)
                chip = palette.swatches[swatchX + 8 * swatchY];
            if (colorMode == "Gradient")
                for (const auto& point : palette.preview)
                    if (point.x == gx && point.y == gy) {
                        chip = point.name;
                        break;
                    }
            if (colorMode == "Saved colors" && unsigned(saved) < 10)
                chip = palette.saved[saved];
            return joined(joined("Part " + to_string(part), colorMode), joined(chip, location));
        }
        case Items:
        case Player: {
            string s = joined(category, name);
            int active = panel;
            if (view == Player) {
                int number = -1;
                sscanf_s(total.c_str(), "%d", &number);
                active = 0;
                for (auto& kv : indices)
                    if (kv.second == number) {
                        active = kv.first;
                        break;
                    }
            }
            if (unsigned(active) < size(tiles))
                s = joined(s, tiles[active].description());
            if (rarity > 0 && view == Items)
                s = joined(s, to_string(rarity) + (rarity == 1 ? " star" : " stars"));
            return joined(joined(s, command), total);
        }
        default:
            return {};
        }
    }
    bool observe(const Event& e, string_view p, bool& trigger) {
        const string& v = e.value;
        if (e.type == 'Z') {
            if (palette.observe(p, v))
                return true;
            int x, y;
            if (sscanf_s(v.c_str(), "%d %d", &x, &y) != 2)
                return false;
            if (p == "EditorFighter" && unsigned(x) < 8 && unsigned(y) < 8) {
                portrait = x + 8 * y + 1;
                auto a = v.find(' ', v.find(' ') + 1);
                fighter = a != string::npos ? v.substr(a + 1) : "";
                if (fighter.empty())
                    fighter = "Character " + to_string(portrait);
                trigger = view == Fighters;
            } else if ((p == "EditorSlot" || p == "EditorCopy") && unsigned(x) < 5 && unsigned(y) < 2) {
                slot = x + 5 * y + 1;
                copy = p == "EditorCopy";
                trigger = view == Slots;
            } else if (p == "EditorItem" && unsigned(x) < 5 && unsigned(y) < 5) {
                panel = x + y * 5 + 1;
                trigger = view == Items;
            } else if (p == "PlayerTile" && x > 0 && x <= 25)
                indices[x] = y;
            else if (p == "Gradient") {
                gx = x;
                gy = y;
                trigger = view == Color && colorMode == "Gradient";
            } else if (p == "Swatch") {
                swatchX = x;
                swatchY = y;
                trigger = view == Color && colorMode == "Swatches";
            } else if (p == "SavedColor") {
                saved = x;
                trigger = view == Color && colorMode == "Saved colors";
            } else
                return false;
            return true;
        }
        if (p == "Character_Select_mc" && e.site >= 0x46df20 && e.site < 0x46fa00) {
            view = v == "Start" ? Fighters : None;
            trigger = view != None;
            return true;
        }
        if (p.starts_with("Character_Select_mc.Icon_Chara_") && e.site == 0x473e45) {
            int i = indexAfter(p, "Icon_Chara_");
            if (unsigned(i) < size(states))
                states[i] = v == "Off" ? "" : v;
            return true;
        }
        if (p.starts_with("CharaSlot_Select_mc")) {
            int i = indexAfter(p, ".Slot_");
            if (unsigned(i) < size(slots) && p.find('.', p.find('.') + 1) == p.npos)
                slots[i] = v == "Empty" ? "Empty" : "Occupied";
            if (p == "CharaSlot_Select_mc") {
                view = v == "Start" ? Slots : None;
                trigger = view == Slots;
                copy = false;
            }
            return true;
        }
        if (p.starts_with("Character_Viewer_mc")) {
            int button = indexAfter(p, ".DT_BUTTON_VIEW_");
            if (unsigned(button) < size(viewerActions))
                viewerActions[button] = clean(v);
            if (p == "Character_Viewer_mc") {
                if (v == "Start" || v == "Return_Viewer") {
                    view = Viewer;
                    guide = true;
                    frame = true;
                    trigger = true;
                }
                if (v == "End") {
                    view = Items;
                    trigger = true;
                }
                if (v == "FrameOut" || v == "FrameIn") {
                    frame = v == "FrameIn";
                    trigger = view == Viewer;
                }
            }
            if (p.ends_with(".Button_View_mc") && view == Viewer && (v == "On" || v == "Off")) {
                guide = v == "On";
                trigger = true;
            }
            return true;
        }
        if (p == "Color_Palette_mc") {
            view = v == "Start" ? Color : Items;
            trigger = true;
            return true;
        }
        if (p.starts_with("Color_Palette_mc.")) {
            if (p.ends_with(".Category_Select_mc")) {
                part = indexAfter(v, "Category_");
                trigger = view == Color;
            }
            if (p.ends_with(".Palette_mc")) {
                colorMode = has(v, "Gradation") ? "Gradient" : "Swatches";
                trigger = view == Color;
            }
            if (p.ends_with("Cursor_Swatchies_mc") && v == "Select") {
                colorMode = "Swatches";
                trigger = view == Color;
            }
            if (p.ends_with("Cursor_Gradation_mc") && (v == "Blue" || v == "Select")) {
                colorMode = "Gradient";
                trigger = view == Color;
            }
            if (p.ends_with("Cursor_CustomColor_mc") && has(v, "Select") && v != "Select_Normal") {
                colorMode = "Saved colors";
                trigger = view == Color;
            }
            return true;
        }
        if (p == "Character_Customize_mc" || p == "Player_Customize_mc") {
            if (v == "End")
                view = None;
            if (v == "Start") {
                view = p == "Character_Customize_mc" ? Items : Player;
                trigger = true;
            }
            return true;
        }
        bool player = p.starts_with("Player_Customize_mc.");
        if (!player && !p.starts_with("Character_Customize_mc."))
            return false;
        if (p.ends_with("DT_ITEM_CATEGORY_mc"))
            category = clean(v);
        if (p.ends_with("DT_ITEM_NAME_mc")) {
            name = clean(v);
            trigger = view == Player || view == Items;
        }
        if (p.ends_with("DT_ITEM_COMMAND_mc"))
            command = clean(v);
        if (p.ends_with(".Rarity_mc"))
            rarity = indexAfter(v, "Rarity_");
        if (p.ends_with("DT_ITEM_TOTAL_NUM_mc")) {
            total = clean(v);
            replaceAll(total, " / ", "/");
            replaceAll(total, "/", " of ");
            trigger = view == Player || view == Items;
        }
        auto i = indexAfter(p, ".Icon_Item_");
        if (i > 0 && unsigned(i) < size(tiles)) {
            // A player list sends its price immediately before Normal. The
            // costume grid sends Normal first, then price and color labels.
            if (player && p.ends_with("DT_PRICE_mc") && e.type == 'T') {
                awaitingPrice[i] = clean(v);
                return true;
            }
            if (p.ends_with("_mc") && p.rfind('.') == p.rfind(".Icon_Item_") &&
                (v == "Normal" || v == "Lock")) {
                if (!player && v == "Normal")
                    tiles[i] = {};
                if (player) {
                    tiles[i] = {};
                    tiles[i].price = exchange(awaitingPrice[i], {});
                }
            }
            tiles[i].observe(e, p);
            if (player && p.ends_with(".Icon_State_mc") && e.site != 0x50587b && e.site != 0x505937)
                tiles[i].state = v == "Off" ? "" : v;
        }
        return true;
    }
};
