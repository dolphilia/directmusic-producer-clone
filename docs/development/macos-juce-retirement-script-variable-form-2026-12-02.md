# Set Script Variable

2026-12-02（日本時間）。段階2。Script DesignerのSet Variable...から開くフォームの本文、ラベル、枠とSet／Cancelを専用のReskiaビューへ移した。Typeの一覧は既存の `ClassicChoicePopup`、Valueの文字入力はAppKitを使う。DLS Audition TargetとExport Audioの共用フォームに、Typeの後に単一の入力欄を置く構成を追加した。値の検証、実行中のScript Sessionへの反映、Message Windowへの報告を引き継いだ。[Script Designerとの接続](../../apps/desktop/src/editors/ScriptEditor.cpp) · [共用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [Type一覧の先行受入](macos-juce-retirement-document-modal-choices-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `32f04e80ed719dd04ec15131dee8a6640e191e5687260f56d0c7c48543defb09` |
| アドホック署名済みZIP | `e3765bc8b551285d905c42d7f862e13a61bbda80b6f1ad34127edfe0d8ccaa52` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Script Audition Proof.pro` | `ead1ed65c105f12e4eb2d5e29aade2860f3e138e7bc7bfd432c50f5cc368f7e1` |
| 入力 `Scene Controller.spp` | `592b0a708c80d313680417528548d833e1853288b624614a5202904b88581e14` |

先行候補はDLS Audition Targetを移した `83b58813…`。空の場所に展開した新候補でarm64と `codesign --verify --deep --strict` を確認した。専用ビューのコンパイル依存にJUCEヘッダーを含まず、標準ReleaseのCTest 160件と比較構成の159件が通過した。画面試験では先行と新候補に個別の素材コピーを渡し、診断用dylibで音声機器の列挙を省いた。[候補と依存](../../local/juce-retirement-dec01/script-variable-form-candidate/) · [標準CTest](../../local/juce-retirement-dec01/script-variable-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/script-variable-compat-ctest.log)

`Script Audition Proof.pro` の `Scene Controller.spp` を開いてInitializeし、CountからSet Variable...を押した。日英1×／2×でNumberの7、Setの初期フォーカス、Set → Cancel → Type → ValueのTab順とShift＋Tab、一覧でのEscとフォームの取消しを確認した。英語2×の窓は先行と同じ350×234 ptと画面座標で開く。新候補はSetのフォーカスを点線で表示する。AppKitが値欄のAX名をValueとして報告し、入力とボタンの各辺のAX範囲は1 pt広い。説明の字形上端は同じ位置で、未編集の値の字形上端は8画素上だった。通常画面と `--snapshot-script-variable` は327,600画素中178画素に差があり、RGB成分差の最大は1だった。Typeの一覧は `--snapshot-alert-choices` で280×64 ptのバッキングを採取した。[先行画面](../../local/juce-retirement-dec01/script-variable-form-baseline-verified-en2/) · [英語2×とフォーム診断](../../local/juce-retirement-dec01/script-variable-form-diagnostic-en2/) · [日本語2×と一覧診断](../../local/juce-retirement-dec01/script-variable-form-popup-ja2/) · [英語1×](../../local/juce-retirement-dec01/script-variable-form-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/script-variable-form-1x-ja/)

Numberに前後の空白付きの `-12.5`、Booleanに ` tRuE `、Textに前後に空白2文字を含む `日本語 proof` を入力してReturnで確定した。Countに順に反映され、Textはフォームの再表示でも両端の空白を保持した。別の文字列を入力してEscで閉じると確定済みのTextを保持し、別プロセスのInitializeではNumberの7に戻った。先行候補も一覧をマウスで選び、同じ値と復元結果を確認した。NumberのNaNとBooleanのyesはMessage Windowへエラーを報告し、値7を保持した。日本語IMEで未確定の「あ」を取り消し、試験前の入力ソースに復元した。操作前後のProjectと参照ファイルは全バイト一致した。[先行の値と別起動](../../local/juce-retirement-dec01/script-variable-form-values-reference-verified-en2/) · [英語の確定と別起動](../../local/juce-retirement-dec01/script-variable-form-values-verified-en2/) · [日本語の確定と別起動](../../local/juce-retirement-dec01/script-variable-form-values-verified-ja2/) · [不正値の報告](../../local/juce-retirement-dec01/script-variable-form-invalid-en2/) · [IMEの取消し](../../local/juce-retirement-dec01/script-variable-form-ime-ja2/)

別の作業コピーのScript SourceでCountを245字の識別子に置き換えた。1920 pt幅の画面でフォームは1344×249 ptとなり、名前はTypeより上で2行に折り返した。TypeとValueのTab移動、一覧とフォームの取消しを確認し、生成後の素材と照合した。[長い変数名](../../local/juce-retirement-dec01/script-variable-form-long-name-en2/)

初回生成の強制失敗ではAppKitで状態を表示した。同じ画面で2×→1×→2×と変更した際の強制失敗では直前のフレームを保持し、復旧後は比較領域327,600画素が全て一致した。共用経路を使うDLS Audition TargetのTab・一覧・診断・取消し、Export Audioの時刻・レート指定から保存パネルまでを再試験した。Export Audioの768〜5376 tick、44.1 kHzのWAVは前回の候補と全バイト一致した。[初回失敗](../../local/juce-retirement-dec01/script-variable-form-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/script-variable-form-resize-en/) · [DLSの回帰](../../local/juce-retirement-dec01/dls-target-script-variable-regression-en2/) · [Export AudioのWAV](../../local/juce-retirement-dec01/export-range-script-variable-regression-en2/)
