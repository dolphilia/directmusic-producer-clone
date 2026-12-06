# Add／Edit DLS Audition Target

2026-12-01〜02（日本時間）。段階2。DLS ConditionsのAddとEditの本文、ラベル、枠、OK／CancelをReskiaの専用ビューへ移した。AppKitでNameとPlayback rateを編集し、DLS supportの既存の一覧を `ClassicChoicePopup` で提示する。Export Audioとの共用部分を `TextChoiceContent` にまとめ、既存のモーダル窓が確定と取消しを仲介する。名前・再生レートの検証と設定の保存は、両構成で同じ処理を使う。[フォームの接続](../../apps/desktop/src/appearance/DlsConditionsToolbar.cpp) · [共用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [一覧の先行受入](macos-juce-retirement-document-modal-choices-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `83b58813d3237c13ceac2dd1d9cbde624cd47d415b8a379dfc9d60bdf9322c5c` |
| アドホック署名済みZIP | `5e0b7ff650921e3ecef7f66366b73e0d850d4becaee5045c9adf8053d45f4efe` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `S3 Study.pro` | `a7fc6e9acbd3e6b7436051fe76b83928824a9f9e78aae90a7732feb524ec50af` |
| 入力 `S3 Collection.dlp` | `b43830ac490eeae3fa07346ead20012e33b83b4fa2e7d3f216ed3688d4fac105` |
| 試聴の入力 `Bus PCM.dlp` | `5e31971a660b36347b4ad71eba200f0d8455209fb2071ad72859acb4a9bfd888` |
| WAVの入力 `Bus Routing Proof.pro` | `c012f4c53dcebf9d97d979c7019aba7baab1d06b17cf88f930b793777f9fd41b` |

先行候補はEdit Variation Seedを移した `087eaf21…`。空の場所に展開した新候補でarm64と `codesign --verify --deep --strict`、共用ビューのコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest 160件、比較構成の159件が通過した。画面試験は別々の素材コピーと設定で起動し、診断用dylibで音声機器の列挙を省いた。[候補と依存](../../local/juce-retirement-dec01/dls-target-form-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/dls-target-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/dls-target-final-compat-ctest.log)

`S3 Study.pro` を開き、DLS ConditionsのAddとEditを押した。Addは空欄／48000／None、EditはFixture 44.1k／44100／Level 2を表示した。日英1×／2×でOKの初期フォーカス、TabでCancel、Name、Playback rate、DLS support、OK、Shift＋TabでDLS supportに戻ることを確認した。先行と同じ画面座標に英語402×284 pt、日本語391×285 ptで開き、日本語の一覧は313×64 ptだった。新候補はOKのフォーカスを点線で表示し、AppKitのAXは入力とボタンの各辺を1 pt広く報告した。英語2×で説明の字形上端は先行と一致し、未編集のNameとPlayback rateは字形がそれぞれ7画素、8画素上だった。通常提示と `--snapshot-dls-profile` の比較では456,672画素中579画素に差があり、RGB成分差の最大値は1だった。日本語の一覧は `--snapshot-alert-choices` でも採取し、Escapeで元のDLS supportを保持した。[先行のAdd](../../local/juce-retirement-dec01/dls-target-form-add-baseline-en2/) · [先行の日本語Edit](../../local/juce-retirement-dec01/dls-target-form-edit-tab-baseline-ja2/) · [英語のフォーム](../../local/juce-retirement-dec01/dls-target-form-final-edit-en2/) · [日本語の一覧](../../local/juce-retirement-dec01/dls-target-form-final-popup-ja2/) · [英語1×](../../local/juce-retirement-dec01/dls-target-form-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/dls-target-form-1x-ja/)

大小文字だけが異なる重複名と、7999、384001、48000.5 Hzに警告を表示した。日本語IMEでNameに未確定の「あ」を入力し、1回目のEscで未確定文字、2回目でフォームを取り消した。入力ソースは試験前のABCに戻した。英語のEditでFixture Edit 32k／32000／Level 1、日本語のAddで試聴 Fixture 32k／32000／Level 2を確定した。名前とレートの前後の空白が取り除かれ、設定の `DLSAudition` 要素はそれぞれ先行と全バイト一致した。別起動で選択中の設定をEditから開いて復元値を確認し、各試験でProject一式を保持した。[入力エラー](../../local/juce-retirement-dec01/dls-target-form-final-invalid-en2/) · [IME取消し](../../local/juce-retirement-dec01/dls-target-form-final-ime-ja2/) · [Editの保存と復元](../../local/juce-retirement-dec01/dls-target-form-final-save-en2/) · [Addの保存と復元](../../local/juce-retirement-dec01/dls-target-form-final-save-ja2/)

初回生成の強制失敗ではAppKitで状態を表示した。同じ画面で2×→1×→2×と変更した際の強制失敗では直前のフレームを保持し、復旧後は456,672画素が全て一致した。Export Audioは共用化後にTab順と取消しを再試験し、768〜5376 tickの44.1 kHz WAVが前回の候補と全バイト一致した。[初回失敗](../../local/juce-retirement-dec01/dls-target-form-final-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/dls-target-form-resize-en/) · [Export AudioのTabと取消し](../../local/juce-retirement-dec01/export-range-dls-regression-en2/) · [Export AudioのWAV](../../local/juce-retirement-dec01/export-range-dls-regression-save-en2/)

両候補でAddから保存した設定を使い、別プロセスで条件付きの `Bus PCM.dlp` を開いた。診断用dylibを外し、MacBook Proのスピーカーを選んだ実機Core Audioで試聴、Stop、再試聴を確認した。両候補のピークは0.028854867443442で一致し、Stop後のピークは両回とも0だった。同じ設定で `Bus Routing Proof.pro` の0〜3072 tickを48 kHzと44.1 kHzで書き出した。各レートのWAVは信号を含み、先行との全バイト一致を確認した。物理ディスプレイの移動と音響録音・聴取は統合試験に引き継ぐ。[試聴と範囲WAV](../../local/juce-retirement-dec01/dls-target-form-audio/report.json)
