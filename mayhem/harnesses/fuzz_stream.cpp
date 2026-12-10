// File and stream I/O around the parser (SI_SUPPORT_IOSTREAMS): LoadFile(FILE*) on a temp file
// holding the input, LoadData(std::istream&), then Save(std::ostream&) and SaveFile(FILE*).
// Input: byte 0 = option bits (fuzz_common.h), rest = INI bytes.
#define SI_SUPPORT_IOSTREAMS
#include "SimpleIni.h"
#include "fuzz_common.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
#include <unistd.h>

static FILE *TempFileWith(const char *p, size_t n) {
  // tmpfile() lands in P_tmpdir; scratch files under $TMPDIR are what Mayhem expects.
  const char *dir = getenv("TMPDIR");
  std::string path = std::string(dir && *dir ? dir : "/tmp") + "/simpleini-fuzz-XXXXXX";
  int fd = mkstemp(&path[0]);
  if (fd < 0)
    return NULL;
  unlink(path.c_str());
  FILE *fp = fdopen(fd, "w+b");
  if (!fp) {
    close(fd);
    return NULL;
  }
  if (n && fwrite(p, 1, n, fp) != n) {
    fclose(fp);
    return NULL;
  }
  rewind(fp);
  return fp;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1)
    return -1;
  const uint8_t opt = data[0];
  const char *doc = reinterpret_cast<const char *>(data + 1);
  const size_t len = size - 1;

  CSimpleIniA fromFile((opt & OPT_UTF8) != 0, (opt & OPT_MULTIKEY) != 0,
                       (opt & OPT_MULTILINE) != 0);
  ApplyOptions(fromFile, opt);
  if (FILE *fp = TempFileWith(doc, len)) {
    if (fromFile.LoadFile(fp) >= 0) {
      Enumerate(fromFile);
      FILE *sink = TempFileWith(NULL, 0);
      if (sink) {
        fromFile.SaveFile(sink, (opt & OPT_SIGNATURE) != 0);
        fclose(sink);
      }
    }
    fclose(fp);
  }

  CSimpleIniA fromStream((opt & OPT_UTF8) != 0, (opt & OPT_MULTIKEY) != 0,
                         (opt & OPT_MULTILINE) != 0);
  ApplyOptions(fromStream, opt);
  std::istringstream in(std::string(doc, len));
  if (fromStream.LoadData(in) >= 0) {
    Enumerate(fromStream);
    std::ostringstream os;
    fromStream.Save(os, (opt & OPT_SIGNATURE) != 0);
    if (opt & OPT_RELOAD) {
      std::istringstream back(os.str());
      fromStream.Reset();
      fromStream.LoadData(back);
    }
  }
  return 0;
}
