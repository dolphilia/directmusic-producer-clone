# 保存確認の本文とボタン帯

2026-12-01（日本時間）。段階2。`DocumentSaveConfirmation` の枠、見出し、警告記号、本文、3／5ボタンを専用NSViewに移した。`SaveConfirmationPaint` が固定Reskiaの矩形・グラデーション・SVGとSkParagraphを使う。文字はシステムのTahomaと日本語フォールバックで組版し、本文の計測にも同じ組版を使う。既存のウィンドウとボタンがポインタ、キー、モーダルの結果とアクセシビリティを扱う。比較構成は従来の描画を使う。[窓の接続](../../apps/desktop/src/Main.cpp) · [専用描画](../../apps/desktop/src/appearance/SaveConfirmationPaint.cpp)

## 展開候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `acfb49aeb68e53273e99f4dec8c2389d05d9151d214255132995af65237dd84b` |
| アドホック署名済みZIP | `ea11c2f6868fd134349e73529a620a26ae6138d82e7db759bb82a56d8b7c5fa9` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Batch Study.pro` | `ed649b85741bf9bef9deb063796fbcda3a0173ba445120bf10edb4987639b487` |
| 入力 `Velocity Study.sgp` | `5ae402afa5eee497ddbe0a218482c3c724d731f17b7e804d2a93721395ef43fd` |
| 入力 `Quantize Study.sgp` | `52dfa3b214847baad53ebf1d18eb97efc8f206942c33593db4721ac94068a0a2` |

比較候補は浮動Propertiesの `474803e0…`。新候補はZIPを空の場所へ展開して `codesign --verify --deep --strict` とarm64を確認した。標準Releaseの全160件と比較構成の全159件のCTestが通過した。専用描画のコンパイル依存にJUCEのヘッダーは含まれない。画面比較は作業コピーと音声機器列挙を省く診断用dylibを使った。[候補と依存](../../local/juce-retirement-dec01/save-confirmation-candidate/) · [標準CTest](../../local/juce-retirement-dec01/save-confirmation-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/save-confirmation-compat-ctest.log)

## 操作と保存内容

`Batch Study.pro` の2文書でEdit Velocityの全Partを85〜85に変更し、Command＋Shift＋Sでプロジェクト保存を開いた。英語の5ボタンと閉じるボタンの位置・ヒット領域は先行候補と一致した。本文のAX矩形の高さは14→13 ptで、1行に収まった。Cancelのマウス押下と解放、TabでYesからYes Allへの既定の移動、Escでの取消しを照合し、取消し後の2文書のファイルは入力と一致した。Tab後のReturnで一括保存した2文書は先行候補と全バイト一致し、別起動で両方を開いた。[英語2×の通常・押下・保存](../../local/juce-retirement-dec01/save-confirmation-candidate-en/) · [先行候補の画面と保存](../../local/juce-retirement-dec01/save-confirmation-baseline-saved/) · [別起動のAX](../../local/juce-retirement-dec01/save-confirmation-candidate-reopened/)

日本語900 pt・2×でVelocityの確認をNoで進み、続くQuantizeの確認を既定のYesで確定した。Velocityは入力のSGPを保持し、Quantizeは英語の一括保存と同じSGPになった。一括保存後のSHA-256はVelocityが `904f9176b53c52aec4016b34ee29d6be39b95fb5a2ad2721de59b10dd01311f8`、Quantizeが `a7cf4dc9a19d1968f7351193eae2af509e521bf4129c5af2f26051a27a06646a`。日本語の本文とファイル名の混在、2件目に移ったときのYesへのフォーカス復帰を照合した。[日本語2×のAXと保存](../../local/juce-retirement-dec01/save-confirmation-candidate-ja/)

長い名前の新規ProjectにBandを追加し、終了操作から3ボタンを開いた。英語2×で両候補とも本文は3行で、ボタンの位置は一致した。本文のAX矩形は40→39 ptになった。Escで終了を取り消し、再度開いてNoで破棄する動作を照合した。[長文の画像とAX](../../local/juce-retirement-dec01/save-confirmation-candidate-long/) · [先行候補の長文](../../local/juce-retirement-dec01/save-confirmation-baseline-long/)

## 診断と画素

`--snapshot-save-confirmation` は画面を提示するNSViewのReskia画像をPNGに書く。英語2×の214,360画素で、実機撮影との最大RGB差は1。先行候補との比較は7,041画素で差があり、通常・押下・フォーカスは画面とAXの両方から照合した。標準Releaseの保存確認では旧枠・本文・警告記号・ボタン描画を外した。[診断PNG](../../local/juce-retirement-dec01/save-confirmation-candidate-en/diagnostic.png) · [画素比較](../../local/juce-retirement-dec01/save-confirmation-pixels.jsonl)

英語1280 pt・日本語900 ptの1×と2×で5ボタンを表示した。英語と日本語の1×でCancel、Tab、Escと、ニーモニックの `o` でNo Allを実行し、2文書の入力ハッシュを保持した。`PRODUCER_SAVE_CONFIRMATION_SURFACE_FAILURE=initial` ではAppKitの状態表示と再描画後の操作、`resize` では描画先の作成に失敗した際の前フレーム保持を確認した。同一画面で2×→1×→2×と切り替え、復帰画像の214,360画素は切替前と一致した。復帰後にCancelとNo Allを再試験し、表示設定は元の2×へ戻した。[英語1×](../../local/juce-retirement-dec01/save-confirmation-candidate-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/save-confirmation-candidate-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/save-confirmation-candidate-initial/runtime.log) · [倍率変更の画像とログ](../../local/juce-retirement-dec01/save-confirmation-candidate-resize/)

倍率の異なる物理ディスプレイ間の移動と、子文書を閉じるときの共通警告、FileOutput専用警告は後続で扱う。
