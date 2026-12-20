# AMV3 DirectShow x64 Decoder

AMV3を収録したAVIをMPC-BE x64などのDirectShowプレーヤーで再生するための専用フィルターです。

このバージョンはamaman氏が2013年に公開した公式の64bit版AMV3デコーダー（3.00i）を使用します。MPC-BEは標準のAVI Decompressorをブロックしているため、AMV3だけに対応するDirectShowフィルターで公式デコーダーに接続します。32bitコーデック、ワーカー、VfWブリッジは不要です。

### MPC-BEでAMV3再生に専用フィルターが必要な理由

Windows標準のAVI Decompressorは、DirectShowから従来のVideo for Windows（VfW）コーデックを利用するためのフィルターです。MPC-BEでは、一部の古いVfWコーデックがアプリケーションをクラッシュさせるため、AVI Decompressorを自動接続の対象から除外しています。実際に、ffdshow VfW、Logitech Video (I420)、MLC lossless、Proxy Codec64などが問題のあるコーデックとして挙げられています。

そのため、公式AMV3 64bitデコーダーをWindowsに登録しただけでは、MPC-BEが映像のデコードに使用できない場合があります。本フィルターはAMV3の入力だけを受け付け、公式64bitデコーダーを直接呼び出します。MPC-BEのブロック設定や他のコーデックの選択に関する設定を変更する必要はありません。

参考: [MPC-BE の FGManager.cpp（AVI Decompressor をブロックする実装とコメント）](https://github.com/Aleksoid1978/MPC-BE/blob/c963ba7120a3073b29bfb4366d48b5185078f48d/src/apps/mplayerc/FGManager.cpp#L2752-L2760)

## インストール

1. 再生ソフトを閉じます。
2. [GitHub Releases](https://github.com/tarusake/amv3-directshow-x64/releases)から最新版の `AMV3-DirectShow-x64-0.2.2-Setup.exe` を実行します。

すでに公式AMV3 64bit版が登録されている場合は、そのまま利用します。未登録の場合のみ作者のサイトから公式ZIPを取得し、SHA-256を照合してAMV3用DLLと付属READMEを `C:\Program Files\AMV Video Decoder x64` に配置・登録します。AMV2MT、32bitコーデック、MPC-BEの設定は変更しません。

自動取得にはインターネット接続が必要です。配布ファイルのハッシュが変わった場合や取得できない場合は中断します。

- [作者の公開記事](https://amalabo.blog35.fc2.com/blog-entry-253.html)
- [公式64bitデコーダーのZIP](http://www.amarectv.com/download/amv3dec64ver300i.zip)（`amv3dec64ver300i.zip`）
- ZIPのSHA-256: `7e19bd859777241482ad3057c9be893285fc0f8f0c17ef7eb30fbbb260242531`

公式ZIPやDLLはインストーラーに同梱しません。オフラインの場合は公式ZIPを固定の場所に展開し、同梱の `install.bat` を管理者権限で実行してから本インストーラーを実行できます。

MPC-BEの内蔵AVIスプリッターは有効のまま使用できます。AMV3専用フィルターは登録済みのDirectShowフィルターとして自動選択され、MPC-BEの外部フィルター優先設定は通常不要です。

## 対応範囲

- Windows x64、DirectShow
- AMV3 FourCCの映像デコード
- 公式デコーダーが選択するRGB32、YUY2、YV12の出力
- AMV3以外の入力メディアタイプは拒否
- Windows 11 x64、MPC-BE x64 1.9.1、640×360 30fpsの実ファイルで映像再生を確認済み

Media Foundation、録画、AMV2MT/AMV4のDirectShow専用フィルターは対象外です。すべてのAMV3エンコード設定と長時間のシーク動作は未検証です。

## ビルド

Visual Studio Build Tools（C++デスクトップ開発、x64 MSVC、Windows SDK）、Git、Inno Setup 6.7.3以降を用意してください。

MicrosoftのDirectShow Base Classesを取得します。

```powershell
git clone --filter=blob:none --sparse https://github.com/microsoft/Windows-classic-samples.git ds-samples
git -C ds-samples sparse-checkout set Samples/Win7Samples/multimedia/directshow/baseclasses
git -C ds-samples checkout 434f6002bdf9cf9829406c3ff2b33387982d6168
```

リポジトリのルートからビルドします。

```cmd
directshow\build.cmd
installer\build.cmd
```

ビルド済みフィルターは `directshow\Amv3Decoder.ax`、インストーラーは `dist\AMV3-DirectShow-x64-0.2.2-Setup.exe` に出力されます。

開発用に直接登録するには、公式64bit版を先に入れたうえで64bit管理者PowerShellから次を実行できます。

```powershell
powershell -ExecutionPolicy Bypass -File .\directshow\install-filter.ps1
```

## 動作確認

```cmd
tests\build.cmd
tests\GraphTest.exe "path\to\amv3.avi"
```

テストはAMV3以外のRGB32入力の拒否、専用フィルターの選択、DirectShow再生状態への移行を確認します。

## アンインストール

Windowsの「インストールされているアプリ」から **AMV3 DirectShow x64 Decoder** をアンインストールしてください。自動取得した公式64bitデコーダーは別の共有デコーダーとして残ります。公式版そのものを削除するには、利用中のソフトを閉じて公式AMV3 DLLを管理者権限で登録解除してください。手動登録した場合は、管理者権限で次を実行してください。

```powershell
regsvr32 /u "$env:ProgramFiles\AMV3 DirectShow Decoder\Amv3Decoder.ax"
```

以前の32bitワーカー方式のソースはGitの履歴（初期コミット）に保存されています。現在のリリースには含まれません。

## ライセンス / License

本リポジトリの独自実装（DirectShowフィルター、インストール処理、テスト等）は
[MIT License](LICENSE) で公開します。Copyright (c) 2026 tarusake.
開発にはOpenAI Codexの支援を利用しました。

Microsoft DirectShow Base Classes、Inno Setup、RemObjects Pascal Script、
および7-Zip等の各コンポーネントは、それぞれの元のライセンスに従います。
詳細な著作権・ライセンス・対応ソースコードの情報は
[THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt) を参照してください。
通常のインストーラーでもこれらのライセンス文書をインストール先に配置します。
7-ZipのInno Setup向け改変ライブラリの対応ソースもリリースに添付しています。

公式AMV3デコーダーはamaman氏の著作物であり、本プロジェクトのMITライセンスの
対象外です。公式配布ZIPやDLLは本リポジトリおよびインストーラーに同梱せず、
利用者の環境で必要に応じて作者の配布元から直接取得します。

Project-authored code is licensed under the MIT License. Third-party
components retain their original licenses. See LICENSE and
THIRD_PARTY_NOTICES.txt. The official AMV3 decoder is a separate dependency.
