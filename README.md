# AMV3 DirectShow x64 Decoder

AMV3を収録したAVIをMPC-BE x64などのDirectShowプレーヤーで再生するための専用フィルターです。

このバージョンはamaman氏が2013年に公開した公式の64bit版AMV3デコーダー（3.00i）を使用します。MPC-BEは標準のAVI Decompressorをブロックしているため、AMV3だけに対応するDirectShowフィルターで公式デコーダーに接続します。32bitコーデック、ワーカー、VfWブリッジは不要です。

## インストール

1. [作者の公開記事](https://amalabo.blog35.fc2.com/blog-entry-253.html)から[公式64bitデコーダーのZIP](http://www.amarectv.com/download/amv3dec64ver300i.zip)を取得します。
2. ZIPを固定の場所に展開して、同梱の `install.bat` を管理者権限で実行します。詳細は同梱READMEを参照してください。
3. プレーヤーを閉じ、[GitHub Releases](https://github.com/tarusake/amv3-x64-bridge/releases)の `AMV3-DirectShow-x64-0.1.0-Setup.exe` を実行してください。

インストーラーは公式デコーダーの64bit登録を確認し、専用DirectShowフィルターだけをインストールします。公式コーデックは同梱していません。

MPC-BEの内蔵AVIスプリッターは有効のまま使用できます。AMV3専用フィルターは登録済みのDirectShowフィルターとして自動選択され、MPC-BEの外部フィルター優先設定は通常不要です。

## 対応範囲

- Windows x64、DirectShow
- AMV3 FourCCの映像デコード
- 公式デコーダーが選択するRGB32、YUY2、YV12の出力
- AMV3以外の入力メディアタイプは拒否
- Windows 11 x64、MPC-BE x64 1.9.1、640×360 30fpsの実ファイルで映像再生を確認済み

Media Foundation、録画、AMV2MT/AMV4のDirectShow専用フィルターは対象外です。すべてのAMV3エンコード設定と長時間のシーク動作は未検証です。

## ビルド

Visual Studio Build Tools（C++デスクトップ開発、x64 MSVC、Windows SDK）、Git、Inno Setup 6.3以降を用意してください。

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

ビルド済みフィルターは `directshow\Amv3Decoder.ax`、インストーラーは `dist\AMV3-DirectShow-x64-0.1.0-Setup.exe` に出力されます。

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

Windowsの「インストールされているアプリ」から **AMV3 DirectShow x64 Decoder** をアンインストールしてください。公式64bitデコーダーの登録は変更されません。手動登録した場合は、管理者権限で次を実行してください。

```powershell
regsvr32 /u "$env:ProgramFiles\AMV3 DirectShow Decoder\Amv3Decoder.ax"
```

以前の32bitワーカー方式のソースはGitの履歴（初期コミット）に保存されています。現在のリリースには含まれません。
