#include <windows.h>
#include <cstdio>
#include <dshow.h>
#include <vector>
#include <vfw.h>
int main() {
  FILE *f = nullptr;
  fopen_s(&f, "sample.bin", "rb");
  if (!f)
    return 1;
  LONG n = 0;
  fread(&n, 4, 1, f);
  std::vector<BYTE> fmt(n);
  fread(fmt.data(), 1, n, f);
  auto h = (BITMAPINFOHEADER *)fmt.data();
  std::vector<BYTE> frame(h->biSizeImage);
  fread(frame.data(), 1, frame.size(), f);
  fclose(f);
  AVIFileInit();
  PAVIFILE file = nullptr;
  PAVISTREAM stream = nullptr;
  HRESULT hr =
      AVIFileOpenW(&file, L"test-amv3.avi", OF_CREATE | OF_WRITE, nullptr);
  if (FAILED(hr)) {
    printf("AVI open %lx\n", hr);
    return 2;
  }
  AVISTREAMINFOW info{};
  info.fccType = streamtypeVIDEO;
  info.fccHandler = mmioFOURCC('A', 'M', 'V', '3');
  info.dwScale = 1;
  info.dwRate = 30;
  info.rcFrame.right = h->biWidth;
  info.rcFrame.bottom = h->biHeight;
  hr = AVIFileCreateStreamW(file, &stream, &info);
  if (SUCCEEDED(hr))
    hr = AVIStreamSetFormat(stream, 0, fmt.data(), n);
  if (SUCCEEDED(hr))
    for (int i = 0; i < 30; i++) {
      hr = AVIStreamWrite(stream, i, 1, frame.data(), (LONG)frame.size(),
                          AVIIF_KEYFRAME, nullptr, nullptr);
      if (FAILED(hr))
        break;
    }
  if (stream)
    AVIStreamRelease(stream);
  AVIFileRelease(file);
  AVIFileExit();
  printf("AVI write %lx\n", hr);
  if (FAILED(hr))
    return 3;
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  IGraphBuilder *graph = nullptr;
  hr = CoCreateInstance(CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER,
                        IID_IGraphBuilder, (void **)&graph);
  wchar_t path[MAX_PATH];
  GetFullPathNameW(L"test-amv3.avi", MAX_PATH, path, nullptr);
  if (SUCCEEDED(hr))
    hr = graph->RenderFile(path, nullptr);
  printf("DirectShow RenderFile %lx\n", hr);
  if (SUCCEEDED(hr)) {
    IMediaControl *control = nullptr;
    graph->QueryInterface(IID_IMediaControl, (void **)&control);
    if (control) {
      hr = control->Run();
      printf("Run %lx\n", hr);
      Sleep(1000);
      control->Stop();
      control->Release();
    }
  }
  if (graph)
    graph->Release();
  CoUninitialize();
  return FAILED(hr);
}
