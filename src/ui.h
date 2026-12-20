#pragma once
#include <map>
#include <cctype>
#include <charconv>
#include <string_view>

inline int indexAfter(string_view s, string_view mark) {
    auto p = s.rfind(mark);
    if (p == s.npos)
        return -1;
    p += mark.size();
    int n = -1;
    auto r = from_chars(s.data() + p, s.data() + s.size(), n);
    return r.ec == errc() && n >= 0 && n < 5000 ? n : -1;
}
inline bool has(string_view s, string_view sub) { return s.find(sub) != s.npos; }
inline void replaceAll(string& s, string_view from, string_view to) {
    for (size_t pos = 0; (pos = s.find(from, pos)) != s.npos; pos += to.size())
        s.replace(pos, from.size(), to);
}
inline string clean(string s) {
    replaceAll(s, "\xc2\xb1", "plus or minus ");
    replaceAll(s, "<#wireless_5>", "The Wi-Fi symbol");
    replaceAll(s, "<#antenna_5>", "the five-bar symbol");
    replaceAll(s, "<#slowdown_1>", "the processing load indicator");
    replaceAll(s, "\xe3\x83\xbb\xe3\x83\xbb\xe3\x83\xbb", ". ");
    if (s.find('\xee') != s.npos)
        s = commandSymbols(s);
    static const map<string, string> symbols = {{"updown", "Up or down"},
                                                {"leftright", "Left or right"},
                                                {"decide", "Confirm button"},
                                                {"cancel", "Back button"},
                                                {"menu", "Menu button"},
                                                {"start", "Start"},
                                                {"select", "View button"},
                                                {"l1", "Left bumper"},
                                                {"r1", "Right bumper"},
                                                {"l2", "Left trigger"},
                                                {"r2", "Right trigger"},
                                                {"l3", "Left stick click"},
                                                {"r3", "Right stick click"},
                                                {"x", "X"},
                                                {"y", "Y"},
                                                {"a", "A"},
                                                {"b", "B"},
                                                {"rb", "right bumper"},
                                                {"lb", "left bumper"},
                                                {"rt", "right trigger"},
                                                {"lt", "left trigger"},
                                                {"ls", "left stick"},
                                                {"rs", "right stick"},
                                                {"lsb", "left stick click"},
                                                {"rsb", "right stick click"},
                                                {"view", "View button"},
                                                {"arrow_all", "D pad"},
                                                {"gold", "gold"},
                                                {"wallbound", "Wall bounce"},
                                                {"screw", "Screw"},
                                                {"homing", "Homing"},
                                                {"command_blank", ""},
                                                {"power", "Power crush"},
                                                {"ragedrive", "Rage Drive"},
                                                {"rageart", "Rage Art"},
                                                {"infinity", "Infinite"},
                                                {"up", "Up"},
                                                {"down", "Down"},
                                                {"right", "Right"},
                                                {"left", "Left"},
                                                {"cmark", "check mark"},
                                                {"assist", ""},
                                                {"invsub", ""},
                                                {"br", " "}};
    replaceAll(s, "\xe3\x80\x80", " ");
    replaceAll(s, "&amp;", "&");
    replaceAll(s, "&nbsp;", " ");
    replaceAll(s, "&lt;", "<");
    replaceAll(s, "&gt;", ">");
    string t;
    for (size_t j = 0; j < s.size(); j++) {
        if (s[j] == '<') {
            auto k = s.find('>', j + 1);
            if (k != s.npos && k - j < 150) {
                auto key = s.substr(j + 1, k - j - 1);
                if (key.starts_with("#"))
                    key.erase(0, 1);
                auto it = symbols.find(key);
                if (it != symbols.end())
                    t += " " + it->second + " ";
                else if (!key.empty() && s[j + 1] == '#')
                    t += " " + key + " ";
                else if (has(key, "br") || key == "/p")
                    t += " ";
                j = k;
                continue;
            }
        }
        t += s[j];
    }
    string r;
    for (unsigned char ch : t) {
        if (ch <= 32) {
            if (!r.empty() && r.back() != ' ')
                r += ' ';
        } else
            r += char(ch);
    }
    if (!r.empty() && r.back() == ' ')
        r.pop_back();
    replaceAll(r, "checkmarks check mark", "checkmarks");
    replaceAll(r, "Menu button button", "Menu button");
    replaceAll(r, "Confirm button Confirm", "Confirm");
    replaceAll(r, "Back button Back", "Back");
    replaceAll(r, "Rage Art Rage Art ", "Rage Art. ");
    if (r == "Rage Art Rage Art")
        r = "Rage Art";
    replaceAll(r, " .", ".");
    return r;
}
// Screen readers commonly suppress isolated punctuation. Only convert a
// complete, punctuation-only caption; normal dialogue retains its inflection.
inline string readableCaption(string s) {
    string marks = s;
    replaceAll(marks, "\xe2\x80\xa6", "...");
    replaceAll(marks, "\xef\xbc\x81", "!");
    replaceAll(marks, "\xef\xbc\x9f", "?");
    replaceAll(marks, "\xe2\x80\x94", "-");
    replaceAll(marks, " ", "");
    if (marks.empty() || marks.find_first_not_of("?!.-") != string::npos)
        return s;
    if (has(marks, "?") && has(marks, "!"))
        return "Surprise";
    if (has(marks, "?"))
        return "Question mark";
    if (has(marks, "!"))
        return "Exclamation";
    return has(marks, "-") ? "Dash" : "Ellipsis";
}
inline string joined(const string& a, const string& b) {
    if (a.empty())
        return b;
    if (b.empty() || b == a)
        return a;
    return a + (string_view(".!?:").find(a.back()) != string_view::npos ? " " : ". ") + b;
}
struct Dialog {
    string body, choice, guide, lastPage;
    map<int, string> buttons, parts;
    U player = 0;
    ULONGLONG guideWhen = 0;
    bool active = false, document = false, first = false, changed = false, scrolling = false,
         bodyChanged = false;
    int selected = -1;
    string repeat() const { return joined(joined(body, choice), guide); }
    string current() const { return active ? choice : string{}; }
    // These dialogs scroll by one line per tap. Only announce the newly exposed
    // words when the pages overlap. F8 always gives the full current page.
    string exposed() const {
        if (!document || lastPage.empty() || first || lastPage == body)
            return body;
        for (size_t length = min(body.size(), lastPage.size()); length >= 32; --length) {
            if (lastPage.compare(lastPage.size() - length, length, body, 0, length) == 0)
                return clean(body.substr(length));
            if (body.compare(body.size() - length, length, lastPage, 0, length) == 0)
                return clean(body.substr(0, body.size() - length));
        }
        return body;
    }
    void observe(const Event& e) {
        string_view p = e.path;
        if (p.starts_with("_root."))
            p.remove_prefix(6);
        bool text = e.type == 'T' || e.type == 'H';
        if (text && p.starts_with("HelpArea") && p.ends_with("DT_Help_mc")) {
            guide = clean(e.value);
            guideWhen = e.when;
            return;
        }
        if (!p.starts_with("WindowArea_mc") && !p.starts_with("WindowArea_L_mc") &&
            !p.starts_with("WindowArea_S_mc"))
            return;
        if (p.find('.') == p.npos && (e.value == "End" || e.value == "Off" || e.value == "Close")) {
            if (e.player == player)
                *this = Dialog{};
            return;
        }
        int n = indexAfter(p, ".Button_L");
        if (n < 0)
            n = indexAfter(p, ".Button_S");
        if (n < 0)
            n = indexAfter(p, ".Button_");
        if (n < 0)
            n = indexAfter(p, ".Button");
        int part = p.ends_with("DT_Message_mc")    ? 1
                   : p.ends_with("DT_Title_mc")    ? 0
                   : p.ends_with("DT_Message2_mc") ? 2
                   : p.ends_with("DT_Message3_mc") ? 3
                   : p.ends_with("DT_Page_mc")     ? 4
                                                   : indexAfter(p, ".DT_Message_L");
        if (text && (part >= 0 || n >= 0) && player != e.player) {
            string help = e.when - guideWhen < 200 ? guide : string{};
            *this = Dialog{};
            guide = help;
            player = e.player;
        }
        if (e.player != player)
            return;
        if (p.ends_with(".T7_ESRBrating_mc") && e.value == "US" && body.ends_with("ESRB rating of:")) {
            body = joined(body, "T for Teen");
            changed = bodyChanged = true;
            return;
        }
        if (text && p.ends_with("DT_ButtonHelp_mc")) {
            guide = clean(e.value);
            return;
        }
        if (part >= 0 && text) {
            parts[part] = clean(e.value);
            string t;
            for (auto& piece : parts)
                t = joined(t, piece.second);
            if (t.empty())
                return;
            if (!active)
                first = true;
            bodyChanged = bodyChanged || body != t || !active;
            changed = changed || bodyChanged;
            body = t;
            active = true;
        }
        if (p.ends_with("ScrollBar_mc")) {
            document = true;
            scrolling = e.value == "On";
        }
        if (n < 0)
            return;
        if (text) {
            buttons[n] = clean(e.value);
            if (n == selected) {
                changed = changed || choice != buttons[n];
                choice = buttons[n];
            }
        } else if (e.value == "Select" || e.value == "Normal_Select") {
            if (first || buttons.size() > 1 || (buttons[n] != "OK" && buttons[n] != "Ok") || document)
                changed = changed || selected != n;
            selected = n;
            choice = buttons[n];
            scrolling = false;
        }
        // Loss and result menus have buttons but no message body.
        if (!active && !choice.empty())
            active = first = changed = true;
    }
    string take() {
        if (!active || !changed)
            return {};
        string result;
        if (first || choice.empty() || (bodyChanged && !document))
            result = exposed();
        if (!choice.empty())
            result = (document && !first) ? joined(choice, result) : joined(result, choice);
        if (first)
            result = joined(result, guide);
        if (document && first && scrolling)
            result = joined(
                "Use up and down to scroll. F8 repeats the visible page. Choices unlock at the end",
                result);
        lastPage = body;
        changed = first = bodyChanged = false;
        return result;
    }
};
