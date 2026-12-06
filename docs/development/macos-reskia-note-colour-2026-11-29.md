# 音符の配色ダイアログをReskiaで描画

音符の配色ダイアログの内容を、既存の色見本、プレビュー、色相と彩度・明度、RGB欄ごとReskiaのサーフェスで描けるようにした。JUCEのコンポーネントがレイアウト、入力、フォーカス、再描画の範囲を管理し、クラシック部品と標準のColourSelectorの描画命令をReskiaへ渡す。切替は `PRODUCER_RESKIA_CONTROLS` を使う。[描画経路](../../apps/desktop/src/editors/NoteColourDialog.cpp#L19)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功。署名済み実行ファイルのSHA-256は `4e5f1b39faa1b38c67944dbe36516d262f1189e066dfb93e0981b9b012300162`。ログ、スクリプト、候補・画素・RIFFの比較は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-note-colour/`、Projectと実機操作の証拠は `local/reskia-note-colour.qgMBCz/` に保存した。

英語・Retina 2倍・1280 ptのAppKit窓で、`local/evidence/wgui-9ceedcdd/WGUI-14-01/inputs/` の `Part Study.pro` と参照文書を別々に複製した。`ColorStudy.sgp` の入力SHA-256は `bdc1ed94c861b4e7a458e612a962b589ebde0af8a5e76c37d0db27a6fa17a32b`。2段目のPChannel 11のヘッダーからF11、Part、Unselectedを開いた。配色窓でDefine Custom Colorsを選び、色相 `(1419,345)` と色面 `(1320,315)` をクリックすると、両方式ともプレビューが `52CD6A`、RGBが `52`、`CD`、`6A` になった。Add to Custom Colorsで1番目に保存し、OKで音符に適用した。Undoでその色の選択が外れ、Redoで選択に戻った。保存して別プロセスで開くとカスタム欄のプレビューに `52CD6A` を復元した。[原版比較に使った素材と操作](wgui-14-01-2026-11-20.md)

両方式の保存SGPは全バイト一致し、SHA-256は `e456ecf9fd6b5488ba666dabdfeaa984c0485739e98bce85af3cb02743cd3dfe`。RIFF比較では2番目の表示の `pprc` 内にある未選択色の3バイト `0A0AFF`→`52CD6A` だけが変わり、他の文書は入力と一致した。Projectファイル間の差は参照更新時刻。`riff.json` に記録した。

通常のReskia表示では `Note color dialog: Reskia CPU raster` を記録した。比較した色見本の範囲133,400画素とプレビューの塗り5,920画素が一致した。グラデーション、色位置のマーカー、スライダー、文字の輪郭に画素差が出た。両方式のプレビューとRGB値、クリック座標、操作結果は一致した。`pixels.json` に比較領域と結果を保存した。生成失敗を強制して展開画面を比較すると、対象の659,936画素はJUCEの基準と一致した。初期素材の別コピーでも生成失敗を強制し、色変更・Undo／Redo・保存を行ってJUCEと全バイト一致するSGPを得た。通常の描画と強制失敗時の切替は `runtime.log`、強制失敗中の編集は `segment-reskia/fallback-edit/` に記録した。

次の候補でRGBスライダーのクラシック外観とキーボード入力を比較した。狭幅・別倍率と、アプリの画面への最終合成は引継ぎ項目。[RGBの追試](macos-reskia-batch-warnings-2026-11-29.md#rgbの入力と復元) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## 2026-12-02の色見本と親ウィンドウ

コンパクトと展開時のAppKit窓に、色見本・フォーカス枠・ラベル・ボタンを描くReskia専用面を載せた。展開時は色相・彩度明度・プレビュー・RGB欄の領域を既存のColourSelectorに割り当てる。`ColourPickerRaster` はこの領域だけで従来のReskia変換を使う。色の編集結果と履歴は既存の操作に接続している。[実装](../../apps/desktop/src/editors/NoteColourDialog.cpp)

アドホック署名済みarm64 ZIP `797c6bdeae32328fa811d62cbc7bdc91e1a46869ba00b2c83510a650e89bbcc3` を新規展開し、署名を検証した。実行ファイルのSHA-256は `50010f14a61d6bb70de4a3e6c0d1cbe296dbf4beb80529225f7b0bc30e0694d5`。標準160件、比較構成159件のCTestが通過した。[候補](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/sha256) · [標準CTest](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/compat-ctest.log)

英語1280 ptで `Part Study.pro` の `ColorStudy.sgp` を開き、2段目のPChannel 11からF11、Part、Unselected、Define Custom Colorsの順に操作した。1×のコンパクト窓と2×の展開窓を採取し、2×の先行と比べて色見本を含む143,400画素、展開部285,344画素が全画素一致した。1×と2×で操作部品のAX矩形が一致した。RGB欄に `24`、`7B`、`5A` を入力し、取消しで素材を保持した。再度入力してカスタムの1番目に追加し、確定・Undo／Redo・保存と別起動で `247B5A` を照合した。保存SGPは先行と全バイト一致し、SHA-256は `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016`。[通常操作と保存](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/native-form-recheck-colour-direct/edit/) · [別起動](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/native-form-recheck-colour-direct/reopened/)

`PRODUCER_NOTE_COLOUR_FORM_SURFACE_FAILURE` を `initial` と `resize` に指定し、AppKitの初回状態表示と、サイズ変更時の直前Reskiaフレーム保持をログで確認した。再描画後にカスタム色を編集・保存し、両試行のSGPは通常試行と全バイト一致した。窓全体の診断PNG、展開部の直接描画と入力、日本語条件を引き継ぐ。[初回失敗](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/native-form-initial-colour-direct/edit/) · [サイズ変更失敗](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/native-form-resize-colour-direct/edit/)

## 2026-12-02の展開部の退役

標準構成の色相、彩度・明度の面、マーカー、プレビュー、RGBスライダーのレールとつまみをReskiaの専用ビューへ移した。16進プレビューとRGB数値はAppKitのテキスト欄に載せ、入力の確定とTab移動を既存の色選択・履歴に接続した。スライダーの入力とAXは既存のホストが受け持つ。標準構成の `NoteColourDialog.cpp.o` の未解決シンボルに `ColourSelector` と `paintClassicControl` は0件。比較構成には比較用の `ColourSelector` を残す。[実装](../../apps/desktop/src/editors/NoteColourDialog.cpp)

署名済みarm64 ZIP `c056d3301e55c398f5d2a46bb792e5dcbf5841fe816ddbd08177b37ba929911a` を空のディレクトリへ展開し、実行ファイル `424eda11a71ec53884814c4e9f8aef0b32aa9f3f4bad4c505b1a63dc88d2dcb9` の署名を検証した。標準構成160件、比較構成159件のCTestが通過した。[候補のハッシュ](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/sha256)

`Part Study.pro` の `ColorStudy.sgp` で、2段目のPChannel 11からF11、Part、Unselected、Define Custom Colorsへ進んだ。英語1×／2×でクリック領域とAXを照合した。RGB欄への入力とTabで `247B5A`、先行の色相・色面と同じ相対位置のクリックで `52CD6A` を得た。取消し、カスタムへの追加、確定、Undo／Redo、保存と別起動を両ケースで照合し、保存SGPはそれぞれ先行と同じハッシュ `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016` と `e456ecf9fd6b5488ba666dabdfeaa984c0485739e98bce85af3cb02743cd3dfe` だった。[RGB入力と保存](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/custom-picker-colour-direct/edit/) · [色相・色面の操作と保存](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/custom-hue-colour-direct/edit/) · [別起動の色相試験](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/custom-hue-colour-direct/reopened/)

2×の色見本143,400画素は先行と一致した。展開部の285,344画素のうち152,228画素に差があり、連続グラデーション、マーカー輪郭、レールと文字が主な差だった。色面と色相帯のクリック座標を維持した。展開ウィンドウの診断PNGは `--snapshot-note-colour` で採取し、1026×688画素にAppKitの数値欄と両Reskia面を含めた。[先行のスクリーンショット](../../local/juce-retirement-dec01/note-colour-form.yLTS1u/native-form-recheck-colour-direct/edit/color-2x.png) · [展開ウィンドウの診断PNG](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/custom-picker-colour-direct/edit/appkit.png)

`PRODUCER_NOTE_COLOUR_PICKER_SURFACE_FAILURE` の `initial` と `resize` で、それぞれAppKitの状態表示と前フレーム保持を確認した。復旧後はRGB欄から `247B5A` を確定し、同じPropertiesから配色窓を開き直して適用値を確認した。Fileの `Save ColorStudy.sgp` で保存し、両試行のSGPは通常操作と全バイト一致した。ショートカットで保存した先行の障害試行ではディスクへの反映を確認できず、文書名を指定するメニュー操作で再試験した。新しい展開部の日本語表示は統合試験に引き継ぐ。[初回失敗と復旧](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/picker-fault-menu-initial-colour-direct/edit/) · [倍率変更時の失敗と復旧](../../local/juce-retirement-dec01/note-colour-picker.ZBuMK0/picker-fault-menu-resize-colour-direct/edit/)
