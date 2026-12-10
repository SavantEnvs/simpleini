// CSimpleIniW with the built-in UTF-8 <-> wchar_t converter (SI_CONVERT_GENERIC):
// LoadData(const char*, size_t) -> getters -> Save(std::string&) -> reload.
// Input: byte 0 = option bits (fuzz_common.h), rest = INI bytes.
#define SI_CONVERT_GENERIC
#include "SimpleIni.h"
#include "fuzz_common.h"
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1)
    return -1;
  const uint8_t opt = data[0];
  CSimpleIniW ini((opt & OPT_UTF8) != 0, (opt & OPT_MULTIKEY) != 0,
                  (opt & OPT_MULTILINE) != 0);
  ApplyOptions(ini, opt);
  if (ini.LoadData(reinterpret_cast<const char *>(data + 1), size - 1) < 0)
    return 0;
  Enumerate(ini);

  std::string out;
  if (ini.Save(out, (opt & OPT_SIGNATURE) != 0) < 0)
    return 0;
  if (opt & OPT_RELOAD) {
    CSimpleIniW again((opt & OPT_UTF8) != 0, (opt & OPT_MULTIKEY) != 0,
                      (opt & OPT_MULTILINE) != 0);
    ApplyOptions(again, opt);
    if (again.LoadData(out.data(), out.size()) >= 0)
      Enumerate(again);
  }
  return 0;
}
