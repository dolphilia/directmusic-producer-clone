# HALion音色ブラウザーで確定前に試聴する

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。BandとSequenceの共通ブラウザーに、停止中の **Audition** を接続した。単体Programを開いたときも、ブラウザーで試聴してから **Choose** で確定できる。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#3-音色の試聴とproject移行) · [利用ガイド](../guides/halion/sounds.md#割り当てを確定する前に試聴する)

## 試聴Slotと取消し

試聴を開始すると、現在の標準音源のMultiを一時インスタンスにコピーする。HALion 7ではB1のローダーと、現在の曲のBand切替に必要なB Slotを除外する。Sonicでは曲のノート、MIDIイベント、Band、読み込み済みの単体Programに対応するSlotを除外し、旋律用にはch 10も予約する。空きがないときは試聴できない理由を表示し、**Choose** を使える状態に保つ。Sonicの登録名で選んだGM音色は、既存のBandとProjectのGM登録方式に従い、MIDI Program Changeの番号を保存する。[試聴の準備処理](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [共通ブラウザー](../../apps/desktop/src/editors/HalionProgramBrowser_mac.mm)

行の選び直し、**Stop Audition**、Esc、ウインドウの閉鎖、Play、Project切替で、前の要求を無効にする。曲のラックと試聴ラックのMIDI配送は独立している。試聴音はモニターに合流し、ProducerのWAV収録や書き出しに入らない。SonicのGMと単体Programの準備には先行試験で使った待機時間を引き継いだ。[試聴の音声経路](../../modules/engine/src/audio_player.cpp) · [Sonicの先行計測](halion-sonic-preload-2026-12-07.md)

## 通常Releaseの照合

工場音色の準備中に別の行を選び直し、最終選択の試聴が完了した時点でCore Audioの発音を確認した。単体ファイルを選んだ場合も **Audition** と **Choose** が並び、HALion 7ではEsc、Sonicではウインドウの閉じるボタンで試聴を取り消した。PChannel 1の表示は両製品とも元の **[GM 002] Bright Acoustic Piano** のままだった。取消しケースの `.pro` と `.sgp` は入力とバイト一致し、別起動の通常再生で発音した。

| 製品と試聴対象 | 48 kHz callbackのピーク | 非ゼロのフレーム数 |
| --- | ---: | ---: |
| HALion 7 `[GM 003] Electric Grand Piano` | 0.141 | 43,336 |
| HALion 7 `HALion Solo Analog.vstpreset` | 0.438 | 46,218 |
| Sonic 7 `[GM 004] Honky-Tonk Piano` | 0.142 | 49,260 |
| Sonic 7 `Sonic Organ.vstpreset` | 0.329 | 64,510 |
| Sonic 7 `Registered GX Organ`（GM 017） | 0.147 | 41,004 |

Sonicの単体Programの非ゼロフレーム数は、GMの試聴後から増えた数を示す。登録名の試験では、Factory GMで発音する番号17にテスト用の表示名を設定した。Bandからその名前を検索して試聴し、確定・保存後のPChannel 1はMIDI値16だった。全16 MIDIチャンネルにノートを置いたProjectでは空きSlotがない旨が表示され、発音は0フレーム、**Choose** は有効だった。

Releaseの全CTest 161件が通過した。外部出力を使うラック回帰試験で、ポートBの予約Slotへの配送、取消し後の無音、Playで試聴ラックを外して曲のラックだけが鳴ることを確認した。後続の試験では、両製品で試聴の発音中・読込中のProject切替を照合し、HALion 7のBandから同名の工場音色をライブラリ別に選んで試聴した。物理出力の録音・聴取は統合受入で扱う。[Project切替と同名音色の追試](halion-expansion-project-switch-relink-2026-12-08.md) · [Core Audioと保存内容の照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-browser-audition.0RWMMn/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-browser-audition.0RWMMn/ctest-final.log) · [保管資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-browser-audition.0RWMMn/SHA256SUMS)
