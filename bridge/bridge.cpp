#include <windows.h>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <vfw.h>
constexpr DWORD AMV = mmioFOURCC('A', 'M', 'V', '3'),
                MAXDATA = 256 * 1024 * 1024;
struct Req {
  DWORD msg, flags, a, b, c, d;
};
struct Rep {
  LONG result;
  DWORD bytes;
};
bool io(HANDLE h, void *v, DWORD n, bool write) {
  auto p = (BYTE *)v;
  while (n) {
    DWORD z = 0;
    if (!(write ? WriteFile(h, p, n, &z, 0) : ReadFile(h, p, n, &z, 0)) || !z)
      return false;
    p += z;
    n -= z;
  }
  return true;
}
DWORD fmt(BITMAPINFOHEADER *h) {
  if (!h)
    return 0;
  if (h->biSize < 40 || h->biSize > 65000 || h->biClrUsed > 256)
    return 0;
  return h->biSize +
         (h->biSize == 40 && h->biCompression == BI_BITFIELDS ? 12 : 0) +
         4 * h->biClrUsed;
}
DWORD size(BITMAPINFOHEADER *h) {
  if (!h || h->biWidth <= 0 || !h->biHeight)
    return 0;
  unsigned long long w = h->biWidth,
                     y = h->biHeight < 0 ? -(long long)h->biHeight
                                         : h->biHeight,
                     n = h->biSizeImage;
  if (!n) {
    if (h->biCompression == BI_RGB || h->biCompression == BI_BITFIELDS)
      n = ((w * h->biBitCount + 31) / 32) * 4 * y;
    else if (h->biCompression == mmioFOURCC('Y', 'U', 'Y', '2') ||
             h->biCompression == mmioFOURCC('U', 'Y', 'V', 'Y'))
      n = w * y * 2;
    else if (h->biCompression == mmioFOURCC('Y', 'V', '1', '2') ||
             h->biCompression == mmioFOURCC('I', '4', '2', '0'))
      n = w * y * 3 / 2;
  }
  return n <= MAXDATA ? (DWORD)n : 0;
}
#ifdef WORKER
int main() {
  HANDLE in = GetStdHandle(STD_INPUT_HANDLE),
         out = GetStdHandle(STD_OUTPUT_HANDLE);
  HIC ic = ICOpen(ICTYPE_VIDEO, AMV, ICMODE_DECOMPRESS);
  Rep hello{ic ? ICERR_OK : ICERR_ERROR, 0};
  if (!io(out, &hello, sizeof hello, true) || !ic)
    return 1;
  Req q{};
  while (io(in, &q, sizeof q, false)) {
    if (q.a > 65536 || q.b > 65536 || q.c > MAXDATA || q.d > MAXDATA)
      break;
    std::vector<BYTE> a(q.a), b(q.b), c(q.c), d(q.d);
    if (!io(in, a.data(), q.a, false) || !io(in, b.data(), q.b, false) ||
        !io(in, c.data(), q.c, false))
      break;
    auto src = a.empty() ? nullptr : (BITMAPINFOHEADER *)a.data();
    auto dst = b.empty() ? nullptr : (BITMAPINFOHEADER *)b.data();
    Rep r{ICERR_UNSUPPORTED, 0};
    void *p = nullptr;
    switch (q.msg) {
    case ICM_DECOMPRESS_GET_FORMAT:
      r.result = ICDecompressGetFormatSize(ic, src);
      if (q.b && r.result >= 40 && r.result <= 65536) {
        b.resize(r.result);
        r.result = ICDecompressGetFormat(ic, src, b.data());
        if (r.result >= 0) {
          r.bytes = (DWORD)b.size();
          p = b.data();
        }
      }
      break;
    case ICM_DECOMPRESS_QUERY:
      r.result = ICDecompressQuery(ic, src, dst);
      break;
    case ICM_DECOMPRESS_BEGIN:
      r.result = ICDecompressBegin(ic, src, dst);
      break;
    case ICM_DECOMPRESS_END:
      r.result = ICDecompressEnd(ic);
      break;
    case ICM_DECOMPRESS:
      r.result = ICDecompress(ic, q.flags, src, c.data(), dst, d.data());
      if (r.result == ICERR_OK) {
        r.bytes = q.d;
        p = d.data();
      }
      break;
    }
    if (!io(out, &r, sizeof r, true) || !io(out, p, r.bytes, true))
      break;
  }
  ICClose(ic);
  return 0;
}
#else
HMODULE module;
struct Bridge {
  HANDLE in = nullptr, out = nullptr, process = nullptr;
  std::mutex mutex;
  ~Bridge() {
    if (in)
      CloseHandle(in);
    if (out)
      CloseHandle(out);
    if (process) {
      if (WaitForSingleObject(process, 1000) == WAIT_TIMEOUT)
        TerminateProcess(process, 1);
      CloseHandle(process);
    }
  }
  bool start() {
    HANDLE cin = nullptr, cout = nullptr;
    SECURITY_ATTRIBUTES sa{sizeof sa, 0, TRUE};
    if (!CreatePipe(&cin, &in, &sa, 0))
      return false;
    if (!CreatePipe(&out, &cout, &sa, 0)) {
      CloseHandle(cin);
      return false;
    }
    SetHandleInformation(in, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(out, HANDLE_FLAG_INHERIT, 0);
    wchar_t path[32768];
    DWORD len = GetModuleFileNameW(module, path, 32768);
    std::wstring exe(path, len);
    exe.resize(exe.find_last_of(L'\\') + 1);
    exe += L"Amv3Worker.exe";
    STARTUPINFOEXW s{};
    s.StartupInfo.cb = sizeof s;
    s.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    s.StartupInfo.hStdInput = cin;
    s.StartupInfo.hStdOutput = cout;
    s.StartupInfo.hStdError = cout;
    SIZE_T bytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &bytes);
    std::vector<BYTE> attrs(bytes);
    s.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)attrs.data();
    HANDLE handles[] = {cin, cout};
    PROCESS_INFORMATION pi{};
    BOOL ok = FALSE;
    if (InitializeProcThreadAttributeList(s.lpAttributeList, 1, 0, &bytes)) {
      if (UpdateProcThreadAttribute(s.lpAttributeList, 0,
                                    PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles,
                                    sizeof handles, 0, 0))
        ok = CreateProcessW(exe.c_str(), nullptr, 0, 0, TRUE,
                            CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, 0,
                            0, &s.StartupInfo, &pi);
      DeleteProcThreadAttributeList(s.lpAttributeList);
    }
    CloseHandle(cin);
    CloseHandle(cout);
    if (!ok)
      return false;
    process = pi.hProcess;
    CloseHandle(pi.hThread);
    Rep r{};
    return io(out, &r, sizeof r, false) && r.result == ICERR_OK;
  }
  LONG call(DWORD msg, DWORD flags, BITMAPINFOHEADER *a, BITMAPINFOHEADER *b,
            void *c, void *d, DWORD cn, DWORD dn) {
    std::lock_guard<std::mutex> lock(mutex);
    DWORD an = fmt(a), bn = msg == ICM_DECOMPRESS_GET_FORMAT ? 0 : fmt(b);
    BYTE empty[40]{};
    if (msg == ICM_DECOMPRESS_GET_FORMAT && b)
      bn = 40;
    if ((a && !an) || (b && !bn) || cn > MAXDATA || dn > MAXDATA)
      return ICERR_BADFORMAT;
    Req q{msg, flags, an, bn, cn, dn};
    if (!io(in, &q, sizeof q, true) || !io(in, a, an, true) ||
        !io(in, msg == ICM_DECOMPRESS_GET_FORMAT ? empty : (void *)b, bn,
            true) ||
        !io(in, c, cn, true))
      return ICERR_ERROR;
    Rep r{};
    if (!io(out, &r, sizeof r, false))
      return ICERR_ERROR;
    void *dest = msg == ICM_DECOMPRESS_GET_FORMAT ? (void *)b : d;
    DWORD limit = msg == ICM_DECOMPRESS_GET_FORMAT ? 65536 : dn;
    if (r.bytes > limit || (r.bytes && !dest) || !io(out, dest, r.bytes, false))
      return ICERR_ERROR;
    return r.result;
  }
};
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) {
    module = h;
    DisableThreadLibraryCalls(h);
  }
  return TRUE;
}
extern "C" __declspec(dllexport) LRESULT CALLBACK DriverProc(DWORD_PTR id,
                                                             HDRVR, UINT msg,
                                                             LPARAM p1,
                                                             LPARAM p2) {
  try {
    auto b = (Bridge *)id;
    switch (msg) {
    case DRV_LOAD:
    case DRV_FREE:
    case DRV_ENABLE:
    case DRV_DISABLE:
      return 1;
    case DRV_OPEN: {
      auto o = (ICOPEN *)p2;
      if (!o)
        return 1;
      if (o->fccType != ICTYPE_VIDEO ||
          (o->fccHandler && o->fccHandler != AMV &&
           o->fccHandler != mmioFOURCC('a', 'm', 'v', '3')) ||
          o->dwFlags == ICMODE_COMPRESS) {
        o->dwError = ICERR_UNSUPPORTED;
        return 0;
      }
      auto x = std::make_unique<Bridge>();
      if (!x->start()) {
        o->dwError = ICERR_ERROR;
        return 0;
      }
      o->dwError = ICERR_OK;
      return (LRESULT)x.release();
    }
    case DRV_CLOSE:
      if (id > 1)
        delete b;
      return 1;
    case ICM_GETINFO: {
      auto i = (ICINFO *)p1;
      if (!i || p2 < sizeof(ICINFO))
        return sizeof(ICINFO);
      *i = ICINFO{};
      i->dwSize = sizeof(ICINFO);
      i->fccType = ICTYPE_VIDEO;
      i->fccHandler = AMV;
      i->dwFlags = VIDCF_TEMPORAL;
      i->dwVersion = 0x100;
      i->dwVersionICM = ICVERSION;
      wcscpy_s(i->szName, L"AMV3 Bridge");
      wcscpy_s(i->szDescription, L"AMV3 32-bit Decoder Bridge");
      return sizeof(ICINFO);
    }
    case ICM_GETSTATE:
    case ICM_SETSTATE:
      return 0;
    default:
      break;
    }
    if (id <= 1)
      return ICERR_UNSUPPORTED;
    switch (msg) {
    case ICM_DECOMPRESS_QUERY:
    case ICM_DECOMPRESS_BEGIN:
    case ICM_DECOMPRESS_GET_FORMAT:
      return b->call(msg, 0, (BITMAPINFOHEADER *)p1, (BITMAPINFOHEADER *)p2, 0,
                     0, 0, 0);
    case ICM_DECOMPRESS_END:
      return b->call(msg, 0, 0, 0, 0, 0, 0, 0);
    case ICM_DECOMPRESS: {
      auto d = (ICDECOMPRESS *)p1;
      if (!d || !d->lpbiInput || !d->lpbiOutput || !d->lpOutput)
        return ICERR_BADPARAM;
      DWORD cn = d->lpbiInput->biSizeImage, dn = size(d->lpbiOutput);
      if ((cn && !d->lpInput) || !dn)
        return ICERR_BADPARAM;
      return b->call(msg, d->dwFlags, d->lpbiInput, d->lpbiOutput, d->lpInput,
                     d->lpOutput, cn, dn);
    }
    default:
      return ICERR_UNSUPPORTED;
    }
  } catch (...) {
    return ICERR_ERROR;
  }
}
#endif
