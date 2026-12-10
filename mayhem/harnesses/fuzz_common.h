// Shared helpers for the simpleini fuzz harnesses. Byte 0 of every input is a set of option bits;
// the rest is the INI document handed to the library's public loader.
#pragma once
#include <cstddef>
#include <cstdint>

enum {
  OPT_UTF8 = 1 << 0,      // CSimpleIniTempl(bIsUtf8)
  OPT_MULTIKEY = 1 << 1,  // bMultiKey
  OPT_MULTILINE = 1 << 2, // bMultiLine
  OPT_QUOTES = 1 << 3,    // SetQuotes
  OPT_KEYONLY = 1 << 4,   // SetAllowKeyOnly
  OPT_NOSPACES = 1 << 5,  // SetSpaces(false)
  OPT_SIGNATURE = 1 << 6, // Save(..., bAddSignature)
  OPT_RELOAD = 1 << 7,    // reload the saved output
};

template <class INI> static void ApplyOptions(INI &ini, uint8_t opt) {
  ini.SetQuotes((opt & OPT_QUOTES) != 0);
  ini.SetAllowKeyOnly((opt & OPT_KEYONLY) != 0);
  ini.SetSpaces((opt & OPT_NOSPACES) == 0);
}

// Read every section/key/value through the getters, as an application would.
template <class INI> static size_t Enumerate(const INI &ini) {
  typedef typename INI::TNamesDepend Names;
  size_t n = 0;
  Names sections;
  ini.GetAllSections(sections);
  for (typename Names::const_iterator s = sections.begin(); s != sections.end(); ++s) {
    n += (size_t)ini.GetSectionSize(s->pItem);
    Names keys;
    ini.GetAllKeys(s->pItem, keys);
    for (typename Names::const_iterator k = keys.begin(); k != keys.end(); ++k) {
      Names values;
      ini.GetAllValues(s->pItem, k->pItem, values);
      n += values.size();
      bool multi = false;
      if (ini.GetValue(s->pItem, k->pItem, NULL, &multi))
        ++n;
      n += (size_t)ini.GetLongValue(s->pItem, k->pItem, 0) & 1;
      n += ini.GetDoubleValue(s->pItem, k->pItem, 0.0) > 0.0 ? 1 : 0;
      n += ini.GetBoolValue(s->pItem, k->pItem, false) ? 1 : 0;
    }
  }
  return n;
}
