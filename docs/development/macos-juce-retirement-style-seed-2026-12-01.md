# Edit Variation Seed

2026-12-01（日本時間）。段階2。枠と縦並びのボタンを専用のReskiaビューへ移し、AppKitで数値の選択・入力とボタン操作を受ける。既存の対話ウィンドウが範囲検証と結果の受け渡しを行い、浮動Propertiesが開いた時点のStyle Trackに反映する。標準Releaseの日常操作と `--snapshot-style-seed` は同じ専用描画を使う。比較構成は従来の画面を使う。[描画と入力](../../apps/desktop/src/appearance/StyleSeedContent_mac.mm) · [既存窓との接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [移行前の操作と保存](ui-fidelity-uif-06-150-2026-11-16.md)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `087eaf21c95f48f1eda1cfee31faac203b6e7d21ec7328c36caf4031bbefa4a7` |
| アドホック署名済みZIP | `78fc6790426650178eb9d4df3b9042a4263ec76a029c17b8a610cd1b3f6cbc0b` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Project2.pro` | `1f09a80884aa1d6be46a176857a3439c4c95662ad69fcfb77aaa288f14f75e70` |
| 入力 `Segment2.sgp` | `4ac6eb82be7e4bc8ac3cfcad7e95c3198d39cdf50c60eeafdec02f4ce8a8f08d` |

先行候補はMotif Lengthを移した `362a1bb8…`。新候補を空の場所に展開し、arm64、`codesign --verify --deep --strict`、専用ビューのコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/style-seed-verified-candidate/) · [標準CTest](../../local/juce-retirement-dec01/style-seed-verified-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/style-seed-verified-compat-ctest.log)

`Project2.pro` の `Segment2.sgp` を開き、Style行の見出しを選んでF11 → Seed Variations → Edit Seed...を押す。日英1×／2×で既定値1の全選択、TabとShift＋Tab、英語2×でCancelにフォーカスした状態のReturn、日本語2×でEscと元データの一致を照合した。画面はネイティブのタイトルバーを含め328×128 ptで、入力欄は113×17 pt、OK／Cancelは各88×21 pt。AppKitのAXは入力欄とボタンの各辺を1 pt広く報告する。入力欄のフォーカス枠は共用部品の紫になった。英語2×の診断PNGと通常提示の重なる109,824画素は113画素が異なり、RGB成分差の最大は18だった。[先行画面](../../local/juce-retirement-dec01/style-variation-seed-baseline-en-retry/) · [英語2×の選択・Tab・診断](../../local/juce-retirement-dec01/style-seed-verified-tab-en2/) · [日本語2×の取消し](../../local/juce-retirement-dec01/style-seed-verified-esc-ja2/) · [英語1×](../../local/juce-retirement-dec01/style-seed-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/style-seed-1x-ja/)

英語2×で文字キーだけを入力すると選択は変わらず、`a4294967295tail8` の手入力はASCII数字10桁の `4294967295` が残った。日本語2×で `-7tailabcdX` をクリップボードから貼り付けると `-7tailabcd`、英語2×で `-7abcdef😀xz` を貼り付けると `-7abcdef😀x` が残った。いずれも先頭から10文字を保持し、負号付きの数値接頭辞を従来どおり符号なしの `4294967289` として保存した。0と `4294967296` は既存の警告を手前に表示し、警告を閉じた後に入力値を再選択した。試験後に貼り付け前のクリップボードを復元した。[上限値](../../local/juce-retirement-dec01/style-seed-verified-max-en2/) · [符号付きの貼り付け](../../local/juce-retirement-dec01/style-seed-verified-paste-ja2/) · [Unicodeを含む貼り付け](../../local/juce-retirement-dec01/style-seed-verified-unicode-en2/) · [範囲外の警告](../../local/juce-retirement-dec01/style-seed-verified-invalid-en2/)

確定後にEdit Seed...へフォーカスが戻り、保存後の別プロセスで両入力値がそれぞれ全選択された。上限値と符号付き貼り付けで保存したSegmentは、それぞれ先行候補の保存と全バイト一致した。独立したRIFF照合ではStyle Trackの `psrd` 内のseed値だけが変わり、有効フラグは1のままだった。[先行の上限値](../../local/juce-retirement-dec01/style-seed-reference-max-en2/) · [先行の貼り付け](../../local/juce-retirement-dec01/style-seed-reference-paste-en2/) · [保存値とSHA-256](../../local/juce-retirement-dec01/style-seed-verified-candidate/verification.json)

初回のサーフェス生成失敗はAppKitで状態を表示し、同じ画面の2×→1×→2×の生成失敗では直前のフレームを保持した。復旧後はボタン領域が全画素一致し、選択中の数値欄で42画素が異なった。RGB成分差の最大は18だった。共用の数値入力を使うMotif Lengthの3桁制限、Tab、取消しも再試験した。[初回失敗](../../local/juce-retirement-dec01/style-seed-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/style-seed-resize-en/) · [Motif Lengthの回帰](../../local/juce-retirement-dec01/style-seed-motif-length-regression-en2/)

編集に使用した `Project2.pro` では、両候補の範囲WAVが一致したものの、WAVと実機コールバックの発音フレームは0だった。音声照合では、各候補が保存した `psrd` の上限seedを、DLS発音を確認済みの `External-after.pro` と `External.sgp` の個別の作業コピーへ移した。6144 tickの48 kHz・16 bitステレオWAVは192,000フレームのうち159,760フレームに信号があり、両候補で全バイト一致した。SHA-256は `ebb92a88f21a7aed2855986df4cbaf898ade6fe17424b09b19d708381bc9c1c4`。新候補でMacBook Proのスピーカーを選んだCore Audioプローブは256 callbackを受け、DLS発音は初回と再生し直した回で各6000フレーム、Stop後は両回ともピーク0だった。音響録音・聴取は統合試験に引き継ぐ。[発音0の素材とログ](../../local/juce-retirement-dec01/style-seed-playback/) · [発音素材の作成手順](../../local/juce-retirement-dec01/prepare-style-seed-audible.py) · [範囲WAVの両候補](../../local/juce-retirement-dec01/style-seed-audible-playback/) · [Core Audio](../../local/juce-retirement-dec01/style-seed-audible-playback/candidate/coreaudio.json)
