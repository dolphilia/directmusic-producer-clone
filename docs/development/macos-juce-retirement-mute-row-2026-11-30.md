# 横TimelineのMute本体を直接描画

2026-11-30。英語1280 pt・Retina 2×。先行展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` と、試作のarm64実行ファイル `279f5a63c600ce19c9210deeb67d14951c53a51e113a59a557f6aa14ce792de4` を比較した。試作はアドホック署名済みZIP `35493b1312bfb27b2bfbe12ac3189ad0c5d5396d09ef1064a03f7946be4958f6` を空の場所に展開し、署名検証後に起動した。両候補でAppKit窓とReskiaの外枠・エディター・部品を有効にした。試作は `PRODUCER_NATIVE_SEQUENCE=1` と `PRODUCER_NATIVE_MUTE_ROW=1` に加えてCC・Marker・Lyric・Grooves・TimeSig・Tempoの専用行を有効にした。MacのCore Audio初期化が止まるため、同じ診断条件で音声デバイスを切り離した。[音声デバイスの診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

`Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）、`Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）、UI設定（`a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`）を候補ごとに複製した。専用NSViewは本体の拍線、消音のX、Remap先の番号、選択、ドラッグの枠、折りたたみ時のPChannel要約を描く。見出し、左のPChannel欄と開閉ボタン、関連メニューは既存ホストが提示する。[Muteの編集と描画](../../apps/desktop/src/editors/Timeline.cpp) · [従来の回帰試験](reconstruction-gui-marker-mute-2026-11-12.md)

1. TreeからSegment1を開き、Muteの開閉ボタンで折りたたんで再展開した。両候補で同じ領域をクリックでき、AX上の `Collapse Mute PChannels` と `Expand Mute PChannels` が切り替わった。
2. PChannel 2の `(449, 541)` ptを押したまま `(491, 541)` ptへ移動し、枠を採取した。Escを押してからボタンを離し、保存SGPが入力と全バイト一致することを確認した。
3. PChannel 2の第2小節第2拍を単独でクリックした。両候補で履歴は `Undo Unmute Beat`。確定・保存・Undo／Redoを繰り返し、別プロセスで保存済みの4行表示を復元した。変更後のSGPは両方 `632c867a0ccd6a439d8f127567ae895882e2989a9ee82b59fc048d06c6e77ff1`。
4. 独立RIFF読取では、`mute` からPChannel 2の3840 tickと4608 tickの境界だけが消え、5376〜6144 tickの消音を保持した。PChannel 3の3840〜11,520 tickのRemap先6と `mutu` は一致した。通常画面の73,500画素でRGB差は基準・確定・別起動が各1,105、ドラッグが1,119。折りたたみ行の33,000画素では855。比較した下側の罫線は一致した。専用PNGのSHA-256は `d376208669c25e5c63f435ea8d54e6d1c640efe2569e3c85215f8206d0be556f`。

0〜11,520 tickの範囲WAVは両候補とも48 kHz・ステレオ360,000フレーム。入力の各WAVは `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`、解除後の各WAVは `e85458f516351485bea0d454e5e4e168c9ca8a37a942a8e123ba4b2a01679353`。通常起動での消音・Remapを含むCore Audio、PChannelそのものの追加・削除と行送り、連続ドラッグの確定を引き継ぐ。

Reskia Releaseの全160 CTestが成功した。専用描画とテストのコマンド、コンパイル依存、シンボル、ライブラリにはJUCEの参照が出なかった。同じ試作のアプリ全体では、リンクマップに `juce_graphics` 18、`juce_gui_basics` 5、`juce_gui_extra` 1、`juce_audio_processors` 1のコンパイル元があり、静的な退役は継続する。未strip実行ファイルと展開候補のUUIDはともに `44F7F4E6-F2EC-3BAB-9E95-F64BC1C05F8D`。動的依存は別途 `otool -L` で採取した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-mute-row/`、`mute-lane-tests/` と `mute-row-static-audit/`。[台帳と先行静的調査](macos-juce-retirement-baseline-2026-11-30.md)
