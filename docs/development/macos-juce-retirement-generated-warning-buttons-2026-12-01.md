# 複数ボタンの共通警告

2026-12-01（日本時間）。段階2。既定生成と親付きの `WarningIcon` の警告を専用NSViewで表示する。`NativeWarningBody` が既存のアラートからボタン配置・有効状態・既定キー・押下・フォーカスを読み取り、`ClassicWarningPaint` と `ClassicButtonPaint` が本文、既存SVGの警告記号、枠とボタン帯を描く。既存のアラートがウィンドウの配置、AX、Tab、ショートカットと操作結果を扱う。標準Releaseで専用面を既定にし、旧試験用の `PRODUCER_NATIVE_WARNING` をソースから外した。[警告の接続](../../apps/desktop/src/appearance/ProducerLook.cpp) · [警告の描画](../../apps/desktop/src/appearance/ClassicWarningPaint.cpp)

## 展開候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `d1c016e195cfa74b249ebe2cc7d6b1d55e7a6dd3765ab6c34d7e23b9f6b37a1f` |
| アドホック署名済みZIP | `7c12a1cad1551f31f088943563167225e6c4360c7d9d0dad09154376c4a722ea` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Batch Study.pro` | `ed649b85741bf9bef9deb063796fbcda3a0173ba445120bf10edb4987639b487` |
| 入力 `Velocity Study.sgp` | `5ae402afa5eee497ddbe0a218482c3c724d731f17b7e804d2a93721395ef43fd` |

先行候補はプロジェクト保存確認を移行した `acfb49ae…`。空の場所へ展開し、アーキテクチャと `codesign --verify --deep --strict` を確認した。標準Releaseの全160件、比較構成の全159件のCTestが通過した。専用描画のコンパイル依存にJUCEのヘッダーは含まれない。画面操作は作業コピーに対し、音声機器列挙を省く診断用dylibを使用した。[候補とコンパイル依存](../../local/juce-retirement-dec01/generated-warning-candidate/) · [標準CTest](../../local/juce-retirement-dec01/generated-warning-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/generated-warning-compat-ctest.log)

## 3ボタンと単一ボタンの操作

`Batch Study.pro` の `Velocity Study.sgp` で全PartのVelocityを85に変更し、Command＋Wで `Unsaved changes` を開いた。英語1280 pt・2×でウィンドウは423×150 ptで、本文と3ボタンのAX矩形は先行候補と一致した。既定はCancelで、クリックとReturnで取り消せた。TabでSaveへ移った後もEscで元のエディターに戻り、取消し後のSGPは入力と全バイト一致した。Saveで閉じた後のSGPは先行候補と全バイト一致し、別起動で同じ文書を開いた。SHA-256は `904f9176b53c52aec4016b34ee29d6be39b95fb5a2ad2721de59b10dd01311f8`。日本語900 ptの2×ではDiscardで閉じ、元のファイルを保持した。[先行候補](../../local/juce-retirement-dec01/generated-warning-baseline-save/) · [英語の操作と保存](../../local/juce-retirement-dec01/generated-warning-candidate-en/) · [別起動](../../local/juce-retirement-dec01/generated-warning-candidate-reopened/) · [日本語の操作と破棄](../../local/juce-retirement-dec01/generated-warning-candidate-ja/)

長い日本語名を付けた未保存のBandを閉じ、日本語名と破棄時の説明がボタン帯の上に折り返されることを確認した。先行候補とAX矩形が一致し、Discard後も入力のSGPを保持した。単一ボタンではNew Projectの空白名の警告をReturnで閉じ、DLS試聴先の1 Hz入力で出る警告をOKのマウス操作で閉じた。通常・ホバー・押下と、DLS試聴先の削除が無効な初期状態への復帰を照合した。警告ボタン自体の無効色は既存の `verifyClassicButton` で照合した。[長文](../../local/juce-retirement-dec01/generated-warning-candidate-long/) · [先行候補の長文](../../local/juce-retirement-dec01/generated-warning-baseline-long-en/) · [既定生成の単一ボタン](../../local/juce-retirement-dec01/generated-warning-candidate-empty/) · [親付きの単一ボタン](../../local/juce-retirement-dec01/generated-warning-candidate-dls/)

## 診断と復旧

`--snapshot-warning` は現在のモーダル警告に使うNSViewのラスタをPNGに書く。英語2×の253,800画素で画面と診断の最大RGB差は1。先行候補との6,424画素の差は文字の輪郭とベベル付近を含む。実行ログに専用NSViewの提示を記録した。[診断PNG](../../local/juce-retirement-dec01/generated-warning-candidate-en/diagnostic.png) · [画素比較](../../local/juce-retirement-dec01/generated-warning-pixels.jsonl)

日英の1×でも同じ3ボタンのクリック、Tab、Return、Escと保存値を確認した。`PRODUCER_WARNING_SURFACE_FAILURE=initial` でAppKitの状態表示を経由し、復旧後に取消し・破棄を行った。`resize` では同一画面で2×→1×→2×に切り替え、失敗時の前フレーム保持と復旧後の操作を照合した。2×復帰後は253,800画素すべてが切替前と一致した。画面設定は元の2×へ戻した。倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[英語1×](../../local/juce-retirement-dec01/generated-warning-candidate-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/generated-warning-candidate-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/generated-warning-candidate-initial/runtime.log) · [倍率変更](../../local/juce-retirement-dec01/generated-warning-candidate-resize/)
