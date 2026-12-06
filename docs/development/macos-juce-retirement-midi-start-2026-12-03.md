# MIDI収録の開始設定

MIDI収録先を指定して収録ボタンを右クリックしたときのSet MIDI Export Start Timeを、他のTransport設定と同じAppKit窓に移した。開始位置の設定とSMF収録は既存の処理を使う。[実装](../../apps/desktop/src/appearance/TransportOptions.cpp)

先行は `05418ed3…`。署名展開候補の実行ファイルは `8802dfe00359efba0f3da0b76b6f191362448b579b95b0272067cf440e569808`、ZIPは `c36201d4336e34fb9ac68f04bb82694d2a8ddf487c065504acaa4b041a212013`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料221ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-midi-start-2026-12-03.tsv)

- `MIDI Performance Capture.pro` の作業コピーで、通常の保存パネルから収録先を選んだ。英語2×と日本語1×で矢印キーでの選択、EscでStart at bar 1へ戻ること、Save lead-in measureの確定と別起動を確認した。別起動で取消したProbeのファイルは作成されず、入力素材は全バイト一致した。日本語では窓背景の初回失敗から復旧し、試験後に2×へ戻した。
- 先行と日英候補の各1回で、Play From Startから48 kHzのCore Audioで再生し、7.500秒・6,144 tickの自然終了と `Captured Lead In.mid` を確認した。外部コールバック欠落と描画期限超過は0件だった。
- 独立したSMF検査で4/4のリードイン、6/8への切替、2トラックと3,072・3,456・4,224・9,216 tickのノートイベントを確認した。3本のSMFは全バイト一致し、SHA-256は `f536251449f4d22d37e5c3de02763bb88489c82879c3e281fb2a00293a81b641`。
