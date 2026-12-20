#include <streams.h>
#include <dvdmedia.h>
#include <limits>
#include <new>
#include <vector>
#include <vfw.h>

const GUID CLSID_Amv3Decoder = {
    0x90f67e0c,
    0x6b66,
    0x4b09,
    {0xa8, 0x72, 0x17, 0x55, 0x14, 0x28, 0x3c, 0x71}};
const GUID MEDIASUBTYPE_Amv3 = {
    0x33564d41,
    0x0000,
    0x0010,
    {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
constexpr DWORD kAmv3 = mmioFOURCC('A', 'M', 'V', '3');
constexpr unsigned long long kMaxFrame = 256ull * 1024 * 1024;

static const BITMAPINFOHEADER *BitmapInfo(const CMediaType &type,
                                          size_t &bytes) {
  size_t offset;
  if (type.formattype == FORMAT_VideoInfo) {
    offset = FIELD_OFFSET(VIDEOINFOHEADER, bmiHeader);
  } else if (type.formattype == FORMAT_VideoInfo2) {
    offset = FIELD_OFFSET(VIDEOINFOHEADER2, bmiHeader);
  } else {
    return nullptr;
  }
  if (!type.pbFormat || type.cbFormat < offset + sizeof(BITMAPINFOHEADER))
    return nullptr;
  bytes = type.cbFormat - offset;
  auto header =
      reinterpret_cast<const BITMAPINFOHEADER *>(type.pbFormat + offset);
  if (header->biSize < sizeof(BITMAPINFOHEADER) || header->biSize > bytes)
    return nullptr;
  return header;
}

static DWORD FrameSize(LONG width, LONG height) {
  if (width <= 0 || height <= 0)
    return 0;
  const auto stride = (static_cast<unsigned long long>(width) * 3 + 3) & ~3ull;
  const auto bytes = stride * height;
  return bytes <= kMaxFrame ? static_cast<DWORD>(bytes) : 0;
}

class Amv3Decoder final : public CTransformFilter {
  HIC codec_ = nullptr;
  std::vector<BYTE> inputFormat_;
  BITMAPINFOHEADER outputFormat_{};
  bool started_ = false;

  HRESULT PrepareFormats(const CMediaType &input, const CMediaType &output) {
    size_t size = 0, outputSize = 0;
    const auto source = BitmapInfo(input, size);
    const auto destination = BitmapInfo(output, outputSize);
    if (!source || !destination)
      return VFW_E_INVALIDMEDIATYPE;
    try {
      auto ptr = reinterpret_cast<const BYTE *>(source);
      inputFormat_.assign(ptr, ptr + size);
    } catch (const std::bad_alloc &) {
      return E_OUTOFMEMORY;
    }
    outputFormat_ = *destination;
    outputFormat_.biSizeImage =
        FrameSize(destination->biWidth, destination->biHeight);
    return outputFormat_.biSizeImage ? S_OK : VFW_E_INVALIDMEDIATYPE;
  }

  void CloseCodec() {
    if (codec_) {
      if (started_)
        ICDecompressEnd(codec_);
      ICClose(codec_);
    }
    codec_ = nullptr;
    started_ = false;
  }

public:
  Amv3Decoder(LPUNKNOWN outer, HRESULT *result)
      : CTransformFilter(NAME("AMV3 x64 Decoder"), outer, CLSID_Amv3Decoder) {
    if (result)
      *result = S_OK;
  }

  ~Amv3Decoder() override { CloseCodec(); }

  static CUnknown *WINAPI Create(LPUNKNOWN outer, HRESULT *result) {
    auto filter = new (std::nothrow) Amv3Decoder(outer, result);
    if (!filter && result)
      *result = E_OUTOFMEMORY;
    return filter;
  }

  HRESULT CheckInputType(const CMediaType *input) override {
    if (!input || input->majortype != MEDIATYPE_Video ||
        input->subtype != MEDIASUBTYPE_Amv3)
      return VFW_E_TYPE_NOT_ACCEPTED;
    size_t bytes = 0;
    auto header = BitmapInfo(*input, bytes);
    if (!header || header->biCompression != kAmv3 ||
        !FrameSize(header->biWidth, header->biHeight) || bytes > 65536)
      return VFW_E_TYPE_NOT_ACCEPTED;
    return S_OK;
  }

  HRESULT CheckTransform(const CMediaType *input,
                         const CMediaType *output) override {
    if (FAILED(CheckInputType(input)) || !output ||
        output->majortype != MEDIATYPE_Video ||
        output->subtype != MEDIASUBTYPE_RGB24 ||
        output->formattype != FORMAT_VideoInfo)
      return VFW_E_TYPE_NOT_ACCEPTED;
    size_t inputBytes = 0, outputBytes = 0;
    auto source = BitmapInfo(*input, inputBytes);
    auto destination = BitmapInfo(*output, outputBytes);
    if (!destination || destination->biCompression != BI_RGB ||
        destination->biBitCount != 24 || destination->biPlanes != 1 ||
        destination->biWidth != source->biWidth ||
        destination->biHeight != source->biHeight ||
        !FrameSize(destination->biWidth, destination->biHeight))
      return VFW_E_TYPE_NOT_ACCEPTED;
    return S_OK;
  }

  HRESULT GetMediaType(int position, CMediaType *type) override {
    if (!m_pInput || !m_pInput->IsConnected())
      return VFW_E_NOT_CONNECTED;
    if (position < 0)
      return E_INVALIDARG;
    if (position > 0)
      return VFW_S_NO_MORE_ITEMS;
    const auto &input = m_pInput->CurrentMediaType();
    size_t bytes = 0;
    auto source = BitmapInfo(input, bytes);
    if (!source)
      return VFW_E_INVALIDMEDIATYPE;
    VIDEOINFOHEADER info{};
    if (input.formattype == FORMAT_VideoInfo) {
      const auto video =
          reinterpret_cast<const VIDEOINFOHEADER *>(input.pbFormat);
      info.AvgTimePerFrame = video->AvgTimePerFrame;
    } else {
      const auto video =
          reinterpret_cast<const VIDEOINFOHEADER2 *>(input.pbFormat);
      info.AvgTimePerFrame = video->AvgTimePerFrame;
    }
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = source->biWidth;
    info.bmiHeader.biHeight = source->biHeight;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 24;
    info.bmiHeader.biCompression = BI_RGB;
    info.bmiHeader.biSizeImage = FrameSize(source->biWidth, source->biHeight);
    if (!info.bmiHeader.biSizeImage)
      return VFW_E_INVALIDMEDIATYPE;
    type->InitMediaType();
    type->SetType(&MEDIATYPE_Video);
    type->SetSubtype(&MEDIASUBTYPE_RGB24);
    type->SetFormatType(&FORMAT_VideoInfo);
    type->SetTemporalCompression(FALSE);
    type->SetSampleSize(info.bmiHeader.biSizeImage);
    return type->SetFormat(reinterpret_cast<BYTE *>(&info), sizeof(info))
               ? S_OK
               : E_OUTOFMEMORY;
  }

  HRESULT DecideBufferSize(IMemAllocator *allocator,
                           ALLOCATOR_PROPERTIES *requested) override {
    if (!allocator || !requested)
      return E_POINTER;
    size_t bytes = 0;
    auto header = BitmapInfo(m_pOutput->CurrentMediaType(), bytes);
    if (!header)
      return VFW_E_INVALIDMEDIATYPE;
    DWORD required = FrameSize(header->biWidth, header->biHeight);
    if (!required)
      return VFW_E_INVALIDMEDIATYPE;
    requested->cBuffers = max(2, requested->cBuffers);
    requested->cbBuffer = max(static_cast<LONG>(required), requested->cbBuffer);
    requested->cbAlign = max(1, requested->cbAlign);
    ALLOCATOR_PROPERTIES actual{};
    HRESULT hr = allocator->SetProperties(requested, &actual);
    if (FAILED(hr))
      return hr;
    return actual.cbBuffer >= requested->cbBuffer ? S_OK : E_FAIL;
  }

  HRESULT StartStreaming() override {
    CloseCodec();
    HRESULT hr = PrepareFormats(m_pInput->CurrentMediaType(),
                                m_pOutput->CurrentMediaType());
    if (FAILED(hr))
      return hr;
    codec_ = ICOpen(ICTYPE_VIDEO, kAmv3, ICMODE_DECOMPRESS);
    if (!codec_)
      return VFW_E_CANNOT_RENDER;
    auto input = reinterpret_cast<BITMAPINFOHEADER *>(inputFormat_.data());
    if (ICDecompressBegin(codec_, input, &outputFormat_) != ICERR_OK) {
      CloseCodec();
      return VFW_E_INVALIDMEDIATYPE;
    }
    started_ = true;
    return S_OK;
  }

  HRESULT StopStreaming() override {
    CloseCodec();
    return S_OK;
  }

  HRESULT Transform(IMediaSample *input, IMediaSample *output) override {
    if (!codec_ || !started_)
      return VFW_E_WRONG_STATE;
    const LONG inputBytes = input->GetActualDataLength();
    if (inputBytes <= 0)
      return S_FALSE;
    if (static_cast<unsigned long long>(inputBytes) > kMaxFrame ||
        output->GetSize() < static_cast<LONG>(outputFormat_.biSizeImage))
      return E_FAIL;
    BYTE *compressed = nullptr;
    BYTE *pixels = nullptr;
    HRESULT hr = input->GetPointer(&compressed);
    if (FAILED(hr))
      return hr;
    hr = output->GetPointer(&pixels);
    if (FAILED(hr))
      return hr;
    auto source = reinterpret_cast<BITMAPINFOHEADER *>(inputFormat_.data());
    source->biSizeImage = static_cast<DWORD>(inputBytes);
    DWORD flags = input->IsSyncPoint() == S_OK ? 0 : ICDECOMPRESS_NOTKEYFRAME;
    if (input->IsPreroll() == S_OK)
      flags |= ICDECOMPRESS_PREROLL;
    LONG result =
        ICDecompress(codec_, flags, source, compressed, &outputFormat_, pixels);
    if (result != ICERR_OK)
      return E_FAIL;
    hr = output->SetActualDataLength(outputFormat_.biSizeImage);
    if (FAILED(hr))
      return hr;
    return output->SetSyncPoint(TRUE);
  }
};

const AMOVIESETUP_MEDIATYPE inputType = {&MEDIATYPE_Video, &MEDIASUBTYPE_Amv3};
const AMOVIESETUP_MEDIATYPE outputType = {&MEDIATYPE_Video,
                                          &MEDIASUBTYPE_RGB24};
const AMOVIESETUP_PIN pins[] = {
    {L"Input", FALSE, FALSE, FALSE, FALSE, &CLSID_NULL, nullptr, 1, &inputType},
    {L"Output", FALSE, TRUE, FALSE, FALSE, &CLSID_NULL, nullptr, 1,
     &outputType}};
const AMOVIESETUP_FILTER setup = {&CLSID_Amv3Decoder, L"AMV3 x64 Decoder",
                                  MERIT_NORMAL + 0x100, 2, pins};
CFactoryTemplate g_Templates[] = {{L"AMV3 x64 Decoder", &CLSID_Amv3Decoder,
                                   Amv3Decoder::Create, nullptr, &setup}};
int g_cTemplates = 1;
STDAPI DllRegisterServer() { return AMovieDllRegisterServer2(TRUE); }
STDAPI DllUnregisterServer() { return AMovieDllRegisterServer2(FALSE); }
extern "C" BOOL WINAPI DllEntryPoint(HINSTANCE, ULONG, LPVOID);
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
  return DllEntryPoint(instance, reason, reserved);
}
