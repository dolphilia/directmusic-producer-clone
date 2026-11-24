# macOS版のSoundFont音源

2026-11-22。GeneralUser GS 2.0.3をmacOS版の既定の音源にした。デスクトップの初回CMake構成で配布元の固定アーカイブを取得し、SHA-256を検証する。Releaseの `Contents/Resources/SoundFonts/` に元のSF2とライセンスを配置する。[配布元と固定版](../../THIRD_PARTY_NOTICES.md#generaluser-gs)

## 設定と再生

`View → Transport → MIDI/Performance Options… → Default Synthesizer` で、GeneralUser GS、任意の `.sf2`、従来の内蔵音源を選ぶ。カスタムファイルは絶対パスをアプリの設定に保存する。適用時にファイルを読み込めなければ現在の設定を保持する。起動時に保存済みのカスタムファイルを読めない場合は同梱のGeneralUser GSに戻り、状態欄のツールチップに読み込みエラーを表示する。

`formats` がSoundFont 2のRIFFとプリセット／インストゥルメントのゾーンを解釈し、デスクトップが共有PCMと音色バンクを `engine` に渡す。本体のノートとSF2を同じ再生プランで扱うため、PChannel、AudioPath、Mute／Solo、Transport、Previewおよび範囲WAVに接続できる。既存のBandでDLS Collectionを指定した経路はDLSを優先する。その他のノートはBank SelectとProgram ChangeでGM／GSの音色を選ぶ。打楽器の指定はBandの打楽器ビット、GMの第10 MIDIチャンネル、または打楽器バンクで扱う。パッチはアプリ設定と既存のBand／MIDIイベントから選ぶ。

再生対象は256 MiBまでの16／24ビットPCMのSF2。キーレンジとベロシティ範囲、重ね音、チューニング、パン、ループ、音量エンベロープ、初期ローパス設定を適用する。初期アッテネーションはEMU系の発音に合わせる。SF2のモジュレーター、LFO、モジュレーションエンベロープ、SF2内蔵エフェクト送信とSF3圧縮は未対応。[SoundFont 2.04仕様](https://www.synthfont.com/sfspec24.pdf) · [FluidSynthのEMU互換アッテネーション](https://github.com/FluidSynth/fluidsynth/blob/master/src/sfloader/fluid_defsfont.c)

## Releaseでの検証

- macOS 15.6.1・Apple M1 Proの外部ディスク上でarm64 Releaseを構成し、コンパイルした。CTestは155件。GeneralUser GSの287エントリにはbank 120と128にある13組の打楽器キットを両方含む。新規回帰試験でGMとGSのBank／Program、明示したBand打楽器、Core MIDI入力と同じLive MIDI経路、無音の明示DLS経路の優先、壊れたSF2の拒否を照合した。
- Format 0、480 PPQN、120 BPMの合成MIDIを別プロセスで開いた。C4のピアノとバイオリンを各0.5秒、第10チャンネルのNote 36を0.25秒、全長を2秒とした。実デバイスのCore Audio callback上で、同梱バンク、300 Hzの合成カスタムSF2、内蔵音源、欠落時の同梱バンク復帰を比較した。各モードでStop後のpeakは0だった。
- 48 kHz、16ビット、ステレオ、96,000フレームの範囲WAVを出力した。独立したPCM集計でピアノ・バイオリン・ドラムの各区間で発音を確認した。カスタムの最初の音は300 Hz、欠落時のPCMは同梱バンクと一致した。
- 48 kHz／256フレーム、8 Sequence tracks、最大64ボイスの10秒負荷試験で、1回のループ折り返しと発音中の編集が続き、Core Audio callback 1,876回で処理期限超過は0件だった。
- GUI起動と `MIDI/Performance Options` の表示を確認した。カスタム設定の読み込みは別プロセスと専用設定ファイルで照合した。スピーカーの録音・聴取と物理MIDI機器は未確認。

候補と再現用のMIDI・SF2・設定・WAV・callback JSON・ビルドログ・SHA-256は、`/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/soundfont-2026-11-22/` に配置した。候補アプリは外部ディスクの通常Releaseの出力先にある。[外部ディスクの開発手順](external-storage.md)
