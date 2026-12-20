#include <windows.h>
#include <dshow.h>
#include <cstdio>

const GUID CLSID_Amv3Decoder = {
    0x90f67e0c,
    0x6b66,
    0x4b09,
    {0xa8, 0x72, 0x17, 0x55, 0x14, 0x28, 0x3c, 0x71}};

static bool RejectsOtherVideo() {
  IBaseFilter *filter = nullptr;
  HRESULT hr =
      CoCreateInstance(CLSID_Amv3Decoder, nullptr, CLSCTX_INPROC_SERVER,
                       IID_IBaseFilter, reinterpret_cast<void **>(&filter));
  if (FAILED(hr))
    return false;
  IEnumPins *pins = nullptr;
  hr = filter->EnumPins(&pins);
  bool rejected = false;
  if (SUCCEEDED(hr)) {
    IPin *pin = nullptr;
    while (pins->Next(1, &pin, nullptr) == S_OK) {
      PIN_DIRECTION direction;
      if (SUCCEEDED(pin->QueryDirection(&direction)) &&
          direction == PINDIR_INPUT) {
        VIDEOINFOHEADER format{};
        format.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        format.bmiHeader.biWidth = 640;
        format.bmiHeader.biHeight = 360;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        format.bmiHeader.biCompression = BI_RGB;
        format.bmiHeader.biSizeImage = 640 * 360 * 4;
        AM_MEDIA_TYPE media{};
        media.majortype = MEDIATYPE_Video;
        media.subtype = MEDIASUBTYPE_RGB32;
        media.formattype = FORMAT_VideoInfo;
        media.cbFormat = sizeof(format);
        media.pbFormat = reinterpret_cast<BYTE *>(&format);
        rejected = pin->QueryAccept(&media) != S_OK;
        pin->Release();
        break;
      }
      pin->Release();
    }
    pins->Release();
  }
  filter->Release();
  return rejected;
}

int wmain(int argc, wchar_t **argv) {
  if (argc != 2) {
    puts("Usage: GraphTest.exe <AMV3 AVI path>");
    return 1;
  }
  HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  if (FAILED(hr))
    return 2;
  if (!RejectsOtherVideo()) {
    puts("FAIL: unrelated RGB32 input was accepted or the filter was "
         "unavailable.");
    CoUninitialize();
    return 3;
  }
  puts("PASS: unrelated RGB32 input rejected.");
  IGraphBuilder *graph = nullptr;
  hr = CoCreateInstance(CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER,
                        IID_IGraphBuilder, reinterpret_cast<void **>(&graph));
  if (FAILED(hr)) {
    CoUninitialize();
    return 4;
  }
  hr = graph->RenderFile(argv[1], nullptr);
  printf("RenderFile: %08lx\n", hr);
  bool decoderSelected = false;
  IEnumFilters *filters = nullptr;
  if (SUCCEEDED(graph->EnumFilters(&filters))) {
    IBaseFilter *filter = nullptr;
    while (filters->Next(1, &filter, nullptr) == S_OK) {
      CLSID clsid{};
      if (SUCCEEDED(filter->GetClassID(&clsid)) && clsid == CLSID_Amv3Decoder)
        decoderSelected = true;
      FILTER_INFO info{};
      if (SUCCEEDED(filter->QueryFilterInfo(&info))) {
        wprintf(L"Filter: %ls\n", info.achName);
        if (info.pGraph)
          info.pGraph->Release();
      }
      filter->Release();
    }
    filters->Release();
  }
  bool running = false;
  if (SUCCEEDED(hr) && decoderSelected) {
    IMediaControl *control = nullptr;
    if (SUCCEEDED(graph->QueryInterface(IID_IMediaControl,
                                        reinterpret_cast<void **>(&control)))) {
      hr = control->Run();
      OAFilterState state{};
      HRESULT status = control->GetState(5000, &state);
      running = SUCCEEDED(hr) && SUCCEEDED(status) && state == State_Running;
      printf("Run: %08lx, state: %d\n", hr, state);
      Sleep(1500);
      control->Stop();
      control->Release();
    }
  }
  graph->Release();
  CoUninitialize();
  printf("AMV3 filter selected: %s; running: %s\n",
         decoderSelected ? "yes" : "no", running ? "yes" : "no");
  return decoderSelected && running ? 0 : 5;
}
