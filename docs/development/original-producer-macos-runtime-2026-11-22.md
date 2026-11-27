# macOSでDirectMusic Producer原版を動かした記録

2026-11-21〜22（JST）。Apple M1 Pro、macOS 15.6.1（24G90）、Rosetta上のCrossOver 26.3.0.39832で、MicrosoftのDirectMusic Producer 5.3.0.900を起動した。同梱のQuickStartを編集・保存し、原版を終了してから別プロセスで再読込した。`heartland`の音声再生は未達。[導入計画](../plans/original-producer-macos-runtime-plan.md) · [配布物の調査メモ](original-producer-macos-research-2026-11-21.md)

## 起動入口

macOSを初期化する場合は、配布ZIPと両ボトルをまとめた[開発再開用の復旧一式](macos-clean-install.md#crossoverで編集保存を確認する)を使う。

Finderで `~/Applications/CrossOver/DMUSProd.app` を開く。CrossOver本体とボトルはRTL9210B-CG上にある。ボトルは `DMP-53900`、Windows 10 64ビット構成。CrossOverは公式配布の14日間試用で、継続使用にはライセンスが必要。[CodeWeaversの配布](https://www.codeweavers.com/crossover/download-links) · [試用条件](https://www.codeweavers.com/crossover/download)

| 実体 | 保存先 |
| --- | --- |
| 作業領域 | `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/` |
| CrossOver | 作業領域の `tools/CrossOver.app` |
| ボトル | 作業領域の `bottles/DMP-53900/`。CrossOverのユーザー用 `Bottles/DMP-53900` はこの場所へのリンク。 |
| 原版とQuickStart | ボトル内の `C:\DMP\DMUSProd.exe` と `C:\DMPWork\QuickStart\QuickStart.pro` |
| 証拠 | 作業領域の `logs/` と `evidence/`。音声経路を変える前のボトルは `snapshots/DMP-53900-before-audio/` に保存した。 |

## 導入結果

1. GcenxのWine `11.0_1`とGStreamer 1.28.6のパッケージは公開ハッシュと一致した。`spctl`は両方を`source=no usable signature`で拒否した。CodeWeaversのCrossOver 26.3.0へ切り替え、`spctl`でNotarized Developer IDを確認した。CrossOverのZIPのSHA-256は`8688e0848c4e5f79f1cc351cb52d32447da00c6c00cfd3b4bb2d164d44589a26`。判定は`logs/*gatekeeper.log`と`logs/gstreamer-signature.log`に保存した。
2. `cxbottle --bottle DMP-53900 --create --template win10_64`でボトルを準備した。最初はホストへのドライブ割当を外したときにCLIのWin32とWin64がSIGSEGVを返した。CrossOverを起動し、起動方法と割当を見直した後、Windowsの`cmd /c ver`は`10.0.19045`、`syswow64\notepad.exe`はWineログでx86本体とウインドウの生成を確認した。採用構成では`Z:`をこの作業領域に設定し、`Y:`とユーザーフォルダーへのリンクを取り除いた。
3. 旧配布物の`Setup.exe`は`winevdm.exe`に渡された後、`NtSetLdtEntries`と`krnl386.exe16`の初期化に失敗した。CrossOverの終了値は5、ローダーのステータスは`0xc0000005`。`logs/setup.trace`に記録した。
4. ハッシュを照合して`C:\DMP`に本体、編集部品、同梱MFC／CRT、FlexGrid、INI、Helpを配置し、32ビット`regsvr32`で自己登録を実行した。編集モジュール33個とFlexGridがすべて終了0。32ビットの`HKLM\Software\Microsoft\DMUSProducer\Components`に10項目を確認した。`logs/regsvr32-*.log`と`logs/dmp-components.txt`に保存した。
5. 本体のSHA-256は`fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011`。通常のメイン画面、Project Tree、Transportと`About DirectMusic Producer`の5.3.0.900を確認した。CrossOverの「コマンドをランチャーとして保存する」で`DMUSProd.app`を作った。

## 編集と保存

- QuickStartの作業コピーを開き、`heartland.sgp`の第1小節・第1拍・tick 0のTempo Propertiesを112から137 BPMに変更した。Ctrl+S後のRIFFの`tetr`チャンクを独立して読み、元の112.0と保存後の137.0を照合した。保存した`evidence/heartland-137.sgp`のSHA-256は`e9eda005091d9a6a3b8f5b8a0205ad4f544a6aa2509b1c56e3500e8eb9c0e429`。
- `MacOriginalQA`という空のProjectを作成した。原版を終了し、ランチャーから起動すると`MacOriginalQA`と`QuickStart`がProject Treeに復元された。`heartland.sgp`を開くと、TempoとTransportの両方に137.00を表示した。画面はこの作業の画面操作ログに、保存物は`evidence/`にある。

## ツールバーのツールチップ追試

同じランチャーとボトルで原版を起動し、QuickStartを開いて、各ツールバーのツールチップの文言、初回表示、別の部品へ移ったときの再表示、静止中の表示時間を採取した。[原版の観測とmacOS版への反映](original-toolbar-tooltips-2026-11-22.md)

## 音声

MacBook Pro内蔵スピーカーと同じCore Audio出力デバイスを使う原版のプロセスだけを、ミュートせずに48 kHz・ステレオでタップした。既定構成とGM音源追加時はそれぞれ1,439,232フレームを取得した。採取中にPlayを操作したが、どちらもElapsedは0、Voicesは0、PCMのピークは−84.3 dBFSで、演奏信号は確認できなかった。物理スピーカーからの聴取は未確認。[Core Audioのプロセスタップ](https://developer.apple.com/documentation/coreaudio/capturing-system-audio-with-core-audio-taps)

| 方式 | 結果と証拠 |
| --- | --- |
| CrossOver既定のDirectMusic／DirectSound | `Standard Stereo & Reverb`と`Standard Stereo`で試した。基準録音は`evidence/heartland-capture-01.wav`。 |
| 既定構成＋GM音源 | April 2006再頒布パッケージをWinetricks記載のSHA-256で照合した。`DirectX.cab`の`gm16.dls`をボトルの`system32`と`syswow64`の`drivers\gm.dls`に置き、再起動後に137 BPMの`heartland`を試した。録音は`evidence/heartland-capture-gm.wav`。 |
| MicrosoftのDirectMusic DLL 9個＋既定のDirectSound | February 2010再頒布パッケージをWinetricks記載のSHA-256で照合し、`dxnt.cab`のx86 DLLを原版のフォルダーに配置・登録した。原版は起動したが、選べる標準のAudioPathが作られず、Playは既定のAudioPathを選ぶよう求めた。 |
| MicrosoftのDirectMusic DLL＋MicrosoftのDirectSound | `dsound.dll`は`DllRegisterServer`を持たず、原版のDLL優先指定を加えた試行は起動画面から進まなかった。この組合せのボトルを別に保存し、運用用ボトルは編集・保存・再読込が成立した既定構成へ戻した。 |

`logs/gm-dls-sha256.txt`、`logs/dx-feb2010-dll-sha256.txt`、`logs/native-*.log`と`logs/dmp-native-dll-overrides.txt`に各試行を保存した。[Winetricksの取得元と抽出手順](https://github.com/Winetricks/winetricks/blob/f3890f670867b5ffbc3938726db45c0f7d16c8ba/src/winetricks)

## UTMの準備状況

UTMの登録済みゲストは空で、利用可能なWindows XP x86媒体は見つからなかった。Windows 11 IoT Enterprise LTSC 2024 Arm64評価版は、公式配布URLが既報のハッシュ不一致と同じ`26100.1742`英語版ファイルを指し、配布サイズも一致した。Microsoftの検証PDFに対応するISOを確認できなかったため、当該ISOの転送を中断した。ゲストへ渡す原版とQuickStart、x86 COM登録手順を読み取り専用の`downloads/dmp-utm-input.iso`へまとめた。パッケージのSHA-256は`253f49dbbf8ae53dd01b392dbc0967a2137374cbc8aab8a24b832323c89fcf5c`。Windowsゲストのインストールと原版の起動は未実施。[Microsoftの評価版](https://www.microsoft.com/en-us/evalcenter/download-windows-11-iot-enterprise-ltsc-eval) · [公式の確認用ハッシュ](https://cdn-dynmedia-1.microsoft.com/is/content/microsoftcorp/microsoft/final/en-us/microsoft-brand/documents/Windows11IoTEnterpriseLTSC2024EvalHashValues.pdf) · [配布ファイルとの不一致報告](https://learn.microsoft.com/en-us/answers/questions/6057422/sha256-mismatch-for-the-official-windows-11-iot-en)
