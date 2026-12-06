# Lyric、Markerと時刻イベントTrackの浮動PropertiesをAppKitへ移行

2026-12-05。段階6b。LyricとMarkerの編集欄、Script TrackとSegment Trigger TrackのGroup AssignmentとFlagsを共用Properties窓へ直接配置し、埋め込みpeerを外した。編集中の入力、取消し、スピンと履歴は従来の楽譜時刻とイベント更新へ接続する。Segment Trigger TrackはイベントのPropertiesと窓寸法を分け、既定高さを172から184 ptへ変更した。Flagsの最下段と枠が表示されることを診断画像で確認した。[Lyricの本文](../../apps/desktop/src/editors/NativeLyricProperties_mac.mm) · [Markerの本文](../../apps/desktop/src/editors/NativeMarkerProperties_mac.mm) · [Trackのグループとフラグ](../../apps/desktop/src/editors/NativeTimedTrackProperties_mac.mm)

受入候補の展開済みarm64実行ファイルは `14bd7a7973fcc68dc8a4fb0423a712075e7f4382388c3e1016d33c783976d658`、ZIPは `40d221e304e18df76f4397fc755fc073833bb7ddfc42066d8acae0b643c5627d`。標準ReleaseのCTest全160件と比較構成全159件が通過した。再リンクした `__TEXT,__text` と署名済み候補は一致し、描画専用102オブジェクトにJUCEヘッダー参照は0件だった。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-native-lyric-marker-signed.EqOn6u/)

## 時刻イベントTrack

`Timed Event Proof.pro` で、Segment Trigger TrackのGroup 1だけを外そうとして保持し、Group 32を追加した。Script Trackの32グループとUse Clocktimeの無効状態を確認した。両方のTrackでEnable PlayとAudition (Design) Onlyの変更・Undo／Redo・別起動を行った。日本語1×の初回描画失敗と復旧を `03ad7723…` で照合し、窓寸法を修正した候補で英語2×を再試験した。保存SGPのSHA-256はSegment Triggerが `96863a7e6f1fefe4c185fb154ca8e31b9a638b8c5f58379057464b6a52991f35`、Scriptが `721270ae8d33d933ac64f16f3702ed3b1a9d9ea496fe99109cfeabd676a1b1f4`。両候補の保存値は先行と全バイト一致した。独立RIFF読取ではSegment Triggerの `trkh` が `0x00000001` から `0x80000001`、Scriptの `trkh` は `0xffffffff` を保持し、両方の `trkx` は `0x38` から `0x28`、`sgpo` は `1` になった。[日英・診断・独立RIFF](../../local/juce-retirement-dec01/appkit-native-cue-properties-accepted-proof.kDkGB1/track/)

最初の署名候補 `03ad7723…` と先行候補で保存結果を別起動し、元と編集後の範囲WAVをそれぞれ全バイト一致で照合した。Segment Trigger Trackを無効にした保存ではDLS出力が48,000から0フレーム、Script Trackを無効にした保存ではScript実行が1から0回になった。48 kHzで自然停止し、外部コールバック・描画期限・ルーティングの欠落はすべて0件だった。最終候補の窓寸法を修正した後も、両Trackで同じSGPを保存した。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-cue-properties-accepted-proof.kDkGB1/track/timed-track-playback/) · [最終候補の診断PNG](../../local/juce-retirement-dec01/appkit-native-cue-properties-accepted-proof.kDkGB1/track/height-fixed-en2/)

## LyricとMarker

`Event Track Study.pro` のLyricでは、英語2×と日本語1×でTick 1から5への確定、6へのスピン、Belongs To Beat 2から3への変更、Tab、Esc、保存・履歴・別起動を確認した。編集したSGP `43ba114a64eb7204aebc954552fb6ee647f60a98c5e8ee0cf2f59770725d1761` は先行と一致した。歌詞の編集では `Lyric B Revised` と日本語IMEの `日本語` を別起動で読み直し、IME変換取消しと単独の履歴を照合した。文字編集と時刻編集を別プロセスで再演奏し、それぞれ3,841 tickの `Lyric B Revised` と3,846 tickの `Lyric B` の通知、48 kHz、DLS 360,000フレーム、自然停止時ピーク0、外部コールバック・描画期限・ルーティングの欠落各0件を確認した。歌詞変更前後の範囲WAVは360,000フレームで全バイト一致し、SHA-256は `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`。英語の診断PNGと日本語の初回復旧を採取した。[Lyricの操作・診断・WAV](../../local/juce-retirement-dec01/appkit-native-cue-properties-accepted-proof.kDkGB1/lyric/)

同じProjectのMarkerで、Typeの読み取り専用、上下のMarkerとEnterの切替、Tickの取消し、23への確定と24へのスピン、履歴と別起動を日英で確認した。独立RIFF読取で `MARK/play` は4,224から4,248 tick、`MARK/vals` は4,224 tickを保持し、変更箇所以外のバイトは一致した。署名候補の保存SGPは先行と同じ `02cb4b5d352ad69af427d65cdaa86e67bc9187a6bbc7b894dd0f430891df9de4`。日本語で本文の描画を初回失敗させ、復旧後に保存した。英語の通常表示を診断PNGで採取した。[Markerの操作と診断](../../local/juce-retirement-dec01/appkit-native-cue-properties-accepted-proof.kDkGB1/marker/) · [独立した保存結果の照合](../../local/juce-retirement-dec01/appkit-native-cue-properties-accepted-proof.kDkGB1/independent-verification.txt)

署名候補と検証資料をCT2000X8へ保管し、ファイルのSHA-256と展開アプリの署名を照合した。[外部保管台帳](../../local/external-storage/juce-retirement-native-cue-properties-2026-12-05.tsv)
