# AudioPath DesignerのInsert New Effect

段階2。標準ReleaseのInsert New Effectは、本文・ラベル・候補欄・一覧・ボタンを専用Reskiaビューで描き、AppKitが文字入力、フォーカスとAXを扱う。ウィンドウは従来と同じ位置にネイティブタイトルバーを表示する。既存のモーダルが選択と名前を受け取り、AudioPathの編集と履歴に渡す。比較構成では従来のフォームを使用する。[専用ビュー](../../apps/desktop/src/appearance/InsertEffectContent_mac.mm) · [AudioPathの入口と編集](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [比較元](macos-juce-retirement-audiopath-editor-forms-2026-12-02.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `15adb78fbfa3430bea1ce7572f3feebbcec4b37578265b86483cbd3fe6a5ab97` |
| 比較用ZIP | `561e3e564b001a699c33400c763ed5ee4c35aa142808b14f00e30d0fae01e8fb` |
| 展開済みarm64実行ファイル | `a85c01ce79f53c5445a5acdeed3856ef3f5fe0c2f97c0b6db7ff16478aba0452` |
| アドホック署名済みZIP | `a2a20a87a9aa2c807fd6f882f3cd0e67eae947fa232fe568a7b81ec5b67df5f7` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |

空の出力先にZIPを展開し、arm64と `codesign --verify --deep --strict` を確認した。専用ビューと共有AppKitボタンのコンパイル依存、および専用ビューの未解決シンボルにJUCE参照はなかった。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[署名・コンパイル依存・シンボル](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-candidate/) · [標準ReleaseのCTest](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-release-ctest.log) · [比較構成のCTest](../../local/juce-retirement-dec01/audiopath-insert-effect-compat-ctest.log)

比較は `Path Designer Proof.pro` の作業コピーを開き、Treeから `Path Study.aup` に入る。入力BufferでInsert Effect...を開く。PaletteからはFileOutputを選んでReturn、またはWavesReverbをEffects Listへドラッグして開く。親フォームと一覧の診断入口はそれぞれ `--snapshot-project-choice` と `--snapshot-audiopath-choices`。親フォームの故障注入は `PRODUCER_AUDIOPATH_INSERT_EFFECT_SURFACE_FAILURE`、一覧は `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を使用する。[比較元の表示](../../local/juce-retirement-dec01/audiopath-editor-parents-baseline-en2/) · [Effect Paletteの比較手順](macos-juce-retirement-audiopath-effect-palette-2026-12-01.md)

## 表示と編集

英語2×では先行と同じ `636,372,282,182` ptに親フォームが開く。初期選択はAECで、名前とOKは無効。7行の一覧ではChorusのクリックで一覧が開いたままとなり、スクロール後にWavesReverbを選ぶと名前が `WavesReverb1` になる。通常時とスクロール後の一覧はそれぞれ87,720画素が先行と一致した。初期の親フォーム全体は205,296画素中5,537画素に差があり、主な差はタイトルバーとの境界と文字・枠の縁に出た。名前欄のAXはテキストフィールドを報告し、入力中の値を取得できる。[初期画面と保存](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-full-en2/) · [親フォームとAX](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-keyboard/)

PaletteのFileOutputをReturnで開くと `FileOutput1` が入る。空白だけの名前と、既にFileOutputを持つBufferへの追加では従来の警告を表示した。Mix-inでは254文字と絵文字1文字を入力すると、その後の2文字を受け付けなかった。続いて ` Effect あ 😀 ` を入力し、前後の空白を除いた `Effect あ 😀` をReturnで確定した。保存、Undo／Redo、別起動後のEffects Listで同じ名前を確認した。[FileOutputの警告、文字制限、保存と復元](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-keyboard/)

PaletteからWavesReverbをEffects Listの末尾にドロップすると `WavesReverb1` が入り、先行と同じAUPを保存した。SHA-256は `f4d4608333b49e16e719117da3d07b7f1499668414b41d9bb21a2292a08885e5`。Undoで入力、Redoで保存後のバイトに戻り、別起動で新たに開くと `WavesReverb2` が入った。Escで閉じると保存済みファイルを保持した。[ドラッグ、履歴と別起動](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-palette/)

英語2×と日本語1×でAdd Buffer、Insert Effect、Insert Send、Send Propertiesを順に編集し、履歴と別起動を確認した。独立RIFF照合でWavesReverbの効果IDと名前、Sendの宛先と減衰を読み出した。先行候補と各試行の保存差はMono Mix-inの生成GUIDの2箇所に限られた。[日本語1×の操作と保存](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-full-ja1/) · [独立RIFF照合](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-full-riff.json)

## キー操作、診断と復旧

英語1280 pt・1×と日本語900 pt・2×でも、AECでの無効状態、Escで一覧を閉じたときの選択保持、FileOutputへ切り替えた後の入力と有効化、Tab順、Cancel上のReturnによる取消しを照合した。診断PNGは親フォーム564×308 px、候補一覧510×172 px。親フォームの実画面の内容領域との差は173,712画素中3,900、一覧は87,720画素中1,413で最大RGB差1だった。親の診断PNGはネイティブタイトルバーの内側にある矩形を記録する。[英語1×](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-en1/) · [日本語2×](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-ja2/) · [親フォーム診断](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-diag/) · [候補一覧診断](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-popup-diag/)

親フォームと一覧の初回作成をそれぞれ失敗させ、AppKitの状態表示と復旧後の編集を確認した。同じ画面で2×→1×→2×と切り替えた試行では、親と一覧が前のReskiaフレームを保持した。往復後の一覧は87,720画素が一致した。親フォームの画素差は最大RGB差8で、同じ位置と操作状態に戻った。復旧後にWavesReverbを確定し、保存とUndo／Redoを確認した。[親フォームの初回失敗](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-initial/) · [一覧の初回失敗](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-popup-initial/) · [親フォームの倍率往復](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-resize/) · [一覧の倍率往復](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-popup-exact/)

共用の文字入力を使うMotif Lengthの3桁制限と保存、Edit Variation SeedのUnicode付き貼り付けと保存を再試験した。[Motif Length](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-motif-regression/) · [Edit Variation Seed](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-seed-regression/)

## Core Audioと範囲WAV

編集したAUPを `Send Arrangement.sgp` のPrimaryに組み込み、実機の48 kHz Core Audioで演奏して別起動から再演奏した。両回とも2秒で自然終了し、DLS発音72,000フレーム、ピーク0.071097604930401、再生終了後のピークとルーティング・コールバックの欠落は0だった。0〜3,072 tickの48 kHz・16-bitステレオWAV 96,000フレームは先行と全バイト一致し、SHA-256は `1e1f68469cedb57a57206234183e0ae399fdf6f8258332a6c0d23a9d7118c63f`。物理画面間の移動と音響録音・聴取は統合試験で確認する。[実機再生と範囲WAV](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-audio/) · [独立照合](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-summary.json) · [GUI試験一覧](../../local/juce-retirement-dec01/audiopath-insert-effect-verified-matrix.log)
