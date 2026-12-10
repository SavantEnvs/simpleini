// CSimpleIniA incremental load + edit: two LoadData calls on one instance (the second takes the
// copy-strings path), then SetValue/SetLongValue/SetDoubleValue/SetBoolValue/DeleteValue/Delete on
// the parsed names, Save, Reset, and a final LoadData of the saved text.
// Input: byte 0 = option bits (fuzz_common.h), byte 1 = split point + edit selector, rest = INI bytes.
#include "SimpleIni.h"
#include "fuzz_common.h"
#include <list>
#include <string>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 2)
    return -1;
  const uint8_t opt = data[0];
  const uint8_t sel = data[1];
  const char *doc = reinterpret_cast<const char *>(data + 2);
  const size_t len = size - 2;
  const size_t split = len * sel / 255;

  CSimpleIniA ini((opt & OPT_UTF8) != 0, (opt & OPT_MULTIKEY) != 0,
                  (opt & OPT_MULTILINE) != 0);
  ApplyOptions(ini, opt);
  ini.LoadData(doc, split);
  ini.LoadData(doc + split, len - split);
  Enumerate(ini);

  // Copy the names first: Delete invalidates the pointers GetAll* hand out.
  struct Entry {
    std::string section, key, value;
  };
  std::vector<Entry> entries;
  std::vector<std::string> sections;
  CSimpleIniA::TNamesDepend secs;
  ini.GetAllSections(secs);
  for (CSimpleIniA::TNamesDepend::const_iterator s = secs.begin(); s != secs.end(); ++s) {
    sections.push_back(s->pItem);
    CSimpleIniA::TNamesDepend keys;
    ini.GetAllKeys(s->pItem, keys);
    for (CSimpleIniA::TNamesDepend::const_iterator k = keys.begin(); k != keys.end(); ++k) {
      const char *v = ini.GetValue(s->pItem, k->pItem, "");
      entries.push_back(Entry{s->pItem, k->pItem, v ? v : ""});
    }
  }

  size_t i = sel;
  for (std::vector<Entry>::const_iterator e = entries.begin(); e != entries.end(); ++e, ++i) {
    const char *sec = e->section.c_str();
    const char *key = e->key.c_str();
    switch (i % 7) {
    case 0:
      ini.SetValue(sec, key, e->value.c_str(), "; edited", (opt & OPT_RELOAD) != 0);
      break;
    case 1:
      ini.SetLongValue(sec, key, (long)i - 3, "# long", (i & 8) != 0);
      break;
    case 2:
      ini.SetDoubleValue(sec, key, 1.5 * (double)i, NULL);
      break;
    case 3:
      ini.SetBoolValue(sec, key, (i & 1) != 0, "; bool");
      break;
    case 4:
      ini.DeleteValue(sec, key, e->value.c_str(), (i & 2) != 0);
      break;
    case 5:
      ini.Delete(sec, key, (i & 4) != 0);
      break;
    default:
      ini.SetValue(sec, (e->key + "_new").c_str(), e->section.c_str(), "; added");
      break;
    }
  }
  for (size_t j = 0; j < sections.size(); ++j)
    if ((j + sel) % 5 == 0)
      ini.Delete(sections[j].c_str(), NULL, true);
  ini.SetValue("fuzz", NULL, NULL, "; new section");
  Enumerate(ini);

  std::string out;
  ini.Save(out, (opt & OPT_SIGNATURE) != 0);
  ini.Reset();
  if (ini.LoadData(out.data(), out.size()) >= 0)
    Enumerate(ini);
  return 0;
}
