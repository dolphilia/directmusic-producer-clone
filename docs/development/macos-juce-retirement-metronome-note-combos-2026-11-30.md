# MetronomeのBeat OneとOther Beatsの音符コンボ

2026-11-30。Metronome Optionsの音符欄を固定Reskiaの専用NSView、両方の候補一覧をAppKitのNSPanelへ接続した。各一覧はMIDIノート127から0までを降順に並べる。開いた時点では選択行を一覧の先頭に置き、末尾に近い場合は下端まで表示する。欄と一覧の行高、ボタンのないつまみの幅・位置・配色、確定と取消し、既存のMetronome設定への受け渡しを引き継いだ。[音符欄と設定の入口](../../apps/desktop/src/appearance/TransportOptions.cpp) · [一覧の表示と入力](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [旧欄と一覧](macos-juce-retirement-transition-options-combos-2026-11-30.md#metronomeの再開用比較)

| 候補・素材 | SHA-256 |
| --- | --- |
| 旧欄と一覧の展開実行ファイル | `70989b685ccdf590ac4a42011b64a2a48223b02dc2983a67ce6d212e8ca3cf59` |
| 専用欄と一覧の展開実行ファイル | `3391eb8140c6adf953d3a22243ce89f668ee3999b6b6bb4c564153b912ac80e7` |
| 同候補のアドホック署名ZIP | `65481553e0499f00405d94acfe397c4b0e9897ecef690b5ef31cbd1094eeaa02` |
| 同梱 `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Count Study.pro` | `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440` |

標準macOS Releaseで全160 CTest、Reskiaなしの比較構成で全159 CTestが成功した。ZIPを空の場所へ展開し、arm64と `codesign --verify --deep --strict` を確認した。両候補を `--open`、`--ui-settings`、`--monitor-probe` で起動し、AppKit窓と固定Reskiaを有効にした。素材は別々の作業コピーで開いた。素材・設定のSHA-256と起動ログは各試行にある。Core Audioの機器照会は12秒で応答しなかったため、画面試験とPCM出力には両候補とも機器列挙を省く診断条件を用いた。

## 通常操作と設定の復元

Metronomeボタンを右クリックし、Beat One Note valueを開くと `C 3 - Kick Drum 1`、Other Beats Note valueを開くと `C# 3 - Side Stick` が先頭に出た。ホイール入力で別の行を表示し、下矢印とEscで元の値とAXフォーカスへ戻った。再表示のたびに選択行が先頭に戻った。新候補のAXExpandedは開いた状態で `true`、閉じた状態で `false`。Beat Oneは下矢印とReturnで `B 2 - Kick Drum 2`、Other Beatsは右端寄りのクリックで `C 3 - Kick Drum 1` に変えた。親をOKで閉じると音符番号35と36が保存され、別起動のMetronome Optionsで復元された。他のMetronome設定も両候補で一致した。Projectと参照素材は保存と別起動の前後で全バイト一致した。

日英・1×／2×で表示、キー、クリックと取消しを照合した。英語1280 pt・2×で欄は173×18 pt、一覧は両方173×86 pt。旧候補と同じ画面座標に7行を表示した。つまみ内部の画面のRGB値は両方 `#43a2c8`。閉じた欄の文字幅はBeat Oneが163物理px、Other Beatsが150物理pxで一致した。閉じた欄の画素差はBeat One 704／12,456、Other Beats 748／12,456。初回一覧の画素差はそれぞれ5,668／59,512と5,608／59,512で、主に文字輪郭とつまみの端に差があった。同じホイール入力後の先頭行と下端の部分行を画像で比較した。旧候補の `Combo list items` に対応する開閉は、新候補では `Classic choice list: dedicated Reskia NSView in AppKit panel` だった。

## 復旧・出力・影響範囲

初回サーフェス作成失敗を `PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` で起こした。両一覧の `Choices unavailable`、復旧後の再描画、Escと音符の確定を確認した。2×→1×でBeat One、1×→2×で開き直したOther Beatsの一覧を表示したまま `resize` を発生させ、両一覧が前のフレームを保持して復旧した。初回の切替では閉じた欄のフレーム保持も記録した。復旧後に音符35と36を保存した。Metronomeの独立窓・一覧を画面PNGで採取した。独立窓のアプリ内診断PNGは外枠の段階の対象に残る。

各候補で保存した音符設定を読み込んだProjectを0–4,608 tick、48 kHzで書き出した。144,000フレームのWAVは全バイト一致し、SHA-256は `6a1992bcc42617b04179207ffb45c0f34425a8b48d6ed41ceb56fd264e5b192a`。このWAVは文書の範囲書き出しの結果。選択音符の実機再生とカウントイン、物理ディスプレイ間の移動は引き継ぐ。[Metronomeの実機試験基準](reconstruction-gui-transport-options-2026-11-12.md)

共用パネルを変更したため、同候補でBookmarksの長い一覧、Secondaryの割当と解除、Transition Optionsの3欄と親のモーダル状態、DLS試聴先を再試験した。結果は `metro-completion-status.txt` の各試行と候補別の画像・AX・ログに保存した。

外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の `metro-ref-*`、`metro-native-*`、`metro-pixels.txt`、`metro-scale-checked/`、`metro-offline-*` と `metronome-notes.zsh`。ビルド・署名は同じ作業ルートの `metronome-note-combos-native/`。[対象の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## MIDI Performance Optionsの再開用比較

候補 `3391eb81…` の `Count Study.pro` を開き、MIDI/Performanceボタンから設定を表示した。音声機器を列挙しない診断条件で、保存済みだが見つからないMIDI入出力とAdvanced Echoの2行目を設定の試験コピーに加えた。Noneへの切替に伴うポート欄の無効化、Echoの同一入力、System Default、Input monitoring、無効なWindows用Synthを飛ばすキー選択、SoundFont参照欄の表示、Advancedと親の取消しを採取した。別の作業コピーでMIDI Thruを設定し、別起動で復元した。Projectと参照素材は全バイト一致。`perf-old-complete/`、`perf-reference/`、`performance-choices.zsh` に操作と画像、設定がある。[先行の実機操作](macos-reskia-bookmark-transport-integration-2026-11-29.md#transport-options)
