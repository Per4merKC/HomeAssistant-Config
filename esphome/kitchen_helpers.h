#pragma once
#include <string>
#include <cstdlib>
#include <algorithm>
#include <cctype>

// Small helpers for reading the pipe-separated lists Home Assistant sends.

// Number of entries in "a|b|c" (0 for empty / unknown / unavailable).
inline int kt_count(const std::string &s) {
  if (s.empty() || s == "unknown" || s == "unavailable") return 0;
  int n = 1;
  for (char c : s) if (c == '|') n++;
  return n;
}

// Entry number i (0-based) from "a|b|c", or "" if out of range.
inline std::string kt_part(const std::string &s, int i) {
  if (kt_count(s) == 0 || i < 0) return "";
  int cur = 0;
  size_t start = 0;
  while (true) {
    size_t end = s.find('|', start);
    if (cur == i) return s.substr(start, end == std::string::npos ? std::string::npos : end - start);
    if (end == std::string::npos) return "";
    start = end + 1;
    cur++;
  }
}

// Position of val in "a|b|c", or -1.
inline int kt_index_of(const std::string &s, const std::string &val) {
  int n = kt_count(s);
  for (int i = 0; i < n; i++) if (kt_part(s, i) == val) return i;
  return -1;
}

// "Expired", "Today", "Tomorrow" or "3 days left".
inline std::string kt_when(const std::string &days) {
  if (days.empty()) return "";
  int d = atoi(days.c_str());
  if (d < 0) return "Expired";
  if (d == 0) return "Today";
  if (d == 1) return "Tomorrow";
  return std::to_string(d) + " days left";
}

inline std::string kt_upper(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
  return s;
}

// Label with a dimmed count after it (needs recolor: true on the LVGL label).
inline std::string kt_with_count(const std::string &label, const std::string &n) {
  if (n.empty()) return label;
  return label + "  #8A8278 " + n + "#";
}

// "< Back" using the LVGL left-arrow symbol (U+F053).
inline std::string kt_back() { return std::string("\xEF\x81\x93 Back"); }

// ---------- Browse menu: [Back, Use soon, categories A-Z] ----------
inline int kt_menu_len(const std::string &cats) { return 2 + kt_count(cats); }

inline std::string kt_menu_text(int i, int soon_n, const std::string &cats, const std::string &counts) {
  if (i < 0 || i >= kt_menu_len(cats)) return "";
  if (i == 0) return kt_back();
  if (i == 1) return kt_with_count("Use soon", std::to_string(soon_n));
  return kt_with_count(kt_part(cats, i - 2), kt_part(counts, i - 2));
}

// ---------- Items in one category: [Back, items A-Z] ----------
// Items arrive sorted by category, then name, so a category's items are contiguous.
// item_cats holds each item's category position in cats.
inline void kt_cat_range(const std::string &item_cats, int ci, int &start, int &len) {
  start = -1;
  len = 0;
  if (ci < 0) return;
  std::string key = std::to_string(ci);
  int n = kt_count(item_cats);
  for (int i = 0; i < n; i++) {
    if (kt_part(item_cats, i) == key) {
      if (start < 0) start = i;
      len++;
    }
  }
}

inline std::string kt_item_text(int i, int start, int len, const std::string &names, const std::string &amts) {
  if (i == 0) return kt_back();
  if (i < 1 || i > len || start < 0) return "";
  int k = start + i - 1;
  return kt_with_count(kt_part(names, k), kt_part(amts, k));
}

// Leftover dish icon (Material Design Icons glyph, from the "mdi_icons" font),
// guessed from the name. Keep this in sync with the same keyword table in the
// Leftovers dashboard tile (lovelace.dashboard_fridge, kt_leftover_tile template).
inline bool kt_has(const std::string &hay, const char *needle) {
  return hay.find(needle) != std::string::npos;
}

inline std::string kt_leftover_icon(std::string name) {
  std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
  if (kt_has(name, "taco") || kt_has(name, "burrito")) return "\xF3\xB0\x9D\xA2";        // mdi:taco
  if (kt_has(name, "pizza")) return "\xF3\xB0\x90\x89";                                  // mdi:pizza
  if (kt_has(name, "burger") || kt_has(name, "sandwich")) return "\xF3\xB0\x9A\x85";     // mdi:hamburger
  if (kt_has(name, "noodle") || kt_has(name, "ramen") || kt_has(name, "pasta") || kt_has(name, "spaghetti")) return "\xF3\xB1\x85\xBE"; // mdi:noodles
  if (kt_has(name, "soup") || kt_has(name, "chili") || kt_has(name, "stew")) return "\xF3\xB0\x99\x9A"; // mdi:pot-steam
  if (kt_has(name, "rice") || kt_has(name, "bowl")) return "\xF3\xB0\x98\x97";           // mdi:bowl-mix
  if (kt_has(name, "chicken") || kt_has(name, "drumstick") || kt_has(name, "turkey")) return "\xF3\xB1\x90\x9F"; // mdi:food-drumstick
  if (kt_has(name, "fish")) return "\xF3\xB0\x88\xBA";                                   // mdi:fish
  if (kt_has(name, "salad") || kt_has(name, "vegetable")) return "\xF3\xB0\x84\x8F";     // mdi:carrot
  return "\xF3\xB0\xA9\xB0";                                                             // mdi:silverware-fork-knife
}

// Does the item with this product id (from inv_ids) belong to the named category
// (as it appears in inv_cats)? Used to branch knob behavior for Condiments.
inline bool kt_in_category(const std::string &ids, const std::string &item_cats,
                            const std::string &cats, const std::string &pid,
                            const char *cat_name) {
  int k = kt_index_of(ids, pid);
  if (k < 0) return false;
  int ci = kt_index_of(cats, cat_name);
  if (ci < 0) return false;
  return kt_part(item_cats, k) == std::to_string(ci);
}

// "1 left", "None left" or "" from an amount string, after using one.
inline std::string kt_left_after_one(const std::string &amt) {
  if (amt.empty()) return "";
  float a = atof(amt.c_str()) - 1.0f;
  if (a <= 0.0f) return "None left";
  char buf[16];
  if (a == (int) a) snprintf(buf, sizeof(buf), "%d left", (int) a);
  else snprintf(buf, sizeof(buf), "%.1f left", a);
  return std::string(buf);
}
