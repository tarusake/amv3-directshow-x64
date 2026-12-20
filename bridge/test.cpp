#include <windows.h>
#include <cstdio>
#include <vector>
#include <vfw.h>
int main() {
  DWORD amv = mmioFOURCC('A', 'M', 'V', '3');
  BITMAPINFOHEADER src{};
  src.biSize = 40;
  src.biWidth = 640;
  src.biHeight = 360;
  src.biPlanes = 1;
  src.biBitCount = 24;
  src.biSizeImage = 640 * 360 * 3;
#ifdef GENERATE
  HIC ic = ICOpen(ICTYPE_VIDEO, amv, ICMODE_COMPRESS);
  if (!ic) {
    puts("encode open failed");
    return 1;
  }
  LONG n = ICCompressGetFormatSize(ic, &src);
  printf("format size %ld\n", n);
  if (n < 40 || n > 65536)
    return 2;
  std::vector<BYTE> format(n);
  auto dst = (BITMAPINFOHEADER *)format.data();
  if (ICCompressGetFormat(ic, &src, dst) < 0)
    return 3;
  DWORD max = ICCompressGetSize(ic, &src, dst);
  if (!max)
    return 4;
  std::vector<BYTE> raw(src.biSizeImage), encoded(max);
  for (size_t i = 0; i < raw.size(); i += 3) {
    raw[i] = 50;
    raw[i + 1] = 100;
    raw[i + 2] = 200;
  }
  LONG rc = ICCompressBegin(ic, &src, dst);
  printf("begin %ld\n", rc);
  if (rc)
    return 5;
  DWORD chunk = 0, flags = 0;
  rc = ICCompress(ic, ICCOMPRESS_KEYFRAME, dst, encoded.data(), &src,
                  raw.data(), &chunk, &flags, 0, 0, 10000, nullptr, nullptr);
  printf("compress %ld, %lu bytes\n", rc, dst->biSizeImage);
  if (rc)
    return 6;
  FILE *f = nullptr;
  fopen_s(&f, "sample.bin", "wb");
  fwrite(&n, 4, 1, f);
  fwrite(format.data(), 1, n, f);
  fwrite(encoded.data(), 1, dst->biSizeImage, f);
  fclose(f);
  ICCompressEnd(ic);
  ICClose(ic);
  return 0;
#else
  FILE *f = nullptr;
  fopen_s(&f, "sample.bin", "rb");
  if (!f)
    return 1;
  LONG n = 0;
  fread(&n, 4, 1, f);
  std::vector<BYTE> format(n);
  fread(format.data(), 1, n, f);
  auto compressed = (BITMAPINFOHEADER *)format.data();
  std::vector<BYTE> input(compressed->biSizeImage), output(src.biSizeImage);
  fread(input.data(), 1, input.size(), f);
  fclose(f);
#ifdef DIRECT
  HMODULE dll = LoadLibraryW(L"Amv3Bridge.dll");
  if (!dll)
    return 9;
  HIC ic = ICOpenFunction(ICTYPE_VIDEO, amv, ICMODE_DECOMPRESS,
                          (FARPROC)GetProcAddress(dll, "DriverProc"));
#else
  HIC ic = ICOpen(ICTYPE_VIDEO, amv, ICMODE_DECOMPRESS);
#endif
  if (!ic) {
    puts("decode open failed");
    return 2;
  }
  printf("open ok; query %ld\n", (LONG)ICDecompressQuery(ic, compressed, &src));
  LONG rc = ICDecompressBegin(ic, compressed, &src);
  printf("begin %ld\n", rc);
  if (rc)
    return 3;
  rc = ICDecompress(ic, 0, compressed, input.data(), &src, output.data());
  printf("decode %ld; bytes %u %u %u\n", rc, output[0], output[1], output[2]);
  ICDecompressEnd(ic);
  ICClose(ic);
  return rc || output[0] == 0 && output[1] == 0 && output[2] == 0;
#endif
}
