#include <windows.h>
#include <cstdio>
#include <dshow.h>
int wmain(int argc, wchar_t **argv) {
  if (argc < 2)
    return 1;
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  IGraphBuilder *graph = nullptr;
  HRESULT hr =
      CoCreateInstance(CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER,
                       IID_IGraphBuilder, (void **)&graph);
  if (SUCCEEDED(hr))
    hr = graph->RenderFile(argv[1], nullptr);
  printf("RenderFile %08lx\n", hr);
  if (graph) {
    IEnumFilters *filters = nullptr;
    graph->EnumFilters(&filters);
    IBaseFilter *filter = nullptr;
    while (filters && filters->Next(1, &filter, nullptr) == S_OK) {
      FILTER_INFO info{};
      filter->QueryFilterInfo(&info);
      wprintf(L"Filter: %ls\n", info.achName);
      if (info.pGraph)
        info.pGraph->Release();
      filter->Release();
    }
    if (filters)
      filters->Release();
  }
  if (SUCCEEDED(hr)) {
    IMediaControl *control = nullptr;
    graph->QueryInterface(IID_IMediaControl, (void **)&control);
    if (control) {
      hr = control->Run();
      printf("Run %08lx\n", hr);
      OAFilterState state;
      HRESULT st = control->GetState(5000, &state);
      printf("State %08lx %d\n", st, state);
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
