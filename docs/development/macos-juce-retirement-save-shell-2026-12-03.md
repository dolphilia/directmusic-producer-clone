# Save ProjectのAppKit保存確認窓

Save Projectの確認窓を、製品のタイトルバーを提示するAppKitの親子窓へ移した。Reskiaの枠・本文・ボタンと既存の保存結果を使い、タイトルのドラッグはAppKitの窓位置に反映する。[保存確認](../../apps/desktop/src/Main.cpp) · [AppKitの窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

先行は `a92e2854…`。署名展開候補の実行ファイルは `7050d4bc9a757cc0b567333476d4785831117b7c7f1a92a7f91b784fb06b7ec2`、ZIPは `df1181ce329d74bb88f74c537d649afd43d0ddcc3916aafee4450ef28f31dc40`。標準160件、比較159件のCTestが通過した。保管先で候補253ファイルと試験資料125ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-save-shell-2026-12-03.tsv)

- 英語2×の `Batch Study.pro` で2文書を編集し、Save Projectから466×115 ptの確認を表示した。タイトルを右38 pt・下24 ptに動かして元に戻し、診断PNG、クリックとEscによる取消し、TabでYes Allへ移動してReturnで保存を確認した。両SGPは先行と全バイト一致し、別起動で開いた。
- 英語2×で1件目をNo、2件目をYesにした場合は、Velocity Studyの元ファイルを保持してQuantize Studyだけを保存した。日本語1×では初回描画失敗から復旧し、取消しとNo Allを照合して両文書の元ファイルを確認した。試験後に2×へ戻した。
