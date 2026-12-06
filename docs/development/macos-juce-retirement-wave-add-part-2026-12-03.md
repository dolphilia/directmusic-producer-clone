# Wave Part追加のAppKit入力

TimelineのAdd Wave Part(s)の窓とPChannel入力をAppKitに移した。Reskiaのひとつの面で数字欄の枠、スピン、PChannel名と状態を描く。既存の部品がフォーカスと上下スピンの操作を受け、Part追加、履歴と表示への反映は既存の処理を使う。[実装](../../apps/desktop/src/Main.cpp)

先行は `2da124b2…`。署名展開候補の実行ファイルは `59ad9ff8fbf47f3b7bd8ffebdc3ba3bac9471a65cc887415e2ef4fd5be33097c`、ZIPは `60ea93705a6b70cea995144d0bf224bdcd3bf5a24c6014fca7260bafd16057cd`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料170ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-wave-add-part-final-2026-12-03.tsv)

- `Layer Study.pro` を日英で開いた。Shift＋Option＋Returnで表示し、値を入れてEscで取り消した。空欄での無効状態、9から上スピン1回で10、TabとShift＋Tab、Returnでの追加、候補値11への更新と閉鎖を確認した。試験中に出たスピンの二重加算と、数字の白背景がスピンを覆う重なりを修正し、最終候補で枠と上下矢印を目視確認した。新旧で選択色に差があり、候補はAppKit標準の選択色を使う。日本語1×では初回描画失敗から復旧し、試験後に2×へ戻した。
- Undoは入力SGP、Redoと別起動はPChannel 10の空のPartを保持した。RIFFの独立検査で既存2 Partとイベントが一致し、追加はPChannel 10の空のPart一件だった。先行と日英候補の保存SGPは全バイト一致し、SHA-256は `fb3271ec31524b5c2b2c7810d6be4edfbd60ac32a892afb63752bd0752c92e9b`。
- 別起動の日英候補とも48 kHzのCore AudioでWaveの48,000フレームを再生し、6,144 tick・4秒で自然終了した。外部コールバック欠落と描画期限超過は0件。0〜6,144 tickの範囲WAVは先行と日英候補で全バイト一致し、ステレオ16-bit・48 kHz・192,000フレームだった。WAVのSHA-256は `981ea6133e467d9db633bba6744a3767e27a4dd0f6760919e33ee33290ed231f`。
